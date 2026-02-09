# Building on Windows

This guide covers building raknet-c on Windows using different toolchains.

## Method 1: Visual Studio (Recommended)

### Prerequisites
- Visual Studio 2019 or later with C++ desktop development workload
- CMake support (included in VS installer)

### Steps

1. Open Visual Studio
2. Select "Open a local folder"
3. Navigate to the raknet-c directory
4. Visual Studio will automatically detect CMakeLists.txt
5. Select build configuration (Debug/Release) from toolbar
6. Build > Build All (Ctrl+Shift+B)

Binaries will be in: `out/build/x64-Debug/bin/` or `out/build/x64-Release/bin/`

## Method 2: CMake + Visual Studio Command Line

### Prerequisites
- Visual Studio 2019+ with C++ tools
- CMake 3.10+

### Steps

Open "Developer Command Prompt for VS":

```cmd
cd raknet-c
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

Binaries in: `build/bin/Release/`

## Method 3: MinGW-w64

### Prerequisites
- MinGW-w64 (download from https://www.mingw-w64.org/)
- CMake 3.10+

### Steps

```cmd
cd raknet-c
mkdir build
cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
```

Binaries in: `build/bin/`

## Method 4: MSYS2

### Prerequisites
- MSYS2 (download from https://www.msys2.org/)

### Steps

Open MSYS2 MINGW64 terminal:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake make

cd raknet-c
mkdir build && cd build
cmake -G "MSYS Makefiles" ..
make
```

## Method 5: CLion (JetBrains)

1. Open CLion
2. File > Open > Select raknet-c folder
3. CLion will auto-configure CMake
4. Click Build icon or Ctrl+F9

## Running Examples

### Server
```cmd
cd build\bin\Release
server_example.exe 19132
```

### Client
```cmd
cd build\bin\Release
client_example.exe 127.0.0.1 19132
```

## Firewall Configuration

Windows Firewall may block the examples. To allow:

1. Windows Security > Firewall & network protection
2. Allow an app through firewall
3. Add server_example.exe and client_example.exe
4. Check both Private and Public networks

## Common Issues

### WinSock Error
If you see "WSAStartup failed":
- Ensure ws2_32.lib is linked (CMake handles this automatically)
- Run as Administrator if needed

### Port Already in Use
Change the port number:
```cmd
server_example.exe 8888
client_example.exe 127.0.0.1 8888
```

### Visual Studio Can't Find CMake
- Install CMake from https://cmake.org/download/
- Add to PATH: `C:\Program Files\CMake\bin`

### MinGW Not Found
Add MinGW to PATH:
```cmd
set PATH=%PATH%;C:\mingw-w64\bin
```

## Integration with Your Project

### Visual Studio Project

Add to your project:
1. Right-click project > Properties
2. C/C++ > General > Additional Include Directories: `path\to\raknet-c\include`
3. Linker > General > Additional Library Directories: `path\to\raknet-c\build\lib\Release`
4. Linker > Input > Additional Dependencies: `raknet.lib;ws2_32.lib`

### CMake Project

```cmake
add_subdirectory(raknet-c)
target_link_libraries(your_app raknet-project)
```
