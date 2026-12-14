import hashlib
import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools.import_narrative import ImportError, generate_cpp


class NarrativeImporterTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.source_root = Path(self.temp.name)
        self.payload_bytes = json.dumps({
            "id": "hero-01", "name": "Hero", "function": "Protagonist",
            "want": "Protect", "need": "Trust", "wound": "Loss",
            "lie": "Alone is safe", "verb": "Protects", "cost": "Trust",
            "arc": {"start_state": "Alone", "turning_state": "Accepts help",
                    "end_state": "Leads"},
            "mechanical_expression": "Calls allies",
            "visual_signature": ["cloak", "sword", "halo"],
        }, separators=(",", ":")).encode()
        self.envelope = {
            "schema_version": "1.0.0",
            "artifact_id": "sw:role_card:0123456789abcdef",
            "artifact_type": "role_card",
            "title": "Hero",
            "source": {
                "repository": "ljrseals-dev/Script-Writer",
                "commit": "a" * 40,
                "path": "cards/hero.json",
                "sha256": hashlib.sha256(self.payload_bytes).hexdigest(),
            },
            "review": {
                "status": "approved", "approved_by": "writer",
                "approved_at_utc": "2026-12-14T00:00:00Z",
                "approval_method": "human_application_action",
            },
            "payload": json.loads(self.payload_bytes),
        }

    def _git_show(self, *args, **kwargs):
        class Result:
            stdout = self.payload_bytes
        return Result()

    def test_approved_role_generates_typed_cpp(self):
        with patch("tools.import_narrative.subprocess.run", side_effect=self._git_show):
            generated = generate_cpp(self.envelope, self.source_root)
        self.assertIn("narrative::RoleCard card", generated)
        self.assertIn("RoleFunction::Protagonist", generated)
        self.assertIn("engine.add_role", generated)
        self.assertIn(self.envelope["source"]["sha256"], generated)

    def test_draft_artifact_is_rejected(self):
        self.envelope["review"]["status"] = "draft"
        with patch("tools.import_narrative.subprocess.run", side_effect=self._git_show):
            with self.assertRaisesRegex(ImportError, "only human-approved"):
                generate_cpp(self.envelope, self.source_root)

    def test_source_hash_mismatch_is_rejected(self):
        self.envelope["source"]["sha256"] = "0" * 64
        with patch("tools.import_narrative.subprocess.run", side_effect=self._git_show):
            with self.assertRaisesRegex(ImportError, "SHA-256 mismatch"):
                generate_cpp(self.envelope, self.source_root)

    def test_unknown_payload_field_is_rejected(self):
        self.envelope["payload"]["unrecognized"] = "silently dropping this is forbidden"
        with patch("tools.import_narrative.subprocess.run", side_effect=self._git_show):
            with self.assertRaisesRegex(ImportError, "unknown fields"):
                generate_cpp(self.envelope, self.source_root)

    def test_invalid_role_function_is_rejected(self):
        self.envelope["payload"]["function"] = "Obstacle-Person"
        with patch("tools.import_narrative.subprocess.run", side_effect=self._git_show):
            with self.assertRaisesRegex(ImportError, "RoleFunction"):
                generate_cpp(self.envelope, self.source_root)


if __name__ == "__main__":
    unittest.main()
