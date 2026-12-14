#!/usr/bin/env python3
"""Offline build-time importer: approved Narrative Interchange JSON -> C++ source.

The game runtime remains C++20-only. This tool runs during content preparation and
emits ordinary C++ initializers; it never fetches content or executes imported data.
"""
from __future__ import annotations

import argparse
import datetime as dt
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path
from typing import Any

CARD_TYPES = {"role_card", "plot_card", "enemy_card"}
ROLE_FUNCTIONS = {
    "Protagonist": "Protagonist", "Antagonist": "Antagonist", "Rival": "Rival",
    "Ally": "Ally", "Handler": "Handler", "ObstaclePerson": "ObstaclePerson",
    "WorldVoice": "WorldVoice",
}
REPOSITORY = "ljrseals-dev/Script-Writer"


class ImportError(ValueError):
    """Raised when an interchange artifact fails import policy."""


def _string(value: Any, where: str, *, required: bool = False) -> str:
    if not isinstance(value, str) or (required and not value.strip()):
        raise ImportError(f"{where} must be {'a non-empty ' if required else 'a '}string")
    return value


def _strings(value: Any, where: str, count: int | None = None) -> list[str]:
    if not isinstance(value, list) or any(not isinstance(x, str) for x in value):
        raise ImportError(f"{where} must be an array of strings")
    if count is not None and len(value) != count:
        raise ImportError(f"{where} must contain exactly {count} entries")
    return value


