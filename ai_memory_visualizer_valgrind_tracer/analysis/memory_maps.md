# Memory Maps

## Memory regions used

| Region | What lives there | Lifetime |
|--------|------------------|----------|
| Stack | Function frames: parameters and local variables | From function entry until the function returns |
| Heap | Blocks returned by `malloc` | From `malloc` until `free` |
| Read-only data | String literals such as `"Holberton"` | Whole program run |

Addresses are written symbolically (A, B, F1...) because ASLR changes the real addresses on every run.

---

## Program 1: `recursion.c`

Output: `3! = 6`

### Step 1: `main()` entry
**Stack**
- `main` frame: `x = 3`, `f` = indeterminate (not 0, just garbage)

**Heap**
- empty, no allocation in this program

### Step 2: `factorial(3)` called
**Stack** (top first)
- `factorial` frame F3: `n = 3`, `result` = indeterminate
- `main` frame: `x = 3`, `f` = indeterminate

The value of `x` is **copied** into `n`. `n` is a separate variable in a separate frame.

### Step 3: `factorial(2)` called
**Stack**
- F2: `n = 2`, `result` = indeterminate
- F3: `n = 3`, `result` = indeterminate (waiting)
- `main`

### Step 4: `factorial(1)` called, base case
**Stack**
- F1: `n = 1`, `result` = indeterminate (never assigned)
- F2, F3, `main`

`n <= 1`, so it returns `1`. **F1 is destroyed**: its `n` and `result` no longer exist. This is the deepest point: 4 frames on the stack at once.

### Step 5: back in F2
`result = 2 * 1 = 2`, returns `2`. **F2 destroyed.**

### Step 6: back in F3
`result = 3 * 2 = 6`, returns `6`. **F3 destroyed.**

### Step 7: back in `main`
`f = 6`, `printf` prints `3! = 6`, `main` returns `0`, and the `main` frame ends.

### Lifetimes summary
| Variable | Region | Born | Dies |
|----------|--------|------|------|
| `x`, `f` | stack (main) | main entry | main return |
| `n`, `result` in F3 | stack | call `factorial(3)` | its return |
| `n`, `result` in F2 | stack | call `factorial(2)` | its return |
| `n`, `result` in F1 | stack | call `factorial(1)` | its return |

No pointers, no heap and no aliasing in this program.

---

## Program 2: `heap.c`

Output:

~~~
holberton holberton
10 20 30
~~~

### Step 1: `main()` entry
**Stack**
- `main` frame: `a`, `b`, `arr`, all **indeterminate** (they are not NULL)

**Heap**
- empty

### Step 2: `make_copy("Holberton")` called
**Read-only data**
- literal L = `"Holberton\0"` (10 bytes)

**Stack**
- `make_copy` frame: `src = L`, `dst` = indeterminate
- `main` frame: `a`, `b`, `arr` indeterminate

### Step 3: `dst = malloc(10)`
**Heap**
- Block A: 10 bytes, contents uninitialized. **Lifetime of A starts.**

**Stack**
- `dst = A`

### Step 4: `strcpy(dst, src)`
- Block A now holds `"Holberton\0"`, copied from L. L and A are two different objects.

### Step 5: `make_copy` returns `dst`
- The **value** of `dst` (address A) is copied into `a`.
- The `make_copy` frame is destroyed, so `src` and `dst` no longer exist.
- **Block A is still alive.** Heap memory does not die when a function returns.

**Stack**: `main`: `a = A`, `b` and `arr` indeterminate
**Heap**: Block A = `"Holberton\0"` (alive)

### Step 6: `b = a`
**Aliasing:** `a` and `b` are two separate stack variables holding the same address A. There is still **one** heap block.

| Pointer | Value | Points to |
|---------|-------|-----------|
| `a` | A | Block A |
| `b` | A | Block A |

### Step 7: `b[0] = 'h'`
- Writes into Block A. Because `a` aliases the same block, `a` also "sees" `"holberton"`.
- `printf` prints `holberton holberton`.

### Step 8: `free(a)`
- **Lifetime of Block A ends.**
- `a` still holds address A, so it is **dangling**.
- `b` also still holds address A, so it is **dangling too**. `free` does not change any pointer variable.

