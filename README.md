# REQUIREMENTS

- A compiler that can handle C++20 code
- A "modern" TurboVision install
- Curses library

## Turbo Vision

Turbo Vision is a 1990s UI framework. It's graphical, but runs in a terminal in text mode.

You can get the code here: https://github.com/magiblot/tvision  Store the code in a separate area from this repository.

You will need to build the libraries using C++20 mode. Like this:
`CMAKE_CXX_STANDARD=C++20 cmake . && make`

After doing the build, you will need to copy the library and include files from your Turbovision install into this codebase, like so:
```
mkdir -p 3p/tvision/include
mkdir -p 3p/tvision/lib
cp -r /path/to/turbovision/include/* 3p/tvision/include
cp /path/to/turbovision/build/libtvision.a 3p/tvision/build
```

## Curses

Curses is a widely-used library, which allows fine control of the appearance of terminal windows.

Your computer probably already has it installed. If not, your package manager surely will have it. Just install it using whatever method is standard for your OS/distribution.
