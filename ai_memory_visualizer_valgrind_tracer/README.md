cat > README.md << 'EOF'
# AI Memory Visualizer & Valgrind Tracer

## Quick guide for the reviewer (~20 min)

| What to check | Where | Key point |
|---------------|-------|-----------|
| Stack vs heap, lifetimes | `analysis/memory_maps.md`, Program 1 steps 2-6 | Each recursive call has its own `n`; frames die on return |
| Heap surviving a return | `analysis/memory_maps.md`, Program 2 step 5 | `dst` (stack) dies, Block A (heap) lives until `free` |
| Aliasing + dangling pointers | `analysis/memory_maps.md`, Program 2 steps 6-9 | `a` and `b` alias Block A; both dangle after `free(a)`; `a = NULL` does not fix `b` |
| Ownership | `analysis/memory_maps.md`, "Heap ownership" | Who owns each block and who frees it |
| Valgrind interpretation | `analysis/valgrind_analysis.md`, "Summary" table | 4 errors, each mapped to a line, a block and a cause |
| Crash root cause | `analysis/crash_report.md`, sections 2-3 | Pointer passed by value, so `message` stays NULL; NULL write, SIGSEGV |
| AI critique | "AI Error Analysis" in each file, section 5 of crash report | AI claims tested against code and Valgrind evidence |

## Programs

| File | Purpose | Expected result |
|------|---------|-----------------|
| `programs/recursion.c` | Stack frames in recursion | `3! = 6`, Valgrind clean |
| `programs/heap.c` | Heap allocation, ownership transfer, aliasing | Runs correctly, Valgrind clean |
| `programs/buggy.c` | Intentional bugs: out-of-bounds read, use-after-free, uninitialised read, leak | Valgrind: 4 errors |
| `programs/crash.c` | Deterministic segfault | SIGSEGV at line 28, write to address `0x0` |

Build and run:

~~~
cd programs
make
./recursion
./heap
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./buggy
./crash
~~~

## How AI was used

1. **Memory maps:** each program's source was given to an AI tool with the prompt: "Generate a step-by-step memory map: stack frames, heap blocks, pointer values, aliases, and lifetimes."
2. **Valgrind:** the full Valgrind output and source of `buggy.c` were given with: "Explain each Valgrind error: type, memory object, and cause."
3. **Crash:** the source of `crash.c` and the Valgrind output were given with: "Why does this program segfault? Propose causes and fixes."

Every AI claim was treated as a **hypothesis** and checked against:
- the source code (which variable is assigned where, by value or by address),
- the memory maps (what is alive at each step),
- Valgrind evidence (faulting address, block size, alloc/free stack traces, alloc and free counts).

### Main AI mistakes found
- Thought `a = NULL` also made the alias `b` safe (it does not: `b` is an independent copy of the address).
- Thought heap memory dies when the function that allocated it returns (only the stack pointer dies).
- Blamed the leak on the `malloc` line instead of the line that overwrote the only pointer.
- Claimed the segfault came from `malloc` failing; Valgrind shows the 32-byte block was allocated and leaked, so `malloc` succeeded.

**AI limitation:** the AI reasoned from typical patterns, not from the actual evidence. It did not use Valgrind's faulting address (`0x0`), block sizes, or alloc/free counts, which were enough to reject most of its hypotheses.
EOF
