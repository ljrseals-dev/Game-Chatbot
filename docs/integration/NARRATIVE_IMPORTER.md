# Offline Narrative Interchange Importer

`tools/import_narrative.py` converts one approved v1 interchange envelope into C++20 source
that constructs the existing `RoleCard`, `PlotCard`, or `EnemyCard` type.

## Trust gates

- Requires `schema_version == 1.0.0` and one supported card type.
- Rejects draft/rejected artifacts and missing human approval metadata.
- Requires `source.repository == ljrseals-dev/Script-Writer`.
- Verifies the source commit contains the declared repository-relative source path and that
  the exact Git blob bytes match the declared SHA-256.
- Performs strict field/type checks before code generation.
- Does not execute imported data, access a network, mutate the canon ledger, or call an LLM.
- Refuses to overwrite an existing generated source file.

The importer is a **build-time content tool**, not a runtime dependency. The resulting ordinary
C++ source is compiled into the host project. The C++ runtime remains standard-library-only.

## Use

```bash
python3 tools/import_narrative.py \
  --input /path/to/approved-envelope.json \
  --source-root /path/to/Script-Writer \
  --output generated/bwh_protagonist.cpp
```

The generated translation unit exposes:

```cpp
namespace narrative_generated {
    void add_to(narrative::NarrativeEngine& engine);
}
```

Link it into the existing CLI without adding a runtime JSON or Python dependency:

```bash
cmake -S . -B build \
  -DNARRATIVE_IMPORTED_SOURCE=/absolute/path/to/bwh_protagonist.cpp
cmake --build build --parallel
./build/narrative-cli --list-imported
```

The CLI's `--list-imported` path constructs a fresh `NarrativeEngine`, calls
`narrative_generated::add_to(engine)`, and reports the imported artifact metadata and typed
card counts. It is a content-inspection path; it does not run a full title report from a
single card. The generated function adds one role or enemy card, or sets one plot card.
Duplicate role/enemy IDs fail. The importer does not apply canon deltas; canon remains a
separate human-reviewed operation.

## Limits

The importer performs structural and semantic preflight checks for the current C++ types.
The schema CI remains the authoritative complete JSON Schema validation. A consumer should
run the strict schema validator before import as well as this offline source-provenance check.
The generated source preserves artifact ID, title, source hash, and approver as metadata
functions. The operator label is declarative, not cryptographically authenticated.
