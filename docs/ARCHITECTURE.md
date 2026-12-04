# Architecture

## Modules

- **types** – pure data: RoleCard, PlotCard, EnemyCard, FairPlayBudget, GenerationReport
- **checks** – the ten mandatory validation functions + `run_all_checks`
- **canon** – in-memory ledger that mirrors WORLD_BIBLE.md sections
- **engine** – façade that owns the current title’s cards and produces the report

## Invariants

- RoleFunction is a closed enum of exactly seven values.
- Every EnemyCard must declare lesson, telegraph, counter, failure_mode and a fair-play budget ≤ 40 % screen coverage.
- PlotCard must contain five rungs, each with non-empty `introduced` and `tested` fields, and an ending_contract that is not a mood statement.
- GenerationReport always contains the five required sections; a missing section is a contract violation.

## Dependencies

None beyond the C++20 standard library. No network, no LLM runtime, no heavy third-party libraries.
