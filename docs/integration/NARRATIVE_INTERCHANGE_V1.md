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
- A Script-Writer writing-room UI integration or automatic prose-to-card extraction. Structured card JSON remains an explicit writer-authored input.

## Validation status

The base schema is retained for compatibility. Consumers must validate against `schemas/narrative-interchange-v1.strict.schema.json`, which layers on exact envelope-to-payload binding and the C++ `RoleFunction` spellings (`ObstaclePerson`, `WorldVoice`). The base schema alone does not enforce that the envelope discriminator matches the payload type.

Fixtures are under `tests/fixtures/narrative-interchange/`. GitHub Actions run Ajv against the strict profile. Positive fixtures cover role, plot, enemy, and human-approved role cards. Negative fixtures cover invalid role-function spelling, envelope/payload mismatch, and malformed approval timestamp.

A build-time importer now exists at `tools/import_narrative.py`. It accepts only approved v1 artifacts, verifies the exact Script-Writer Git blob against its SHA-256, rejects unknown fields, and emits ordinary C++20 source that constructs the existing typed card structures. It does not alter canon or add a runtime dependency. `tests/test_import_narrative.py` and `.github/workflows/narrative-import.yml` cover the importer and compile a generated role-card translation unit. These new importer checks are pending their first CI run.

The Script-Writer exporter is developed separately in [Script-Writer PR #12](https://github.com/ljrseals-dev/Script-Writer/pull/12). It requires an approved MUSE-GM session, a separate explicit CLI approval, and a committed source payload. The cross-repository CI test has successfully exported a fixture, validated the actual envelope against the strict schema, verified the source Git blob, imported it, and syntax-compiled the generated C++ translation unit. The full Game-Chatbot CMake Release build and CTest gate has passed in GitHub Actions. The verified pipeline is: Script-Writer exporter → strict schema validation of the actual envelope → source Git blob/SHA-256 verification → C++ source generation → link generated code into the Game-Chatbot CLI → execute `narrative-cli --list-imported` to instantiate and inspect the typed card → full CMake build → CTest.
