# PUSHK Archiver: representation-first compression filter `spc`

[![Language](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Version](https://img.shields.io/badge/version-0.2.0-blue.svg)](https://github.com/vigatron/pushk2pre2spc/releases)
[![CMake](https://img.shields.io/badge/CMake-3.16+-green.svg)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Author](https://img.shields.io/badge/Author-Vigatron-blue.svg)](https://github.com/vigatron)

**Early-stage diagnostic tool** for the PUSHK Archiver project — a representation-first compression pipeline with the custom `spc` filter.

> Before compression, determine exactly which byte values (0–255) are actually used.

This utility implements only the representation-analysis stage (`pre`) of the pipeline:

```
pushk → pre → spc
```

## What it does

- Reads a block of any binary file (`-srcfile`, optional `-offset` and `-size`); source files up to 1 GiB are supported
- Detects which of the 256 possible byte values are present in the block
- Optionally writes a stat file with the per-symbol spectrum (`uint32_t spectrum[256]`, `spectrum[sym]++` over the loaded block)
- Prints the presence map and related results in several formats (see [Output formats](#output-formats))

## Building

➡️ [Build Instructions](docs/build.md) (CMake 3.16+, C++17 compiler; submodules are fetched with `git clone --recursive …` or `git submodule update --init --recursive`)

### Tests

After building into `build/`, run the test suite from the repository root:

```bash
python3 -m unittest discover -s tests
```

## Usage

```bash
pushk2pre2spc -srcfile <filename> [-offset N] [-size N] [-statfile <filename_stat>] [-show-* ...]
```

Parsed with the `vhlibargs` library (see [Dependencies](#dependencies)).

| Parameter | Description | Default |
| --- | --- | --- |
| `-v` / `--version` | Show app version (`pushk2pre2spc Version X.Y.Z`) and exit `0`; version is taken from `project()` in `CMakeLists.txt`; `-srcfile` is not required | — |
| `-h` / `--help` | Show version + CLI parameters usage and exit `0`; `-srcfile` is not required | — |
| `-srcfile <filename>` | Set source file name (binary file, absolute or relative path) | **required**\* |
| `-statfile <filename_stat>` | Create stat file with symbol spectrum (see [Stat file](#stat-file)) | — (not created) |
| `-offset <offset>` | Starting byte offset, `0..65535` | `0` |
| `-size <size>` | Number of bytes to read, `0..1073741824` (1 GiB); `0` reads until EOF | `0` |
| `-show-in-params` | Show input parameters (`Srcfile`/`Statfile`/`Offset`/`Size`) | off |
| `-show-bin-map` | Binary (HEX) map (see [Output formats](#output-formats)) | off |
| `-show-txt-map` | Text map 16×16 (`#` = present, `.` = absent) | off |
| `-show-size` | Distinct symbol count (size) | default† |
| `-show-json-out` | JSON output (`{ "fingerprint": [0, 1, …] }`, 256 values) | off |

\* `-srcfile` is required for every option except `-v`/`--version` and `-h`/`--help`.

† If no result option (`-show-bin-map`, `-show-txt-map`, `-show-size`, `-show-json-out`) is given, `-show-size` is used by default. `-show-in-params` alone does not count as a result option, so the default still applies.

The `-show-*` flags are combinable. `-show-in-params` is printed before processing; the result outputs are then printed in a fixed order (text map, binary map, size, JSON), independent of the order of options on the command line.

```bash
pushk2pre2spc -show-bin-map -srcfile examples/trix1.scr -offset 6144
7E8BC0800080F0807A8BC288F2FBFBE400000000000000000000000000000000

pushk2pre2spc -srcfile examples/trix1.scr -offset 6144
56
```

### Output formats

- **Text map** (`-show-txt-map`): 16 lines × 16 characters; `#` = value present, `.` = absent; rows and columns follow symbol values `0..255` in order.
- **Binary (HEX) map** (`-show-bin-map`): 64 hex characters (32 bytes packed bits); symbol `n` maps to byte `n/8`, bit `7-(n%8)` (MSB first).
- **Size** (`-show-size`): distinct symbol count as a single decimal number.
- **JSON** (`-show-json-out`): `{ "fingerprint": [0, 1, …] }` — 256 integers (`0`/`1`) indexed by symbol value.

### Stat file

A raw 1 KB binary dump of `uint32_t spectrum[256]` in native byte order, without a header: `spectrum[b]` is the number of occurrences of byte value `b` in the loaded block (i.e. `-offset`/`-size` apply). Written only when `-statfile` is given.

### Limits and exit codes

- The source file must be a regular file of at most 1 GiB (1073741824 bytes); larger files are rejected even if `-size` selects a smaller block.
- `-offset` must lie inside the file (`offset < file size`) and `-offset + -size` must not exceed the file size; out-of-range requests are errors, they are not clamped. An empty file therefore always fails (`offset 0` is already out of bounds).

| Exit code | Meaning |
| --- | --- |
| `0` | Success; also `-v`/`--version` and `-h`/`--help` |
| `1` | CLI/usage error (`EXIT_FAILURE`): no arguments, parse error (unknown or duplicated key, missing/invalid value, `-offset` out of range, `-size` over 1 GiB), missing `-srcfile`, unexpected positional arguments |
| `2` | `enErr_srcfile_missed` — source file does not exist or is not a regular file |
| `3` | `enErr_srcfile_bounds` — requested block is out of bounds (`offset`/`offset+size` outside the file) |
| `4` | `enErr_file_too_big` — source file is larger than 1 GiB |
| `5` | `enErr_statfile_failed` — stat file cannot be created or written |
| `6` | `enErr_srcfile_io` — source file cannot be opened or read (e.g. access denied) |
| `7` | `enErr_statfile_self` — `-statfile` resolves to the same file as `-srcfile`; refused to avoid overwriting the source |

Note: `runproc` reports codes `2`–`7` by exit status only, without printing its own diagnostic message; code `1` errors are printed (to stderr or stdout) by the parser/`main`.

## Dependencies

Submodules are located in `src/extmods/`:

| Library | Version | Repository | CMake target |
| --- | --- | --- | --- |
| vhlibplatform | 0.5.0 | https://github.com/vigatron/vhlibplatform | `vhlib_platform` (STATIC) |
| vhlibargs | 0.2.1 | https://github.com/vigatron/vhlibargs | `vhlib_args` (INTERFACE) |

> `vhlibplatform` — C++17 platform utilities (`verr`/`vok`/`verrmsg`, `VHBits`); `vhlibargs` — header-only C++17 command-line arguments parser. Clone recursively (`git clone --recursive …`) or run `git submodule update --init --recursive` to fetch them.

## License

MIT — see [LICENSE](LICENSE). Copyright 2026 V01G04A81 (Vigatron)
