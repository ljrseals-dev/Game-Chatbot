# Narrative Interchange v1 — N1 contract

**Status:** proposed integration contract on the N1 branch. It is not yet consumed by either repository.
**Purpose:** carry a human-reviewed narrative card from Script-Writer into Game-Chatbot without coupling either project to the other's runtime.

## Supported payloads

Version 1 supports only the three typed card families already defined by Game-Chatbot's public C++ interface:

- `role_card` → `narrative::RoleCard`
- `plot_card` → `narrative::PlotCard`
- `enemy_card` → `narrative::EnemyCard`

Quest, dialogue, and world-event records are deliberately deferred. They require engine-facing contracts that have not yet been inspected and must not be represented as if Game-Chatbot already supports them.

## Envelope

Every interchange document contains:

- `schema_version`: exact semantic schema version.
- `artifact_id`: stable ID for this exported artifact.
- `artifact_type`: one supported typed card family.
- `title`: human-readable label.
- `source`: repository, full Git commit, source path, and SHA-256 of the exact source artifact.
- `review`: draft, approved, or rejected. Approved documents require a human identity, UTC timestamp, and `human_application_action` marker.
- `canon`: optional locks, hooks, proposed delta, established-fact references, and open threads.
- `payload`: card fields corresponding to the existing C++ data structures.

## Trust and approval rules

1. JSON Schema validity is shape validation, not narrative approval or canon truth.
2. Draft and rejected artifacts must never be imported as approved content.
3. Approval is an explicit human action in an application. A chat message or model output cannot set approval.
4. A proposed canon delta is advisory. It must be separately reviewed before changing `canon/WORLD_BIBLE.md`.
5. Preserve source commit and SHA-256 through every transformation. Do not rewrite source provenance to the receiving repository.
6. Reject unknown schema versions and unknown fields. Do not silently coerce missing values or enum names.
7. The schema is data-only. No scripts, executable expressions, URLs to fetch, or runtime model instructions are part of this contract.
8. The game runtime consumes only a separately validated, deterministic engine representation; it does not load Script-Writer, call an LLM, or access a network service.

## Mapping notes

- Role functions map to the closed `RoleFunction` enum.
- Plot cards require exactly five rungs, three tone adjectives, five set-piece ladder entries, and two theme questions, matching the C++ array shapes.
- Enemy fair-play coverage is capped at 0.40, matching the documented maximum in `FairPlayBudget`.
- `canon.locks` and payload `canon_locks` are references/constraints, not permission to alter the canon ledger.
- The schema does not infer missing voice, visual, audio, relationship, or gameplay details.

## Explicitly out of scope for v1

- Quest, dialogue, cutscene, world-event, inventory, or level scripting schemas.
- Automatic canon mutation.
- Automatic approval.
- Runtime LLM integration.
- Cross-platform bit-identical output claims.
- A Script-Writer adapter, Game-Chatbot importer, CLI command, or engine loader. Those are subsequent implementation gates.

## Validation status

The base schema is retained for compatibility. Consumers must validate against `schemas/narrative-interchange-v1.strict.schema.json`, which layers on exact envelope-to-payload binding and the C++ `RoleFunction` spellings (`ObstaclePerson`, `WorldVoice`). The base schema alone does not enforce that the envelope discriminator matches the payload type.

Initial fixtures are under `tests/fixtures/narrative-interchange/`: one valid role card, one invalid role-function spelling, and one envelope/payload mismatch. GitHub Actions now runs Ajv against the strict profile. The role-card positive/draft/approved cases and negative role-function, envelope/payload mismatch, and malformed approval-timestamp cases are covered. Positive fixtures now cover role, plot, and enemy cards. Negative fixtures cover invalid role-function spelling, envelope/payload mismatch, and malformed approval timestamp. Importer tests and end-to-end Script-Writer export remain outstanding.
