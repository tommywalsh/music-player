# About

This is a music player app. It's meant to handle playing music on a desktop computer using a throwback text-based GUI.

It can be run in "standalone" mode, where a single app provides all functionality. This is the `music-player-standalone` executable.

However, it can also be run in a server-client mode, where there is a long-lived "backend" process which plays music and exposes an API on the user's desktop D-Bus session. This is the `music-server` executable.

This backend can be controlled by a separate frontend GUI app which can be started/stopped as desired (the `music-client` app).

The backend can also be controlled by other frontend apps that know how to use either the standardized MPRIS API, or this app's custom API.


# Music Collection Requirements

This app is intended to handle a MCotP-compliant music collection (see separate scanner README for details).

However, this app will work with any music collection where:

- There is a database providing the required metadata information
- The music can be accessed by URIs that are understood by GStreamer.

## Options

The target use case is an on-disk music collection which conforms to the Naming Convention of the People (see separate scanner README for details), which is the first option described below. However, the other four options should also work.

### Option 1: MCotP-Compliant Disk Storage

If your music collection is stored in a MCotP-style directory tree, then you can simply use the included scanner to generate a music database from your collection. The app can then use this database for access. This is the simplest option.

### Option 2: Custom Scanner Code

If your music collection is stored in a directory, but it does not follow MCotP conventions, you can likely still use the included scanner.  However, you will need to customize the code to deal with your storage scheme. See details in the scanner directory

### Option 3: Generate Your Own Database

The required database schema is published in the scanner directory. If you create an SQLite3 database that conforms to this schema, then this app will work with your database just fine.

### Option 4: Custom Database Code

This app knows how to work with SQLite3 databases which conform to the above-mentioned schema. However, this app's code could be relatively easily modified to provide music file access using any other type of database.

You would have to modify the code in the `backend/active/database` directory. See `database.h` for the API you would need to implement.

### Option 5: Custom Collection Code

If you don't want to use a database at all, you could still use this app. You would have to modify code in the `backend/active/collection` directory. See `collection.h` for the API you would need to implement.


# Build Requirements

- A compiler that can handle C++20 code
- A "modern" TurboVision install
- Curses library
- GStreamer
- GIO
- SQLite3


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
