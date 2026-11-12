## Code Organization

Code is organized into several "modules". These are not C++ modules, just subdirectories that hold related code.

There is also a small bit of application code, which glues together functionality from the various modules. Most of the work is done inside the modules.

Each module is built separately, and provides a "public header". The public header has the same name as the directory (e.g. "database/database.h"), and it contains all the stuff that other modules might want to use.

### Adding a new module

- Create a new subdirectory to contain the new module's code (e.g. "mymodule")
- Create a public header (e.g. "mymodule/mymodule.h"). This is where you put any declarations that other modules might want to use
- Create a new `CMakeLists.txt` in your subdirectory. In here you list all of your module's source files, and provide any rules specific to your module. See the other modules for examples.
- Add your new subdirectory to `src/CMakeLists.txt` alongside the others.

## Build Process

Under most circumstations, you would build like this: `cd build && make`

Cmake is used to generate all of the files used by `make` to do this build. There are `CMakeLists.txt` files at all levels of the `src` tree, plus also at the top-level.

The top-level one defines the build process for all of the code. **BUT WHATEVER YOU DO, DO NOT RUN `cmake` FROM THE TOP LEVEL!!!**

Typically, the above-mentioned `make` command will be able to pick up any changes that might get made to any `CMakeLists.txt` files. However, sometimes you might need (or want) to re-run the CMake process to regenerate the build files. Do that like so: `cd build && CMAKE_EXPORT_COMPILE_COMMANDS=1 cmake ..`


## Modules

This app (currently) has these components:
 - audio: Handles choosing, playing, and sequencing songs
 - collection: Acts as a searchable datastore for finding/retreiving songs
 - database: Thin layer around a MCOTP-compliant database
 - dbus: Handles communication with the rest of the system, in order to control/monitor this app from elsewhere (e.g. keyboard's "play" button)
 - ui: A 90s-style text GUI
 - utils: Handy functions/classes generally usable by any other module

## Running Components

Under normal conditions, there are three main components, each running their own "main loop" in their own thread.
 - AudioController: Handles playing and sequencing audio
 - UIController: UI control and display
 - IPC: Communication with the desktop (and other apps)

Each of these components uses its own framework, and each framework has its own way of doing things. So, each component tends to use slightly different techniques for communication, event processing, etc.

Because of thread boundaries, and differences in framework policies, we need to be really careful about data sharing
and communication across threads, so we don't run into any harmful race conditions.

There are three main types of communication:
  - One thread wants to request an action from another thread (e.g. "pause the audio")
  - One thread wants to read data owned by another (e.g. "is the audio currently paused?")
  - One thread wants to make an announcement to other threads (e.g. "The audio was just paused")

Each of these communication types uses its own strategy, described a bit farther below.

Generally, each thread will provide its own thread-safe API, and will also distribute "API objects" that implement that
API, for use by the other threads.

Additionally, each thread will define its own list of announcements, along with an "pure virtual" interface for
reacting to those announcements. Each interested thread will create an "announcement listener" by implementing this
interface. Each thread will of course provide a custom implementation that works with their particular framework.

Each API object will have methods to register/unregister listeners from other threads.



### Requests

Requests are generally handled via a shared thread-safe queue. The requesting thread will put a new request onto the queue from
its own thread. The target thread will sometimes be listening to this queue during its main loop, and so the
target thread will soon read the request, and act on it.

Lifecycle management of this queue is done by a shared pointer:
  - The queue is created when the target thread is created.
  - the target thread gets a shared pointer to the queue.
  - Any number of "api objects" can be created for other threads.
  - Each "api object" gets its own shared pointer to the queue.
  - The queue gets deleted whenever the LAST shared pointer disappears:
    - Maybe the last use is by the target thread, so we fulfill requests from dead threads just before closing.
    - Maybe not, so some requests made just before app closure might not get fulfilled.
    - Neither of these is a problem.

Requests are made of two parts: the "type" and the "payload". The type is just an integer ID (e.g. 1 for "Pause"). The
payload is arbitrary.


### Reads

Reads are handled by a mutex-protected data structure. Again, the data structure is accessed only through a shared
pointer. This ensures that the data is not destroyed until after the last thread exits.

This data is only modifyable by the owning thread. This thread will check out the mutex, then modify the data, then
release the mutex.

Any other thread that wants to read will do likewise: checkout the mutex, then read, then release the mutex.

The mutex used is a shared mutex, which enables multiple reader threads to access the data at the same time, so long
as no other thread is writing.

It's important that reader threads hold the mutex for as little time as possible, so that the writer thread is not
blocked.


### Announcements

Announcements are handled like this:
  - Each thread that can make announcements will define a pure virtual "listener" superclass
  - That listener class will have methods for each possible announcement type
  - Each announcer thread's public API will have methods by which other threads can register/unregister listeners.
  - The announcer thread will keep a list of currently-registered listeners.
  - Any listening thread will create its own custom implementation of the listener superclass.
  - Each implementation will differ, based on the needs of the particular listener thread.
  - An announcement simply involves looping over each registered listener, calling the appropriate method.
  - Listeners are always stored as shared pointers
  - Listener methods must always be safe to call (even if the listener thread is not running)


## Other Notes

### Text Strings

We want all of our strings to support Unicode. When strings enter/leave our code (to a library, to disk,
whatever), we want them stored as UTF8-encoded Unicode.

There are multiple effective ways of doing this, and two of our clients disagree on which is the right choice.
   - SQLite uses `unsigned char*` with UTF8 encoding
   - TurboVision uses `std::string` with UTF8 encoding
(note that std::string is a wrapped `char *`, not a wrapped `unsigned char*`, and in C++ those are different types)

One very very very common bug-producing mistake when dealing with text is confusing three different concepts, all of
which are sometimes called "characters":
  - The bytes used to represent the string (in memory, or on storage)
  - The Unicode codepoints that comprise the string
  - The visible glyphs that are used to display the string

We want to avoid such bugs so we use a custom `UnicodeString` class whose API is designed to force the programmer to
make a conscious choice about which of those three types of "character" is the correct one.

Generally speaking, we read from SQLite, and write to Turbovision. So the standard text lifecycle is:
  - Immediately after reading text from SQLite, we convert the `unsigned char*` to a `UnicodeString`.
  - Whenever our code interacts with the text, we always use the `UnicodeString`.
  - Just before writing to TurboVision, we convert the `UnicodeString` to a `std::string`.
