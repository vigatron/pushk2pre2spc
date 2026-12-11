import json
import os
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent
REPO_DIR = BASE_DIR.parent
EXAMPLES_DIR = REPO_DIR / "examples"
EXAMPLE_FILE = EXAMPLES_DIR / "trix1.scr"
EXAMPLE_OFFS = "6144"
EXPECTED_BIN_MAP = "7E8BC0800080F0807A8BC288F2FBFBE400000000000000000000000000000000"
EXPECTED_COUNT = "56"
MAX_FILE_SIZE = 1024 * 1024 * 1024

RC_OK = 0
RC_CLI = 1
RC_SRCFILE_MISSED = 2
RC_SRCFILE_BOUNDS = 3
RC_FILE_TOO_BIG = 4
RC_STATFILE_FAILED = 5
RC_SRCFILE_IO = 6
RC_STATFILE_SELF = 7


def _default_tool_path():
    name = "pushk2pre2spc.exe" if os.name == "nt" else "pushk2pre2spc"
    return REPO_DIR / "build" / name


TOOL = Path(os.environ.get("PUSHK2PRE2SPC", str(_default_tool_path())))


def _project_version():
    content = (REPO_DIR / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(
        r"project\s*\(\s*pushk2pre2spc\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)",
        content,
    )
    if not match:
        raise RuntimeError("project version not found in CMakeLists.txt")
    return match.group(1)


PROJECT_VERSION = _project_version()
EXPECTED_VERSION_LINE = f"pushk2pre2spc Version {PROJECT_VERSION}"


def setUpModule():
    if not TOOL.is_file():
        raise unittest.SkipTest(f"tool binary not found: {TOOL}")


def run_tool(*args, cwd=None):
    command = [str(TOOL)]
    command.extend(str(arg) for arg in args)
    return subprocess.run(
        command,
        capture_output=True,
        text=True,
        timeout=30,
        cwd=cwd,
    )


def load_block(offset, size=0):
    data = EXAMPLE_FILE.read_bytes()
    end = len(data) if size == 0 else offset + size
    return data[offset:end]


def presence_map(block):
    present = [0] * 256
    for value in block:
        present[value] = 1
    return present


def expected_text_map(present):
    lines = []
    for row in range(16):
        start = row * 16
        lines.append(
            "".join("#" if present[start + col] else "." for col in range(16))
        )
    return "\n".join(lines) + "\n"


def expected_bin_map(present):
    packed = bytearray(32)
    for index, value in enumerate(present):
        if value:
            packed[index // 8] |= 1 << (7 - (index % 8))
    return "".join(f"{byte:02X}" for byte in packed) + "\n"


def expected_json(present):
    values = ", ".join(str(value) for value in present)
    return '{ "fingerprint": [' + values + "] }\n"


class TestPushk2Pre2Spc(unittest.TestCase):
    # ------------------------------------------------------------------
    # Result formats
    # ------------------------------------------------------------------
    def test_bin_map_success(self):
        result = run_tool("-show-bin-map", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, EXPECTED_BIN_MAP + "\n")

    def test_size_success(self):
        result = run_tool("-show-size", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout.strip(), EXPECTED_COUNT)

    def test_default_show_size(self):
        # No -show-* option at all: -show-size is used by default
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout.strip(), EXPECTED_COUNT)

    def test_full_file_default_size(self):
        block = load_block(0)
        result = run_tool("-srcfile", EXAMPLE_FILE)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout.strip(), str(len(set(block))))

    def test_txt_map_exact(self):
        block = load_block(int(EXAMPLE_OFFS))
        present = presence_map(block)
        result = run_tool("-show-txt-map", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, expected_text_map(present))

    def test_json_exact(self):
        block = load_block(int(EXAMPLE_OFFS))
        present = presence_map(block)
        result = run_tool("-show-json-out", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, expected_json(present))

        parsed = json.loads(result.stdout)
        self.assertEqual(list(parsed["fingerprint"]), present)

    def test_combined_outputs_order(self):
        block = load_block(int(EXAMPLE_OFFS))
        present = presence_map(block)
        expected = (
            expected_text_map(present)
            + expected_bin_map(present)
            + f"{sum(present)}\n"
            + expected_json(present)
        )
        result = run_tool("-show-json-out", "-show-size", "-show-txt-map",
                          "-show-bin-map", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, expected)

    def test_size_selects_block(self):
        size = 16
        block = load_block(int(EXAMPLE_OFFS), size)
        result = run_tool("-show-size", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS, "-size", str(size))
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout.strip(), str(len(set(block))))

    def test_exact_remaining_size(self):
        offset = int(EXAMPLE_OFFS)
        size = EXAMPLE_FILE.stat().st_size - offset
        result = run_tool("-show-size", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS, "-size", str(size))
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout.strip(), EXPECTED_COUNT)

    def test_show_in_params(self):
        size = 100
        block = load_block(int(EXAMPLE_OFFS), size)
        expected = (
            f"Srcfile: {EXAMPLE_FILE}\n"
            "Statfile: <none>\n"
            f"Offset: {EXAMPLE_OFFS}\n"
            f"Size: {size}\n"
            f"{len(set(block))}\n"
        )
        result = run_tool("-show-in-params", "-srcfile", EXAMPLE_FILE,
                          "-offset", EXAMPLE_OFFS, "-size", str(size))
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, expected)

    # ------------------------------------------------------------------
    # Stat file
    # ------------------------------------------------------------------
    def test_statfile_spectrum(self):
        size = 128
        block = load_block(int(EXAMPLE_OFFS), size)
        with tempfile.TemporaryDirectory() as tmpdir:
            stat_path = Path(tmpdir) / "stat.bin"
            result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS,
                              "-size", str(size), "-statfile", stat_path)
            self.assertEqual(result.returncode, RC_OK)
            self.assertEqual(stat_path.stat().st_size, 1024)

            spectrum = list(struct.unpack("=256I", stat_path.read_bytes()))
            expected = [0] * 256
            for byte in block:
                expected[byte] += 1
            self.assertEqual(spectrum, expected)
            self.assertEqual(sum(spectrum), len(block))
            self.assertEqual(sum(1 for v in spectrum if v), len(set(block)))

    def test_statfile_unwritable(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            bad_path = Path(tmpdir) / "no_such_dir" / "stat.bin"
            result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS,
                              "-statfile", bad_path)
            self.assertEqual(result.returncode, RC_STATFILE_FAILED)

    def test_statfile_same_as_srcfile(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            src_path = Path(tmpdir) / "src.bin"
            shutil.copyfile(EXAMPLE_FILE, src_path)
            before = src_path.read_bytes()

            result = run_tool("-srcfile", src_path, "-statfile", src_path)
            self.assertEqual(result.returncode, RC_STATFILE_SELF)
            self.assertEqual(src_path.read_bytes(), before)

    def test_statfile_same_as_srcfile_normalized(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            src_path = Path(tmpdir) / "src.bin"
            shutil.copyfile(EXAMPLE_FILE, src_path)
            sub_dir = Path(tmpdir) / "sub"
            sub_dir.mkdir()
            alias_path = sub_dir / ".." / "src.bin"

            result = run_tool("-srcfile", src_path, "-statfile", alias_path)
            self.assertEqual(result.returncode, RC_STATFILE_SELF)
            self.assertEqual(src_path.read_bytes(), EXAMPLE_FILE.read_bytes())

    @unittest.skipUnless(os.name == "posix", "hard links require POSIX")
    def test_statfile_hardlink_to_srcfile(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            src_path = Path(tmpdir) / "src.bin"
            link_path = Path(tmpdir) / "link.bin"
            shutil.copyfile(EXAMPLE_FILE, src_path)
            try:
                os.link(src_path, link_path)
            except OSError as exc:
                self.skipTest(f"hard links are not supported: {exc}")

            result = run_tool("-srcfile", src_path, "-statfile", link_path)
            self.assertEqual(result.returncode, RC_STATFILE_SELF)
            self.assertEqual(src_path.read_bytes(), EXAMPLE_FILE.read_bytes())

    @unittest.skipUnless(os.name == "posix", "symlinks require POSIX")
    def test_statfile_symlink_to_srcfile(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            src_path = Path(tmpdir) / "src.bin"
            link_path = Path(tmpdir) / "link.bin"
            shutil.copyfile(EXAMPLE_FILE, src_path)
            os.symlink(src_path.name, link_path)

            result = run_tool("-srcfile", src_path, "-statfile", link_path)
            self.assertEqual(result.returncode, RC_STATFILE_SELF)
            self.assertEqual(src_path.read_bytes(), EXAMPLE_FILE.read_bytes())

    # ------------------------------------------------------------------
    # Source file errors
    # ------------------------------------------------------------------
    def test_missing_srcfile(self):
        result = run_tool("-show-bin-map", "-srcfile",
                          REPO_DIR / "exampl" / "trix1.scr",
                          "-offset", EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_SRCFILE_MISSED)

    def test_directory_as_srcfile(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            result = run_tool("-srcfile", Path(tmpdir))
            self.assertEqual(result.returncode, RC_SRCFILE_MISSED)

    def test_empty_file_bounds(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            empty_path = Path(tmpdir) / "empty.bin"
            empty_path.touch()
            result = run_tool("-srcfile", empty_path)
            self.assertEqual(result.returncode, RC_SRCFILE_BOUNDS)

    def test_offset_at_eof_bounds(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", "65535")
        self.assertEqual(result.returncode, RC_SRCFILE_BOUNDS)

    def test_offset_plus_size_over_bounds(self):
        size = EXAMPLE_FILE.stat().st_size - int(EXAMPLE_OFFS) + 1
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", EXAMPLE_OFFS,
                          "-size", str(size))
        self.assertEqual(result.returncode, RC_SRCFILE_BOUNDS)

    @unittest.skipUnless(os.name == "posix", "sparse files require POSIX")
    def test_file_too_big(self):
        with tempfile.NamedTemporaryFile() as big_file:
            try:
                big_file.truncate(MAX_FILE_SIZE + 1)
            except OSError as exc:
                self.skipTest(f"sparse files are not supported: {exc}")
            result = run_tool("-srcfile", big_file.name, "-size", "10")
            self.assertEqual(result.returncode, RC_FILE_TOO_BIG)

    @unittest.skipIf(not hasattr(os, "geteuid") or os.geteuid() == 0,
                     "permission checks require a non-root POSIX user")
    def test_unreadable_srcfile(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            src_path = Path(tmpdir) / "src.bin"
            shutil.copyfile(EXAMPLE_FILE, src_path)
            os.chmod(src_path, 0)
            if os.access(src_path, os.R_OK):
                os.chmod(src_path, 0o600)
                self.skipTest("permissions are not enforced on this filesystem")
            try:
                result = run_tool("-srcfile", src_path)
            finally:
                os.chmod(src_path, 0o600)
            self.assertEqual(result.returncode, RC_SRCFILE_IO)

    @unittest.skipIf(not hasattr(os, "geteuid") or os.geteuid() == 0,
                     "permission checks require a non-root POSIX user")
    def test_unreadable_source_directory(self):
        with tempfile.TemporaryDirectory() as tmpdir:
            src_path = Path(tmpdir) / "src.bin"
            shutil.copyfile(EXAMPLE_FILE, src_path)
            os.chmod(tmpdir, 0)
            try:
                if os.access(src_path, os.F_OK):
                    self.skipTest("permissions are not enforced on this filesystem")
                result = run_tool("-srcfile", src_path)
            finally:
                os.chmod(tmpdir, 0o700)
            self.assertEqual(result.returncode, RC_SRCFILE_IO)

    # ------------------------------------------------------------------
    # CLI parsing
    # ------------------------------------------------------------------
    def test_version_short(self):
        result = run_tool("-v")
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, EXPECTED_VERSION_LINE + "\n")

    def test_version_long(self):
        result = run_tool("--version")
        self.assertEqual(result.returncode, RC_OK)
        self.assertEqual(result.stdout, EXPECTED_VERSION_LINE + "\n")

    def test_help_short(self):
        result = run_tool("-h")
        self.assertEqual(result.returncode, RC_OK)
        self.assertIn(EXPECTED_VERSION_LINE, result.stdout)
        self.assertIn("-srcfile", result.stdout)
        self.assertIn("-show-bin-map", result.stdout)

    def test_help_long(self):
        result = run_tool("--help")
        self.assertEqual(result.returncode, RC_OK)
        self.assertIn(EXPECTED_VERSION_LINE, result.stdout)
        self.assertIn("-statfile", result.stdout)

    def test_no_args(self):
        result = run_tool()
        self.assertEqual(result.returncode, RC_CLI)
        self.assertIn("-srcfile", result.stdout + result.stderr)

    def test_missing_srcfile_argument(self):
        # -srcfile is required for every option except -h/-v
        result = run_tool("-show-size")
        self.assertEqual(result.returncode, RC_CLI)
        self.assertIn("-srcfile is required", result.stderr)

    def test_old_positional_style_rejected(self):
        result = run_tool("n", EXAMPLE_FILE, EXAMPLE_OFFS)
        self.assertEqual(result.returncode, RC_CLI)

    def test_unknown_key_rejected(self):
        result = run_tool("-zzz", "-srcfile", EXAMPLE_FILE)
        self.assertEqual(result.returncode, RC_CLI)

    def test_key_without_value_rejected(self):
        result = run_tool("-srcfile")
        self.assertEqual(result.returncode, RC_CLI)

    def test_duplicated_key_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE,
                          "-srcfile", EXAMPLE_FILE)
        self.assertEqual(result.returncode, RC_CLI)

    def test_offset_out_of_range_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", "65536")
        self.assertEqual(result.returncode, RC_CLI)

    def test_offset_not_a_number_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", "abc")
        self.assertEqual(result.returncode, RC_CLI)

    def test_offset_negative_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-offset", "-1")
        self.assertEqual(result.returncode, RC_CLI)

    def test_size_over_limit_rejected(self):
        result = run_tool("-srcfile", EXAMPLE_FILE, "-size", "1073741825")
        self.assertEqual(result.returncode, RC_CLI)

    # ------------------------------------------------------------------
    # Documentation consistency
    # ------------------------------------------------------------------
    def test_readme_badge_version(self):
        readme = (REPO_DIR / "README.md").read_text(encoding="utf-8")
        match = re.search(r"badge/version-([0-9]+\.[0-9]+\.[0-9]+)-", readme)
        self.assertIsNotNone(match, "version badge not found in README.md")
        self.assertEqual(match.group(1), PROJECT_VERSION)


if __name__ == "__main__":
    unittest.main()
