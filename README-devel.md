## Code Organization

Code is organized into several "modules". These are not C++ modules, just subdirectories that hold related code.

There is also a small bit of application code, which glues together functionality from the various modules. Most of the work is done inside the modules.

Each module is built into its own static library, and publishes an "api header" (which contains all the stuff that other modules might want to use).

### Adding a new module

- Create a new subdirectory to contain the new module's code
- Create an `api.h` file. This is the "export header" which is published for use by other modules.
- Create a `Makefile.portion` file, which should contain any special build rules for this particular module. See other modules for examples
- Add your new module name to the list in the top-level Makefile

## Build Process

The top-level Makefile handles building all of the modules and the app.

It uses the "include/remake" strategy whereby the Makefile generates a file that is included as part of itself.

The `genmodules.sh` script uses `modmake.template` to generate some Makefile content for each module (depending on that module's `Makefile.portion`). All of these bits of contents are concatenated into
`Makefile.modules`, which is included in the top-level `Makefile`. All of this should be completely transparent unless you need to change its behavior. If not, you just need to run `make` to build.

### Why use Makefiles?

Make is pretty awful. But, it's not quite as awful as all of the other options.

## Modules

This app (currently) has these components:
 - audio: Handles choosing, playing, and sequencing songs
 - collection: Acts as a searchable datastore for finding/retreiving songs
 - ipc: Handles communication with the rest of the system, in order to control/monitor this app from elsewhere (e.g. keyboard's "play" button)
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
  - One thread wants to make an announcement to other threads (e.g. "I just paused the audio")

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

In some cases, we will use a std::string or even a raw char*, but we only do this where this codebase is ONLY sending self-generated text to a library. (not passing text between libraries, or pulling text in from elsewhere).  This is mainly done for database queries.
