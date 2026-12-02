# NManager

NManager is a simple GUI file manager that allows you to view, create, open, and delete files and folders. You can also send files and folders to the trash and restore or delete them from the trash. NManager is written in C++ and uses the Qt toolkit.

So far, NManager has only been built and tested on Linux.

## Building from source

### Requirements

* C++20 compiler (GCC or Clang)
* Build system (Make or Ninja; Ninja Multi-Config is used in provided presets)
* CMake (4.1 or later)
* Qt6 (if not already installed, install the package named `qt6-base` or similar)
* giomm (if not already installed, install the package named `glibmm` or similar)
* gvfs (if not already installed, install the package named `gvfs` or similar)
* Git
* Ccache (Optional; speeds up build times)

### Building and Running

* Clone NManager: `git clone https://github.com/DamareonC/nmanager.git`
* Move to NManager directory: `cd nmanager`
* Generate build files: `cmake --preset ninja-mc` (to use ccache, also pass in: -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
* Build NManager: `cmake --build build` (Debug build is default; pass in `--config Release` for Release build)
* Run NManager: `./build/Debug/nmanager` or `./build/Release/nmanager`

### Installing

NManager can be installed via `cmake --install build --config Release --strip`* (may require root privileges). On Linux, NManager will be located at `/usr/local/bin/nmanager` by default (this can be changed with the `--prefix` flag, e.g. `--prefix /usr` puts the binary at `/usr/bin/nmanager`).

If you wish to package NManager (e.g. as tar.gz, deb, rpm, AppImage and more) or create an installer script, run the `cpack -C Release` command in the `build` directory.