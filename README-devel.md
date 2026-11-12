## Code Organization

Code is organized into four main areas: frontend, backend, common, and application.

The backend is responsible for playing music and providing information about the music collection. There is currently only one backend option, which plays audio using gstreamer, and accesses music via an sqlite database.

The frontend is reponsible to communicating with an end user, or with some other entity. There are currently two frontend options:
- A Turbo Vision UI (90s-style graphical text in a terminal window)
- A DBUS server (which serves up an API to other apps on the system)

Common code is, as you'd expect, code that is used in both the frontend and in the backend.

The application code glues together frontends and backends into executables. Different executables can be built based upon which frontends and backends are desired.

## Build Process

Under most circumstations, you would build like this: `cd build && make`

Cmake is used to generate all of the files used by `make` to do this build. There are `CMakeLists.txt` files at all levels of the `src` tree, plus also at the top-level.

The top-level one defines the build process for all of the code. **BUT WHATEVER YOU DO, DO NOT RUN `cmake` FROM THE TOP LEVEL!!!**, as this will pollute the codebase with tons of generated files.

Typically, the above-mentioned `make` command will be able to pick up any changes that might get made to any `CMakeLists.txt` files. However, sometimes you might need (or want) to re-run the CMake process to regenerate the build files. Do that like so: `cd build && CMAKE_EXPORT_COMPILE_COMMANDS=1 cmake ..`
