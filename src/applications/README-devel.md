This directory contains code that glues together backends and frontends to make executables.

`main.cpp` will provide the application's `main` code. This will need to be linked with some other file that provides a global object which implements the `AppConfiguration` interface (see `main.h`).

To make a new application, merely add a new configuration source file (see `server.cpp` for an example), then add a new rule to the `CMakeLists.txt` file.
