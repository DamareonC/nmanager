# NManager

NManager is a simple GUI file manager that allows you to view, create, open, and delete files and folders. NManager is written in C++ and uses the Qt toolkit.

So far, NManager has only been built and tested on Linux.

## Building from source

### Requirements

* C++20 compiler (GCC or Clang)
* Build system (Make or Ninja; Ninja is used in provided presets)
* CMake (3.16 or later)
* Qt6 (on Linux, install via your distro's package manager; the package will be named `qt6-base` or similar)
* GIO/GLib (should be pre-installed on most Linux distros; if not, look for the package `glib`, `glib2`, or similar)
* Git

### Building and Running

* Clone NManager: `git clone https://github.com/DamareonC/nmanager.git`
* Move to NManager directory: `cd nmanager`
* Generate build files: `cmake -B build`*
* Build NManager: `cmake --build build`
* Run NManager: `./build/nmanager`

*Debug and Release presets are provided, and can be run with `cmake --preset debug` or `cmake --preset release` respectively

### Installing

NManager can be installed via `cmake --install build`* (may require root privileges). On Linux, NManager will be located at `/usr/local/bin/nmanager` by default.

If you wish to package NManager (e.g. as tar.gz, deb, rpm, AppImage and more) or create an installer script, run the `cpack` command in the `build`* directory.

*If the Debug or Release presets was used, use `build/debug` or `build/release` (respectively) instead