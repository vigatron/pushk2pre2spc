import unittest
import subprocess
import os
import struct
import tempfile

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
BUILD_DIR = os.path.join(BASE_DIR, "..", "build")
EXAMPLES_DIR = os.path.join(BASE_DIR, "..", "examples")

TOOL_NAME = "pushk2pre2spc"
TOOL = os.path.join(BUILD_DIR, TOOL_NAME)
EXAMPLE_FILE = os.path.join(EXAMPLES_DIR, "trix1.scr")
EXAMPLE_OFFS = "6144"
EXPECTED_BIN_MAP = "7E8BC0800080F0807A8BC288F2FBFBE400000000000000000000000000000000"
EXPECTED_COUNT = "56"
EXPECTED_VERSION_LINE = "pushk2pre2spc Version 0.2.0"


def run_tool(*args):
    return subprocess.run(
        [TOOL, *args],
        capture_output=True,
        text=True
    )


class TestMyProgram(unittest.TestCase):
    def test_success_case(self):
        result = run_tool("-show-bin-map", "-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, 0)
        self.assertIn(EXPECTED_BIN_MAP, result.stdout)

    def test_success_case_s(self):
        result = run_tool("-show-size", "-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.strip(), EXPECTED_COUNT)

    def test_default_show_size(self):
        # No -show-* option at all: -show-size is used by default
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.strip(), EXPECTED_COUNT)

    def test_error_case(self):
        result = run_tool("-show-bin-map",
                          "-srcfile", os.path.join(BASE_DIR, "..", "exampl", "trix1.scr"),
                          "-offset", EXAMPLE_OFFS)
        self.assertNotEqual(result.returncode, 0)

    def test_version_short(self):
        result = run_tool("-v")
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.strip(), EXPECTED_VERSION_LINE)

    def test_version_long(self):
        result = run_tool("--version")
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.strip(), EXPECTED_VERSION_LINE)

    def test_help_short(self):
        result = run_tool("-h")
        self.assertEqual(result.returncode, 0)
        self.assertIn(EXPECTED_VERSION_LINE, result.stdout)
        self.assertIn("-srcfile", result.stdout)
        self.assertIn("-show-bin-map", result.stdout)

    def test_help_long(self):
        result = run_tool("--help")
        self.assertEqual(result.returncode, 0)
        self.assertIn(EXPECTED_VERSION_LINE, result.stdout)
        self.assertIn("-statfile", result.stdout)

    def test_no_args(self):
        result = run_tool()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("-srcfile", result.stdout + result.stderr)

    def test_missing_srcfile(self):
        # -srcfile is required for every option except -h/-v
        result = run_tool("-show-size")
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("-srcfile is required", result.stderr)

    def test_old_positional_style_rejected(self):
        result = run_tool("n", EXAMPLE_FILE, EXAMPLE_OFFS)
        self.assertNotEqual(result.returncode, 0)

    def test_unknown_key_rejected(self):
        result = run_tool("-zzz", "-srcfile", EXAMPLE_FILE)
        self.assertNotEqual(result.returncode, 0)

    def test_key_without_value_rejected(self):
        result = run_tool("-srcfile")
        self.assertNotEqual(result.returncode, 0)

    def test_duplicated_key_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-srcfile", EXAMPLE_FILE)
        self.assertNotEqual(result.returncode, 0)

    def test_offset_out_of_range_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", "65536")
        self.assertNotEqual(result.returncode, 0)

    def test_offset_not_a_number_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", "abc")
        self.assertNotEqual(result.returncode, 0)

    def test_show_in_params(self):
        result = run_tool("-show-in-params", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS, "-size", "100")
        self.assertEqual(result.returncode, 0)
        self.assertIn("Srcfile:", result.stdout)
        self.assertIn("Offset: 6144", result.stdout)
        self.assertIn("Size: 100", result.stdout)

    def test_size_limits_block(self):
        size = 16
        with open(EXAMPLE_FILE, "rb") as f:
            block = f.read()[int(EXAMPLE_OFFS):int(EXAMPLE_OFFS) + size]
        result = run_tool("-show-size", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS, "-size", str(size))
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.strip(), str(len(set(block))))

    def test_combined_show_options(self):
        result = run_tool("-show-txt-map", "-show-json-out",
                          "-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, 0)
        self.assertIn("#", result.stdout)
        self.assertIn('"fingerprint"', result.stdout)

    def test_statfile_spectrum(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            stat_path = os.path.join(tmpdir, "stat.bin")
            result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS,
                              "-statfile", stat_path)
            self.assertEqual(result.returncode, 0)
            self.assertEqual(os.path.getsize(stat_path), 1024)

            with open(stat_path, "rb") as f:
                spectrum = struct.unpack("<256I", f.read())
            with open(EXAMPLE_FILE, "rb") as f:
                block = f.read()[int(EXAMPLE_OFFS):]
            expected = [0] * 256
            for byte in block:
                expected[byte] += 1
            self.assertEqual(list(spectrum), expected)
            self.assertEqual(sum(spectrum), len(block))
            self.assertEqual(sum(1 for v in spectrum if v), int(EXPECTED_COUNT))

    def test_statfile_unwritable(self):
        bad_path = os.path.join(tempfile.gettempdir(), "pushk_no_such_dir_9f3", "stat.bin")
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS,
                          "-statfile", bad_path)
        self.assertNotEqual(result.returncode, 0)


if __name__ == "__main__":
    unittest.main()
