# PUSHK Archiver: representation-first compression filter `spc` 

[![Language](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Version](https://img.shields.io/badge/version-0.2.0-blue.svg)](README.md)
[![CMake](https://img.shields.io/badge/CMake-3.16+-green.svg)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Author](https://img.shields.io/badge/Author-Vigatron-blue.svg)](https://github.com/vigatron)
[![Date](https://img.shields.io/badge/Date-2026-orange.svg)](https://github.com/vigatron/pushk2pre2spc/releases)

**Early-stage diagnostic tool** for the PUSHK Archiver project — a representation-first compression pipeline with the custom `spc` filter. (MIT License)

---

## Project Description

`pushk2pre2spc` is the second practical utility in the **PUSHK Archiver** series.

It follows the **representation-first** philosophy:

> Before compression, determine exactly which byte values (0–255) are actually used.

This information becomes the foundation for subsequent compression stages:

pushk → pre → spc

Currently, the tool implements only the **representation analysis stage** (`pre`) and outputs a human-readable presence map.

---

## Features

- Reads any binary file (`-srcfile`) with optional `-offset` and `-size`
- Optionally writes a 1 KB stat file with the per-symbol spectrum (`uint32_t spectrum[256]`, `spectrum[sym]++`)
- Detects which of the 256 possible byte values are present
- Outputs a **16×16 visual map**
  - `#` = present
  - `.` = absent
- Written in modern **C++17**
- Header-only modules
- Header-only external submodule `vhlibargs` (see External Dependencies)
- External submodule `vhlibplatform` (STATIC library, `verr`/`vok`/`verrmsg` platform utilities)
- Extremely lightweight and fast
- Supports source files up to **1 GB** (larger files are rejected with error)

---

## Command Line CLI

```bash
pushk2pre2spc <options> -srcfile <filename> [-offset N] [-size N]
```

Parsed with the `vhlibargs` library (see External Dependencies).

### Parameters

| Parameter | Description | Default | Options / Details |
| --- | --- | --- | --- |
| ``-v`` / ``--version`` | Show app version (`pushk2pre2spc Version X.Y.Z`) and exit ``0`` | — | Version is taken from ``project()`` in CMakeLists.txt; ``-srcfile`` is not required |
| ``-h`` / ``--help`` | Show version + CLI parameters usage and exit ``0`` | — | ``-srcfile`` is not required |
| ``-srcfile <filename>`` | Set source file name (binary file, full or relative path) | required | **Required for every option except ``-v``/``--version`` and ``-h``/``--help``** |
| ``-statfile <filename_stat>`` | Create stat file with syms spectrum (1 KB binary ``uint32_t spectrum[256]``, ``spectrum[sym]++`` over the loaded block) | — (not created) | Optional |
| ``-offset <offset>`` | Starting byte offset, ``0..65535`` | ``0`` | Defines where reading begins |
| ``-size <size>`` | Number of bytes to read | ``0`` | If not specified / ``0`` — reads until EOF; <br>**max 1 GB** — larger values are rejected with error |

### Options (show flags, combinable)

| Option | Description |
| --- | --- |
| ``-show-in-params`` | Show input parameters |
| ``-show-bin-map`` | Binary (HEX) map |
| ``-show-txt-map`` | Text map |
| ``-show-size`` | Distinct symbol count (size) |
| ``-show-json-out`` | JSON output |

If no `-show-*` result option is given, ``-show-size`` is used by default.

```bash
pushk2pre2spc -show-bin-map -srcfile examples/trix1.scr -offset 6144
pushk2pre2spc -srcfile examples/trix1.scr -offset 6144 -statfile stat.bin
```

---

### External Dependencies

Submodules are located in `src/extmods/`:

| Library | Version | Repository |
| --- | --- | --- |
| vhlibplatform | 0.5.0 | https://github.com/vigatron/vhlibplatform |
| vhlibargs | 0.2.1 | https://github.com/vigatron/vhlibargs |

> `vhlibplatform` — C++17 platform utilities (CMake STATIC target `vhlib_platform`: `verr`/`vok`/`verrmsg`, `VHBits`); `vhlibargs` — header-only C++17 command-line arguments parser (CMake INTERFACE target `vhlib_args`). Clone recursively (`git clone --recursive …`) or run `git submodule update --init --recursive` to fetch them.

---

## Building

➡️ [Build Instructions](docs/build.md)

---

**Copyright 2026 V01G04A81**
