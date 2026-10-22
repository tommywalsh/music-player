# REQUIREMENTS

- A compiler that can handle C++20 code
- A "modern" TurboVision install
- Curses library
- GStreamer
- GIO
- SQLite3
- nlohmann::json

## Turbo Vision

Turbo Vision is a 1990s UI framework. It's graphical, but runs in a terminal in
text mode.

You can get the code here: https://github.com/magiblot/tvision  Store the code in
a separate area from this repository.

You will need to build the libraries using C++20 mode. Like this:
`CMAKE_CXX_STANDARD=C++20 cmake . && make`

After doing the build, you will need to copy the library and include files from
your Turbovision install into this codebase, like so:
```
mkdir -p 3p/tvision/include
mkdir -p 3p/tvision/lib
cp -r /path/to/turbovision/include/* 3p/tvision/include
cp /path/to/turbovision/build/libtvision.a 3p/tvision/build
```

## Curses

Curses is a widely-used library, which allows fine control of the appearance of
terminal windows.

Your computer probably already has it installed. If not, your package manager
surely will have it. Just install it using whatever method is standard for your 
OS/distribution.

## GStreamer

GStreamer is a multimedia library based on GLib. It can do lots of cool things
with video, signal processing, live streaming, etc. But we are solely using it to
play simple audio files. 

This project requres version 1.0 of GStreamer. Chances are that your package manager will have a development version of this library (e.g. `apt-get install libgstreamer1.0-dev`).
That is all that is needed to compile/build this project.

However, GStreamer also has lots of plugins and associated libraries for hanging
various codecs, hardware, etc. You may also need to install one or more of these,
depending on your audio setup and the types of audio files you want to play.

## GIO

GIO is used for "DBUS" interactions. GIO is generally shipped alongside GLib,
which is already a requirement for GStreamer. So, there probably will not be a need
to do any special installation step here.

## SQLite3

This is a simple, very-widely-used database. It's almost certaintly already installed on your system as an application.
But, you might need to install a "development" package in order for this codebase to build.
(e.g. `apt-get install libsqlite3-dev`)

## nlohmann::json

This is a C++ library for working with JSON data. You can simply copy the latest `json.hpp` file from the [github releases page](https://github.com/nlohmann/json/releases) into the local `3p` directory