def _object(value: Any, where: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise ImportError(f"{where} must be an object")
    return value


def _only_keys(value: dict[str, Any], allowed: set[str], where: str) -> None:
    unknown = sorted(set(value) - allowed)
    if unknown:
        raise ImportError(f"{where} contains unknown fields: {unknown}")


def _cpp_string(value: str) -> str:
    # A raw string literal preserves UTF-8 and avoids JSON/C++ escape mismatches.
    delimiter = "bwh"
    while f"){delimiter}\"" in value:
        delimiter += "x"
    return f'R"{delimiter}({value}){delimiter}"'


def _field(name: str, value: str) -> str:
    return f"  card.{name} = {_cpp_string(value)};\n"


def _verify_source(source: dict[str, Any], source_root: Path) -> None:
    if source.get("repository") != REPOSITORY:
        raise ImportError(f"source.repository must be {REPOSITORY}")
    commit = _string(source.get("commit"), "source.commit", required=True)
    path = _string(source.get("path"), "source.path", required=True)
    expected = _string(source.get("sha256"), "source.sha256", required=True)
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise ImportError("source.commit must be a full lowercase Git SHA-1")
    if not re.fullmatch(r"[0-9a-f]{64}", expected):
        raise ImportError("source.sha256 must be a lowercase SHA-256")
    if "source_artifact_id" in source:
        _string(source["source_artifact_id"], "source.source_artifact_id", required=True)
    rel = Path(path)
    if rel.is_absolute() or ".." in rel.parts:
        raise ImportError("source.path must be repository-relative and cannot traverse")
    try:
        result = subprocess.run(
            ["git", "show", f"{commit}:{rel.as_posix()}"],
            cwd=source_root,
            check=True,
            capture_output=True,
            timeout=10,
        )
    except (OSError, subprocess.SubprocessError) as exc:
        raise ImportError(f"cannot retrieve source blob from Script-Writer Git history: {exc}") from exc
    actual = hashlib.sha256(result.stdout).hexdigest()
    if actual != expected:
        raise ImportError(f"source SHA-256 mismatch: expected {expected}, got {actual}")


def _validate_payload(kind: str, payload: dict[str, Any]) -> None:
    if kind == "role_card":
        _only_keys(payload, {"id", "name", "epithet", "function", "want", "need", "wound",
                    "lie", "verb", "cost", "arc", "mechanical_expression", "voice",
                    "relationships", "visual_signature", "audio_signature", "canon_locks",
                    "contradiction_log"}, "role_card.payload")
        required = ("id", "name", "function", "want", "need", "wound", "lie", "verb",
                    "cost", "mechanical_expression")
        for key in required:
            if key not in payload:
                raise ImportError(f"role_card.payload missing {key}")
            _string(payload[key], f"role_card.payload.{key}", required=True)
        if "arc" not in payload:
            raise ImportError("role_card.payload missing arc")
        if payload["function"] not in ROLE_FUNCTIONS:
            raise ImportError("role_card.payload.function is not a supported RoleFunction")
        arc = _object(payload["arc"], "role_card.payload.arc")
        _only_keys(arc, {"start_state", "turning_state", "end_state"}, "role_card.payload.arc")
        for key in ("start_state", "turning_state", "end_state"):
            _string(arc.get(key), f"role_card.payload.arc.{key}", required=True)
        for key in ("epithet", "audio_signature"):
            if key in payload:
                _string(payload[key], f"role_card.payload.{key}")
        if "visual_signature" in payload:
            _strings(payload["visual_signature"], "role_card.payload.visual_signature", 3)
        if "canon_locks" in payload:
            _strings(payload["canon_locks"], "role_card.payload.canon_locks")
        if "contradiction_log" in payload:
            _strings(payload["contradiction_log"], "role_card.payload.contradiction_log")
        if "voice" in payload:
            voice = _object(payload["voice"], "role_card.payload.voice")
            _only_keys(voice, {"sentence_length_band", "vocabulary_band", "verbal_tic", "never_says"}, "voice")
            for key in ("sentence_length_band", "vocabulary_band", "verbal_tic"):
                _string(voice.get(key), f"voice.{key}")
            _strings(voice.get("never_says"), "voice.never_says")
        if "relationships" in payload:
            _object(payload["relationships"], "role_card.payload.relationships")
            for k, v in payload["relationships"].items():
                _string(k, "relationship key", required=True)
                _string(v, "relationship value")
    elif kind == "plot_card":
        _only_keys(payload, {"title", "logline", "tone_adjectives", "forbidden_tone",
                    "five_rungs", "loop_rule", "setpiece_ladder", "revelation_schedule",
                    "themes", "ending_contract", "canon_hooks"}, "plot_card.payload")
        for key in ("title", "logline", "forbidden_tone", "loop_rule",
                    "revelation_schedule", "ending_contract"):
            _string(payload.get(key), f"plot_card.payload.{key}", required=True)
        _strings(payload.get("tone_adjectives"), "tone_adjectives", 3)
        _strings(payload.get("setpiece_ladder"), "setpiece_ladder", 5)
        _strings(payload.get("themes"), "themes", 2)
        rungs = payload.get("five_rungs")
        if not isinstance(rungs, list) or len(rungs) != 5:
            raise ImportError("five_rungs must contain exactly five objects")
        for i, rung in enumerate(rungs):
            rung = _object(rung, f"five_rungs[{i}]")
            _only_keys(rung, {"goal", "obstacle", "introduced", "tested"}, f"five_rungs[{i}]")
            for key in ("goal", "obstacle", "introduced", "tested"):
                _string(rung.get(key), f"five_rungs[{i}].{key}", required=True)
        if "canon_hooks" in payload:
            _strings(payload["canon_hooks"], "canon_hooks")
    else:
        _only_keys(payload, {"id", "name", "family", "lesson", "verb", "telegraph",
                    "counter", "failure_mode", "escalation_tiers", "combo_partners",
                    "fair_play", "silhouette", "palette", "audio_cue", "lore_line",
                    "canon_locks"}, "enemy_card.payload")
        for key in ("id", "name", "lesson", "telegraph", "counter", "failure_mode"):
            _string(payload.get(key), f"enemy_card.payload.{key}", required=True)
        for key in ("family", "verb", "escalation_tiers", "silhouette", "palette",
                    "audio_cue", "lore_line"):
            if key in payload:
                _string(payload[key], f"enemy_card.payload.{key}")
        for key in ("combo_partners", "canon_locks"):
            if key in payload:
                _strings(payload[key], key)
        if "fair_play" in payload:
            fair = _object(payload["fair_play"], "fair_play")
            _only_keys(fair, {"max_simultaneous_count", "max_screen_coverage",
                        "min_reaction_window_frames"}, "fair_play")
            if "max_simultaneous_count" in fair:
                count = fair["max_simultaneous_count"]
                if isinstance(count, bool) or not isinstance(count, int) or count < 1:
                    raise ImportError("fair_play.max_simultaneous_count must be a positive integer")
            if "min_reaction_window_frames" in fair:
                frames = fair["min_reaction_window_frames"]
                if isinstance(frames, bool) or not isinstance(frames, int) or frames < 1:
                    raise ImportError("fair_play.min_reaction_window_frames must be a positive integer")
            if "max_screen_coverage" in fair:
                coverage = fair["max_screen_coverage"]
                if isinstance(coverage, bool) or not isinstance(coverage, (int, float)) or not 0 <= coverage <= 0.4:
                    raise ImportError("fair_play.max_screen_coverage must be within [0, 0.4]")


def _emit_role(payload: dict[str, Any]) -> str:
    out = ["  narrative::RoleCard card;\n"]
    for key in ("id", "name", "epithet", "want", "need", "wound", "lie", "verb", "cost",
                "mechanical_expression", "audio_signature"):
        if key in payload:
            out.append(_field(key, payload[key]))
    out.append(f"  card.function = narrative::RoleFunction::{ROLE_FUNCTIONS[payload['function']]};\n")
    arc = payload["arc"]
    for key in ("start_state", "turning_state", "end_state"):
        out.append(f"  card.arc.{key} = {_cpp_string(arc[key])};\n")
    if "voice" in payload:
        voice = payload["voice"]
        out.append("  card.voice = narrative::VoiceSpec{\n")
        out.append("    " + ", ".join(_cpp_string(voice[k]) for k in
                    ("sentence_length_band", "vocabulary_band", "verbal_tic")) + ",\n")
        out.append("    {" + ", ".join(_cpp_string(x) for x in voice["never_says"]) + "}\n  };\n")
    for key in ("visual_signature", "canon_locks", "contradiction_log"):
        if key in payload:
            vals = payload[key]
            if key == "visual_signature":
                out.append("  card.visual_signature = {" + ", ".join(_cpp_string(x) for x in vals) + "};\n")
            else:
                out.append(f"  card.{key} = {{" + ", ".join(_cpp_string(x) for x in vals) + "};\n")
    for k, v in sorted(payload.get("relationships", {}).items()):
        out.append(f"  card.relationships.emplace({_cpp_string(k)}, {_cpp_string(v)});\n")
    out.append("  if (!engine.add_role(std::move(card))) throw std::runtime_error(\"duplicate role id\");\n")
    return "".join(out)


def _emit_plot(payload: dict[str, Any]) -> str:
    out = ["  narrative::PlotCard card;\n"]
    for key in ("title", "logline", "forbidden_tone", "loop_rule",
                "revelation_schedule", "ending_contract"):
        out.append(_field(key, payload[key]))
    for key in ("tone_adjectives", "setpiece_ladder", "themes"):
        out.append(f"  card.{key} = {{" + ", ".join(_cpp_string(x) for x in payload[key]) + "};\n")
    for i, rung in enumerate(payload["five_rungs"]):
        for key in ("goal", "obstacle", "introduced", "tested"):
            out.append(f"  card.five_rungs[{i}].{key} = {_cpp_string(rung[key])};\n")
    if "canon_hooks" in payload:
        out.append("  card.canon_hooks = {" + ", ".join(_cpp_string(x) for x in payload["canon_hooks"]) + "};\n")
    out.append("  engine.set_plot(std::move(card));\n")
    return "".join(out)


def _emit_enemy(payload: dict[str, Any]) -> str:
    out = ["  narrative::EnemyCard card;\n"]
    for key in ("id", "name", "family", "lesson", "verb", "telegraph", "counter",
                "failure_mode", "escalation_tiers", "silhouette", "palette", "audio_cue",
                "lore_line"):
        if key in payload:
            out.append(_field(key, payload[key]))
    for key in ("combo_partners", "canon_locks"):
        if key in payload:
            out.append(f"  card.{key} = {{" + ", ".join(_cpp_string(x) for x in payload[key]) + "};\n")
    if "fair_play" in payload:
        fair = payload["fair_play"]
        for key in ("max_simultaneous_count", "max_screen_coverage", "min_reaction_window_frames"):
            if key in fair:
                out.append(f"  card.fair_play.{key} = {fair[key]};\n")
    out.append("  if (!engine.add_enemy(std::move(card))) throw std::runtime_error(\"duplicate enemy id\");\n")
    return "".join(out)


def generate_cpp(envelope: dict[str, Any], source_root: Path) -> str:
    if envelope.get("schema_version") != "1.0.0":
        raise ImportError("unsupported schema_version")
    kind = envelope.get("artifact_type")
    if kind not in CARD_TYPES:
        raise ImportError("unsupported artifact_type")
    _only_keys(envelope, {"schema_version", "artifact_id", "artifact_type", "title",
                "source", "review", "canon", "payload"}, "envelope")
    review = _object(envelope.get("review"), "review")
    _only_keys(review, {"status", "approved_by", "approved_at_utc", "approval_method",
                "review_notes"}, "review")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._:-]{0,127}", str(envelope.get("artifact_id", ""))):
        raise ImportError("artifact_id has invalid syntax")
    if review.get("status") != "approved":
        raise ImportError("only human-approved artifacts may be imported")
    for key in ("approved_by", "approved_at_utc"):
        _string(review.get(key), f"review.{key}", required=True)
    if review.get("approval_method") != "human_application_action":
        raise ImportError("approval_method must be human_application_action")
    try:
        dt.datetime.fromisoformat(review["approved_at_utc"].replace("Z", "+00:00"))
    except ValueError as exc:
        raise ImportError("review.approved_at_utc must be an ISO-8601 timestamp") from exc
    if "review_notes" in review:
        _string(review["review_notes"], "review.review_notes")
    if "canon" in envelope:
        canon = _object(envelope["canon"], "canon")
        _only_keys(canon, {"locks", "hooks", "proposed_delta",
                    "established_fact_refs", "open_threads"}, "canon")
        for key in ("locks", "hooks", "established_fact_refs", "open_threads"):
            if key in canon:
                _strings(canon[key], f"canon.{key}")
        if "proposed_delta" in canon:
            _string(canon["proposed_delta"], "canon.proposed_delta")
    source = _object(envelope.get("source"), "source")
    _only_keys(source, {"repository", "commit", "path", "sha256", "source_artifact_id"}, "source")
    _verify_source(source, source_root)
    payload = _object(envelope.get("payload"), "payload")
    _validate_payload(kind, payload)

    artifact_id = _string(envelope.get("artifact_id"), "artifact_id", required=True)
    title = _string(envelope.get("title"), "title", required=True)
    out = [
        "// Generated by tools/import_narrative.py. Do not edit by hand.\n",
        "#include \"narrative/engine.hpp\"\n",
        "#include <stdexcept>\n#include <string>\n#include <utility>\n",
        "namespace narrative_generated {\n",
        f"const char* artifact_id() noexcept {{ return {_cpp_string(artifact_id)}; }}\n",
        f"const char* artifact_title() noexcept {{ return {_cpp_string(title)}; }}\n",
        f"const char* source_sha256() noexcept {{ return {_cpp_string(source['sha256'])}; }}\n",
        f"const char* approved_by() noexcept {{ return {_cpp_string(review['approved_by'])}; }}\n",
        "void add_to(narrative::NarrativeEngine& engine) {\n",
    ]
    if kind == "role_card":
        out.append(_emit_role(payload))
    elif kind == "plot_card":
        out.append(_emit_plot(payload))
    else:
        out.append(_emit_enemy(payload))
    out.extend(["}\n", "} // namespace narrative_generated\n"])
    return "".join(out)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", required=True, type=Path, help="approved interchange envelope JSON")
    parser.add_argument("--source-root", required=True, type=Path, help="local Script-Writer Git checkout")
    parser.add_argument("--output", required=True, type=Path, help="generated C++ source; must not exist")
    args = parser.parse_args(argv)
    try:
        envelope = json.loads(args.input.read_text(encoding="utf-8"))
        if not isinstance(envelope, dict):
            raise ImportError("envelope root must be an object")
        generated = generate_cpp(envelope, args.source_root)
        if args.output.exists():
            raise ImportError(f"refusing to overwrite existing output: {args.output}")
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(generated, encoding="utf-8", newline="\n")
    except (OSError, UnicodeError, json.JSONDecodeError, ImportError) as exc:
        print(f"import refused: {exc}", file=sys.stderr)
        return 2
    print(f"generated C++ importer source: {args.output}")
    print("Compile this source into the host target and call narrative_generated::add_to(engine).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
