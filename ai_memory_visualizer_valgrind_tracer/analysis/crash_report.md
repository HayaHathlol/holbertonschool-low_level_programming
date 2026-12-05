# Crash Report: `crash.c`

## 1. Description of the crash

| | |
|---|---|
| **Program** | `programs/crash.c` |
| **Build** | `gcc -Wall -Werror -Wextra -pedantic -std=gnu89 -g` (compiles with no warnings) |
| **Observed behavior** | Process killed by signal 11 (SIGSEGV), shell exit status 139 (128 + 11). Nothing is printed. |
| **Crashing line** | `crash.c:28`: `strcpy(message, "Hello, Holberton");` |
| **Faulting address** | `0x0` (NULL) |
| **Access type** | Write |
| **Reproducibility** | 100%, deterministic. Does not depend on input, timing or ASLR. |

Valgrind output:

~~~
==PID== Invalid write of size 8
==PID==    at 0x1091FD: main (crash.c:28)
==PID==  Address 0x0 is not stack'd, malloc'd or (recently) free'd
==PID==
==PID== Process terminating with default action of signal 11 (SIGSEGV)
==PID==  Access not within mapped region at address 0x0
==PID==    at 0x1091FD: main (crash.c:28)
==PID==
==PID== HEAP SUMMARY:
==PID==     in use at exit: 32 bytes in 1 blocks
==PID==   total heap usage: 1 allocs, 0 frees, 32 bytes allocated
==PID==
==PID== 32 bytes in 1 blocks are definitely lost in loss record 1 of 1
==PID==    at 0x4846828: malloc (vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x1091A8: create_buffer (crash.c:12)
==PID==    by 0x1091E4: main (crash.c:27)
~~~

---

## 2. Root cause

**Root cause (one sentence):** `create_buffer` receives the pointer `message` **by value**, so the address returned by `malloc` is stored only in the function's local copy `buf`; `main`'s `message` is never changed and is still `NULL` when `strcpy` writes through it.

**Category of undefined behavior:** **NULL pointer dereference** (write through a null pointer), C standard: dereferencing a null pointer is undefined behavior. Secondary defect: **memory leak due to lost ownership** (32 bytes).

**Memory involved: both stack and heap.**
- **Stack:** `message` (in `main`'s frame) and `buf` (in `create_buffer`'s frame) are two separate pointer variables. The bug is that the result is written to the wrong one.
- **Heap:** the 32-byte block from `malloc` is allocated correctly but becomes unreachable. The program never writes to it from `main`.
- **Faulting address:** `0x0`, which is neither stack nor heap. It is in the unmapped first page of the address space.

---

## 3. Causal chain from code to invalid access

| Step | Line | Code | Memory state |
|------|------|------|--------------|
| 1 | 25 | `char *message = NULL;` | **Stack** `main` frame: `message = 0x0` |
| 2 | 27 | `create_buffer(message, 32);` | New **stack** frame `create_buffer`: `buf = 0x0` (a **copy** of `message`'s value), `size = 32`. `buf` and `message` are different variables at different stack addresses. |
| 3 | 12 | `buf = malloc(size);` | **Heap** Block H (32 bytes) created. `buf = H`. `message` is still `0x0`: only the local copy changed. |
| 4 | 15 | `buf[0] = '\0';` | Writes 1 byte into Block H. Valid. |
| 5 | 16 | function returns | `create_buffer` frame destroyed, so `buf` no longer exists. **No variable holds H anymore: Block H is leaked here** (lost ownership). `message` is still `0x0`. |
| 6 | 28 | `strcpy(message, "Hello, Holberton");` | Tries to write 17 bytes to address `0x0`. |
| 7 | | CPU executes the store | Address `0x0` belongs to no mapped page. The MMU raises a page fault, the kernel finds no valid mapping and sends **SIGSEGV** to the process. Default action: terminate. |

Lines 29 and 30 never execute, so `free(message)` is never reached (and would have been `free(NULL)` anyway, a no-op that could never free Block H).

---

## 4. Why the memory access is invalid

1. **The pointer value is NULL.** `message` was set to `NULL` on line 25 and no statement in `main` ever assigns it again. C passes all arguments by value: `create_buffer` can modify `*buf` (the pointed-to memory) but not `message` itself.
2. **NULL points to no object.** By the C standard, a null pointer compares unequal to the address of any object, so writing through it is undefined behavior.
3. **At the OS level, page 0 is never mapped.** Linux reserves the lowest addresses (`vm.mmap_min_addr`, usually 64 KB) and never maps them for user processes, specifically so NULL dereferences fault immediately. That is why this crash is **deterministic**: the faulting address is always `0x0`, regardless of ASLR.

**Why Valgrind says "Invalid write of size 8" and not 17 bytes:** with `-g` and no `-O`, GCC still replaces `strcpy` of a constant string with direct `mov` instructions (it is a builtin). The first instruction writes 8 bytes (`"Hello, H"`) to `message + 0`. That first store faults, so the crash happens in `main` at line 28, **not inside the libc `strcpy` function**, and no later byte is written.

**Why the compiler did not warn:** from `main`'s point of view, `message` is passed to a function that takes `char *`. GCC cannot see across the call to prove `message` is still NULL, so `-Wall -Wextra` give no warning.

---

## 5. Critique of AI explanations

The program and Valgrind output were given to an AI tool, which proposed the following causes and fixes.

### Proposed cause 1: "`malloc` failed and returned NULL" — **Incorrect**
`malloc(32)` succeeded: Valgrind shows `1 allocs` and a 32-byte block **definitely lost**, allocated at `crash.c:12`. If `malloc` had failed, there would be no block to leak. Also, a failed `malloc` would set `buf`, not `message`. The NULL in `message` comes from line 25, not from `malloc`.

### Proposed cause 2: "The buffer is too small for the string" — **Incorrect**
`"Hello, Holberton"` is 16 characters + `'\0'` = 17 bytes, which fits in 32. More importantly, the write is not into the buffer at all: the address is `0x0`, not an address near a heap block. An overflow would show "Address ... is 0 bytes after a block of size 32", not "Address 0x0 is not stack'd, malloc'd or (recently) free'd".

### Proposed cause 3: "Returning a pointer to a local variable / the buffer is freed when the function returns" — **Incorrect (confuses stack and heap)**
The function does not return anything (`void`), and the buffer is on the **heap**, which is not freed when a function returns. What dies on return is `buf`, the **stack** variable holding the address. The bug is not that the memory dies; it is that its address is never given back to `main`.

### Proposed cause 4: "The crash happens inside `strcpy` in libc" — **Speculative / incorrect for this build**
Valgrind reports the faulting instruction in `main (crash.c:28)`, not in `libc` or `strcpy`. GCC inlined the copy as a builtin. The AI assumed a function call without checking the stack trace.

### Proposed cause 5: "`create_buffer` receives a copy of the pointer, so `message` stays NULL" — **Correct**
This is the root cause, consistent with the Valgrind evidence: the faulting address is exactly `0x0` (the value from line 25), and the 32-byte block leaked with allocation stack `create_buffer` → `main:27`. The leak proves the allocation happened but its address never reached `main`.

### Proposed fixes

| AI fix | Verdict | Reason |
|--------|---------|--------|
| Add `if (message == NULL) return (1);` before `strcpy` | **Partially correct** | Prevents the crash, but the program then always exits without printing and still leaks 32 bytes. It hides the bug instead of fixing it. |
| Increase the size passed to `malloc` | **Incorrect** | Size is not the problem; the address never reaches `main`. Still crashes at `0x0`. |
| Use `strncpy` instead of `strcpy` | **Incorrect** | Still writes to `0x0`. Crashes identically. |
| Pass `&message` and change the parameter to `char **buf` | **Correct** | Lets the function write the address into `main`'s variable. |
| Make `create_buffer` return the pointer | **Correct** | Same effect, simpler. |

---

## 6. Suggested fix (optional, not applied)

**SUGGESTED FIX — not applied to `crash.c`; the code is left unchanged as required.**

Option A: return the new buffer.

~~~c
char *create_buffer(int size)
{
	char *buf;

	buf = malloc(size);
	if (buf == NULL)
		return (NULL);
	buf[0] = '\0';
	return (buf);
}

/* in main */
message = create_buffer(32);
if (message == NULL)
	return (1);
~~~

Option B: pass the address of the caller's pointer.

~~~c
void create_buffer(char **buf, int size)
{
	*buf = malloc(size);
	if (*buf == NULL)
		return;
	(*buf)[0] = '\0';
}

/* in main */
create_buffer(&message, 32);
if (message == NULL)
	return (1);
~~~

With either fix, `message` holds the heap address, `strcpy` writes 17 bytes into the 32-byte block, `printf` prints `Hello, Holberton`, and `free(message)` releases the block: 1 alloc, 1 free, no leak.
