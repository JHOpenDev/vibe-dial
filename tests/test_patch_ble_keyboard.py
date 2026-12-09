import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "patch_ble_keyboard.py"
ORIGINAL = b"""void BleKeyboard::begin(void)
{
  BLEDevice::init(deviceName);
  hid->manufacturer()->setValue(deviceManufacturer);
  pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM_BOND);
}
"""


class PatchBleKeyboardTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.library = Path(self.temporary.name)
        self.source = self.library / "BleKeyboard.cpp"

    def tearDown(self):
        self.temporary.cleanup()

    def run_patch(self, *arguments):
        return subprocess.run(
            [sys.executable, str(SCRIPT), str(self.library), *arguments],
            check=False,
            capture_output=True,
            text=True,
        )

    def test_default_is_dry_run(self):
        self.source.write_bytes(ORIGINAL)
        result = self.run_patch()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("PATCH_REQUIRED: 3", result.stdout)
        self.assertEqual(self.source.read_bytes(), ORIGINAL)

    def test_write_is_complete_and_idempotent(self):
        self.source.write_bytes(ORIGINAL)
        first = self.run_patch("--write")
        self.assertEqual(first.returncode, 0, first.stderr)
        patched = self.source.read_text(encoding="utf-8")
        self.assertIn("BLEDevice::init(String(deviceName.c_str()));", patched)
        self.assertIn("setValue((uint8_t *)deviceManufacturer.c_str()", patched)
        self.assertIn("ESP_LE_AUTH_BOND", patched)
        self.assertNotIn("ESP_LE_AUTH_REQ_SC_MITM_BOND", patched)

        second = self.run_patch("--write")
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertIn("ALREADY_PATCHED: 3", second.stdout)

    def test_unexpected_source_is_refused_without_modification(self):
        content = b"unexpected upstream source\n"
        self.source.write_bytes(content)
        result = self.run_patch("--write")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("PATCH_REFUSED", result.stderr)
        self.assertEqual(self.source.read_bytes(), content)

    def test_ambiguous_source_is_refused_without_modification(self):
        content = ORIGINAL + ORIGINAL
        self.source.write_bytes(content)
        result = self.run_patch("--write")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.source.read_bytes(), content)


if __name__ == "__main__":
    unittest.main()
