# Valgrind Analysis

## Command used

~~~
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./program
~~~

| Flag | Why |
|------|-----|
| `--leak-check=full` | Shows every leaked block with the stack trace of its `malloc` |
| `--show-leak-kinds=all` | Also reports "still reachable" and "possibly lost" blocks |
| `--track-origins=yes` | For uninitialised values, shows where the uninitialised memory was created |

All programs are compiled with `-g` so Valgrind can show file names and line numbers.

---

## Program 1: `recursion.c`

~~~
==PID== HEAP SUMMARY:
==PID==     in use at exit: 0 bytes in 0 blocks
==PID==   total heap usage: 1 allocs, 1 frees, 4,096 bytes allocated
==PID== ERROR SUMMARY: 0 errors from 0 contexts
~~~

**Result: no errors.** The program allocates nothing itself. Every variable (`x`, `f`, and each frame's `n` and `result`) lives on the stack and dies automatically when its function returns. The single 4096-byte allocation in the summary is the internal buffer `printf` creates for `stdout`; the C library frees it at exit. This matches the memory map in Task 0: no heap objects, no pointers.

---

## Program 2: `heap.c`

~~~
==PID== HEAP SUMMARY:
==PID==     in use at exit: 0 bytes in 0 blocks
==PID==   total heap usage: 3 allocs, 3 frees, 4,118 bytes allocated
==PID== ERROR SUMMARY: 0 errors from 0 contexts
~~~

**Result: no errors.** 3 allocations: Block A (10 bytes, `make_copy`), Block B (12 bytes, `arr`), and the 4096-byte `stdout` buffer from `printf`. 10 + 12 + 4096 = 4118. All 3 are freed.

Important: `b` is still a **dangling pointer** after `free(a)` (see memory map, step 9), but Valgrind reports nothing. Valgrind only reports **accesses**, not the existence of a dangling pointer. Because `b` is never dereferenced after the free, there is no invalid read or write to report.

---

## Program 3: `buggy.c`

This program contains four intentional memory bugs. Output of Valgrind (addresses and PID vary per run):

~~~
==PID== Invalid read of size 4
==PID==    at 0x109231: main (buggy.c:37)
==PID==  Address 0x4a7e04c is 0 bytes after a block of size 12 alloc'd
==PID==    at 0x4846828: malloc (vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x1091C8: make_buffer (buggy.c:16)
==PID==    by 0x109224: main (buggy.c:36)
==PID==
==PID== Invalid read of size 1
==PID==    at 0x109281: main (buggy.c:43)
==PID==  Address 0x4a7f0d0 is 0 bytes inside a block of size 6 free'd
==PID==    at 0x484988F: free (vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x10927C: main (buggy.c:42)
==PID==  Block was alloc'd at
==PID==    at 0x4846828: malloc (vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x10925E: main (buggy.c:40)
==PID==
==PID== Conditional jump or move depends on uninitialised value(s)
==PID==    at 0x1092CE: main (buggy.c:48)
==PID==  Uninitialised value was created by a heap allocation
==PID==    at 0x4846828: malloc (vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x1092A6: main (buggy.c:45)
==PID==
==PID== HEAP SUMMARY:
==PID==     in use at exit: 8 bytes in 1 blocks
==PID==   total heap usage: 5 allocs, 4 frees, 4,138 bytes allocated
==PID==
==PID== 8 bytes in 1 blocks are definitely lost in loss record 1 of 1
==PID==    at 0x4846828: malloc (vgpreload_memcheck-amd64-linux.so)
==PID==    by 0x1092A6: main (buggy.c:45)
==PID==
==PID== LEAK SUMMARY:
==PID==    definitely lost: 8 bytes in 1 blocks
==PID==    indirectly lost: 0 bytes in 0 blocks
==PID==      possibly lost: 0 bytes in 0 blocks
==PID==    still reachable: 0 bytes in 0 blocks
==PID== ERROR SUMMARY: 4 errors from 4 contexts
~~~

Note: the program printed `nums[3] = 0` and `sum <= 60` normally. A program that "works" can still be wrong. These values come from whatever bytes happened to be there.

### Heap objects in `buggy.c`

| Block | Size | Allocated | Freed | Owner pointer |
|-------|------|-----------|-------|---------------|
| N | 12 bytes (3 ints) | line 36, via `make_buffer` line 16 | line 38 | `nums` |
| S1 | 6 bytes | line 40 | line 42 | `name` |
| C1 | 8 bytes (2 ints) | line 45 | **never** | `scores` (until line 53) |
| C2 | 16 bytes (4 ints) | line 53, via `make_buffer` line 16 | line 55 | `scores` |
| stdout buffer | 4096 bytes | first `printf` | at exit, by libc | libc |

12 + 6 + 8 + 16 + 4096 = 4138 bytes, 5 allocs, which matches the summary.

---

### Issue 1: Invalid read of size 4 (line 37)

| | |
|---|---|
| **Error type** | Heap buffer overflow (out-of-bounds read), one element past the end |
| **Memory object** | Block N: 12 bytes, valid indexes `nums[0]`, `nums[1]`, `nums[2]` |
| **Code** | `printf("nums[3] = %d\n", nums[3]);` |

**Explanation:** `make_buffer(3)` allocates `3 * sizeof(int)` = 12 bytes, which covers bytes 0 to 11. `nums[3]` reads bytes 12 to 15. "size 4" = one `int` was read. "0 bytes after a block of size 12" = the read starts exactly at the first byte past the end of Block N. Block N is still alive (it is freed later, on line 38), so this is **not** a lifetime problem: it is a **bounds** problem. The object exists, but the access is outside it.

---

### Issue 2: Invalid read of size 1 (line 43)

| | |
|---|---|
| **Error type** | Use-after-free (read) |
| **Memory object** | Block S1: 6 bytes, holding `"Haya\0"` |
| **Code** | `free(name);` (line 42), then `name[0]` (line 43) |

**Explanation:** `free(name)` on line 42 ends the lifetime of Block S1. `name` still contains the address of S1; it is now a **dangling pointer**. `name[0]` on line 43 reads 1 byte (`char`, hence "size 1") from a block whose lifetime has ended. "0 bytes inside a block of size 6 free'd" = the address is the first byte of S1, which is freed. Valgrind shows both where the block was allocated (line 40) and where it was freed (line 42). This is a **lifetime violation**: the address is in bounds, but the object no longer exists.

Without Valgrind the program printed `name[0] = {`: the allocator had already reused the freed bytes for its own bookkeeping, so the `'H'` was overwritten. Under Valgrind it printed `H`, because Valgrind delays reuse of freed memory. Different output on each run is typical of undefined behavior.

---

### Issue 3: Conditional jump or move depends on uninitialised value(s) (line 48)

| | |
|---|---|
| **Error type** | Use of uninitialised memory |
| **Memory object** | Block C1, element `scores[1]` (bytes 4 to 7) |
| **Code** | `scores[0] = 50;` only, then `sum = scores[0] + scores[1];` (line 47), then `if (sum > 60)` (line 48) |

**Explanation:** `malloc` does **not** initialise memory. Only `scores[0]` was written; `scores[1]` contains indeterminate bytes. On line 47 those bytes are copied into `sum`, so `sum` itself becomes uninitialised (Valgrind tracks this "definedness" through the addition). Valgrind does **not** complain on line 47: copying an undefined value is allowed. It complains on line 48, the first time the undefined value **changes the program's behavior** (the `if` branch). `--track-origins=yes` traces it back to the `malloc` on line 45.

---

### Issue 4: 8 bytes in 1 blocks are definitely lost (malloc at line 45)

| | |
|---|---|
| **Error type** | Memory leak: definitely lost, **leak due to lost ownership** |
| **Memory object** | Block C1: 8 bytes (`malloc(sizeof(int) * 2)`) |
| **Code** | `scores = malloc(...)` (line 45), then `scores = make_buffer(4);` (line 53) |

**Explanation:** `scores` was the **only** pointer holding the address of Block C1. Line 53 overwrites `scores` with the address of a new Block C2. After that, no variable anywhere holds C1's address, so it can never be freed: ownership was lost. "Definitely lost" means Valgrind found no pointer to the block anywhere in memory at exit. The `free(scores)` on line 55 frees **C2**, not C1. That is why the summary shows 5 allocs and only 4 frees. Valgrind reports the leak at the `malloc` line (45), not at the line where ownership was lost (53); the programmer must find line 53 by reasoning about the pointer.

---

## Summary

| # | Line | Valgrind message | Classification | Object | Root cause |
|---|------|------------------|----------------|--------|------------|
| 1 | 37 | Invalid read of size 4 | Heap out-of-bounds read | Block N (12 B) | Index 3 in a 3-element array |
| 2 | 43 | Invalid read of size 1 | Use-after-free | Block S1 (6 B) | Dereferencing `name` after `free(name)` |
| 3 | 48 | Conditional jump depends on uninitialised value | Use of uninitialised memory | Block C1, `scores[1]` | `malloc` does not initialise; `scores[1]` never written |
| 4 | 45 | 8 bytes definitely lost | Leak due to lost ownership | Block C1 (8 B) | Only pointer overwritten on line 53 |

---

## AI Error Analysis

### Error 1: Wrong line blamed for the leak
**What the AI said:** "The leak is caused by line 45 because `malloc` is called without checking the return value."

**Why it is wrong:** Valgrind's stack trace shows **where the block was allocated**, not where the bug is. Not checking for NULL is a separate issue and cannot cause a leak. The real cause is line 53: `scores = make_buffer(4);` overwrites the only pointer to Block C1 without freeing it first.

**Correction:** Classified as "leak due to lost ownership" at line 53. Fix would be `free(scores);` before line 53.

### Error 2: Uninitialised value blamed on the wrong line
**What the AI said:** "Line 48 reads uninitialised memory."

**Why it is partially wrong:** Line 48 only reads `sum`, a stack variable that **was** assigned on line 47. The uninitialised bytes were read from the heap on line 47 (`scores[1]`). Valgrind tracks undefined bits through the copy into `sum` and only reports when they decide a branch, on line 48. The AI took the report line as the location of the bad read.

**Correction:** The undefined value **originates** in Block C1 (`malloc`, line 45), is **read** on line 47 into `sum`, and is **reported** on line 48 when it controls the `if`.

### Error 3: Use-after-free described as "the pointer is NULL after free"
**What the AI said:** "After `free(name)`, `name` becomes NULL, so `name[0]` is a NULL dereference."

**Why it is wrong:** `free` takes a copy of the pointer and cannot modify the caller's variable. `name` still holds the old address of Block S1. A NULL dereference would crash with "Invalid read ... Address 0x0 is not stack'd, malloc'd or (recently) free'd"; instead Valgrind says "inside a block of size 6 free'd", which proves the address is the old one.

**Correction:** `name` is a dangling pointer, and the read is a use-after-free of Block S1.

### Error 4: The 4096-byte allocation counted as a leak
**What the AI said:** "Total heap usage shows 4,138 bytes allocated but the program only allocates 42 bytes, so about 4 KB is leaked."

**Why it is wrong:** "Total heap usage" counts every allocation made during the run, not what remains. The extra 4096 bytes are the `stdout` buffer created by `printf`, and they are freed at exit. The only bytes "in use at exit" are 8, and the leak summary shows exactly 8 bytes definitely lost.

**Correction:** Only Block C1 (8 bytes) leaks.