### Step 9: `a = NULL`
- `a` is now NULL (safe to test, not dereferenceable).
- `b` **still holds A** and is still dangling. `b` is never used again, so the program has no undefined behavior. Any `b[0]` here would be a use-after-free.

### Step 10: `arr = malloc(12)` (3 x `sizeof(int)` = 12 on this system)
**Heap**
- Block B: 12 bytes. **Lifetime of B starts.** The allocator may reuse the same region as A, so `b` might even hold an address inside B. That does **not** make `b` valid: it was never assigned to B.

### Step 11: write and print
- Block B = `{10, 20, 30}`, prints `10 20 30`.

### Step 12: `free(arr)`
- **Lifetime of Block B ends.** `arr` is dangling but never used again.

### Step 13: `main` returns
- `main` frame destroyed. Both heap blocks were freed, so there are **no leaks**.

### Lifetimes summary
| Object | Region | Born | Dies |
|--------|--------|------|------|
| `"Holberton"` literal | read-only data | program start | program end |
| `src`, `dst` | stack (make_copy) | make_copy entry | make_copy return |
| Block A (10 bytes) | heap | `malloc` in make_copy | `free(a)` |
| Block B (12 bytes) | heap | `malloc` in main | `free(arr)` |
| `a`, `b`, `arr` | stack (main) | main entry | main return |

---

## AI Error Analysis

### Error 1: "Setting `a = NULL` makes `b` safe"
**What the AI said:** After `free(a); a = NULL;`, the AI described `b` as NULL / no longer a problem.

**Why it is wrong:** `b = a` copied the **address**, not a link to `a`. `a` and `b` are independent variables on the stack. Changing `a` to NULL changes only `a`. `b` still contains address A, which was freed, so `b` is a dangling pointer.

**Correction:** After step 9, `a = NULL`, and `b` = A is dangling. Dereferencing `b` would be a use-after-free (undefined behavior).

### Error 2: "The string is destroyed when `make_copy` returns"
**What the AI said:** Because `dst` is a local variable, the copied string disappears when `make_copy` returns, so `a` points to invalid memory.

**Why it is wrong:** It mixed up the **pointer** with the **memory it points to**. `dst` (8 bytes on the stack) dies when the frame is destroyed. Block A is on the heap, and heap memory lives until `free` is called, not until a function returns.

**Correction:** At step 5, only `src` and `dst` die. Block A stays alive until `free(a)` in step 8, so `a` is valid between steps 5 and 8.

### Error 3: "Recursive calls share the same `n`"
**What the AI said:** In `recursion.c`, `n` is decremented on each call and ends at 1.

**Why it is wrong:** No variable is decremented. Each call creates a **new frame** with its **own** `n`. At the deepest point, three different `n` variables exist at once (3, 2, 1).

**Correction:** See steps 2 to 4: frames F3, F2 and F1 each have their own `n` and `result`.

### Error 4: "Uninitialized pointers are NULL"
**What the AI said:** At `main` entry, `a`, `b` and `arr` are NULL.

**Why it is wrong:** Local (automatic) variables in C are **not** initialized. Their value is indeterminate, whatever bytes were already on the stack. Only static and global variables are zero-initialized.

**Correction:** At step 1, `a`, `b` and `arr` are indeterminate until they are first assigned.

---

## Heap ownership

"Owner" = the pointer variable responsible for eventually passing the block to `free`. Aliases can read and write the block but must not free it a second time.

| Block | Created by | Owner after creation | Ownership transfer | Freed by | Status at exit |
|-------|-----------|---------------------|--------------------|----------|----------------|
| A (`heap.c`, 10 B) | `malloc` in `make_copy` | `dst` (stack, `make_copy`) | Returned to `main`: `a` becomes the owner. `dst` dies with its frame. `b` is only an alias, not an owner. | `free(a)` in `main` | Freed |
| B (`heap.c`, 12 B) | `malloc` in `main` | `arr` | none | `free(arr)` in `main` | Freed |

Rules shown by these programs:
- A function that returns a heap pointer **transfers ownership** to the caller. The caller must free it.
- Stack memory is never freed with `free`; it becomes invalid automatically when its function returns. Returning the **value** of a pointer is safe; returning the **address of a local variable** is not.
- After `free`, every pointer holding that address (owner and aliases) is dangling. Only reassigning each one (for example to NULL) removes the danger.
