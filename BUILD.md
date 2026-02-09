# Build Guide

This document provides detailed instructions for building raknet-c using different build systems.

## Quick Start

```bash
./build.sh
```

The build script will automatically detect and use CMake if available, otherwise fallback to Make.

## Build Systems

### CMake (Recommended)

CMake provides cross-platform build configuration and better IDE integration.

#### Basic Build

```bash
mkdir build
cd build
cmake ..
make
```

#### Build with Options

```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake -DBUILD_EXAMPLES=OFF ..
cmake -DBUILD_TESTS=ON ..
```

#### Install System-wide

```bash
sudo make install
```

#### Run Tests

```bash
ctest
```

Or run verbose tests:

```bash
ctest --verbose
```

### Make

Traditional Makefile-based build system.

#### Build Everything

```bash
make
```

#### Build Only Library

```bash
make lib
```

#### Build Only Examples

```bash
make examples
```

#### Install System-wide

```bash
sudo make install
```

#### Uninstall

```bash
sudo make uninstall
```

## Build Outputs

### CMake

- Library: `build/lib/libraknet.a`
- Examples: `build/bin/server_example`, `build/bin/client_example`
- Tests: `build/tests/test_*`

### Make

- Library: `build/lib/libraknet.a`
- Examples: `build/bin/server_example`, `build/bin/client_example`

## IDE Integration

### Visual Studio Code

Open the project folder in VS Code. Build tasks are pre-configured:

- `Ctrl+Shift+B` - Build with Make
- Tasks available via Command Palette:
  - Build with CMake
  - Clean
  - Run Server Example
  - Run Client Example

### CLion

Open the project folder. CLion will automatically detect CMakeLists.txt and configure the project.

### Visual Studio (Windows)

Use "Open Folder" feature with CMake support enabled. Visual Studio will automatically configure the project.

## Cross-Platform Notes

### Linux

Standard build works out of the box:

```bash
cmake .. && make
```

### macOS

Same as Linux. Ensure Xcode Command Line Tools are installed:

```bash
xcode-select --install
```

### Windows (WSL)

Use Windows Subsystem for Linux with Ubuntu:

```bash
sudo apt install build-essential cmake
cmake .. && make
```

### Windows (MinGW)

```bash
cmake -G "MinGW Makefiles" ..
mingw32-make
```

## Troubleshooting

### CMake Not Found

Install CMake:

```bash
sudo apt install cmake
```

Or download from https://cmake.org/download/

### Pthread Errors

Ensure pthread is available:

```bash
sudo apt install libpthread-stubs0-dev
```

### Permission Denied on Install

Use sudo:

```bash
sudo make install
```

### Network Errors in Tests

Ensure localhost is accessible and ports 7777-7778 are not in use.
