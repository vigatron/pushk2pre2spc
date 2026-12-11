# Build Instructions

## Prerequisites

- **CMake 3.16+**
- **C++17 compiler** (GCC 7+, Clang 6+, MSVC 2017+)

## Building

```bash
# Clone the repository (with submodules: src/extmods/vhlibplatform, src/extmods/vhlibargs)
git clone --recursive https://github.com/vigatron/pushk2pre2spc.git
cd pushk2pre2spc
# If cloned without --recursive, initialize the submodule manually:
# git submodule update --init --recursive

# Create build directory
mkdir build && cd build

# Configure and build
cmake ..
cmake --build . --config Release

# (Optional) Install system-wide
sudo cmake --install .
```

## Resulting Binary

```bash
pushk2pre2spc
```
