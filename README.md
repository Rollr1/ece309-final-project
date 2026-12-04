# ECE 309 Final Project

A C++ harness project with memory, skill loading, context selection, and simulated command policies. The command policy demo never runs shell commands.

## Build and test

```bash
cmake -S . -B build
cmake --build build -j
cd build && ctest --output-on-failure
```

The build enables AddressSanitizer and UndefinedBehaviorSanitizer by default. To check for compiler warnings as errors, configure with `-DMH_WERROR=ON`.

## Demo runs

Run these from the project folder:

```bash
./build/miniharness --script scripts/memory_demo.script
./build/miniharness --script scripts/skills_demo.script
./build/miniharness --script scripts/policy_demo.script
./build/miniharness --script scripts/context_demo.script --context-budget 1450 --keep-recent 2
```

## Project files

The implementations are in `include/` and `src/`. The final-project tests are in `tests/final/test_final.cpp`, with P2 and P3 regression tests alongside them. `Final_spec.md` has the full requirements.

The design log is in `docs/design-log-final.md`. Worked explanations of the heap, cache, BST, dependency graph, and skill index are in `docs/structures-review.md`.
