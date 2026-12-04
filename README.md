# narrative-engine

C++20 implementation of the Narrative Content Engine specified in Chapter 16.

This is **not** a prompt. It is typed cards, the ten mandatory checks, a canon ledger, and a CLI that emits the five-part output contract required by the chapter.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/narrative-cli
```

## What it does

- Defines `RoleCard`, `PlotCard`, `EnemyCard` with the exact fields from the Chapter 16 schemas.
- Implements the ten checks (function, uniqueness, curriculum, telegraph, fair-play, rung, ending, tone, canon, originality).
- Holds a `CanonLedger` that can load / update `WORLD_BIBLE.md`-style markdown.
- Emits a `GenerationReport` containing the five required sections:
  1. Deliverables
  2. Checks performed (pass/fail + reason)
  3. Canon ledger delta
  4. Open threads
  5. What is still not written

The shipped `narrative-cli` hard-codes a complete skeleton for Title #10 “The Overhead” so you can see the full output contract without an external LLM.

## Layout

```
include/narrative/   public headers (types, checks, canon, engine)
src/                 implementation + CLI
tests/               property tests for the checks
canon/               starting WORLD_BIBLE.md
docs/                architecture notes
```

## Status

Phase 1 complete: types, checks, ledger, CLI skeleton, unit tests.
Still not written: file-based card loaders, full contradiction engine, multi-title library management.
