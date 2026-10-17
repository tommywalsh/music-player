This app (currently) has three main components:

 - AudioController: Handles playing and sequencing audio
 - UIController: UI control and display
 - IPC: Communication with the desktop (and other apps)

Each of these components runs on its own thread, and using its own framework. In general, each of these threads will 
always be in a single long-running loop, waiting to be given something to do. Each framework does this differently.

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



## Requests

Requests are handled via a shared thread-safe queue. The requesting thread will put a new request onto the queue from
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


## Reads

Reads are handled by a mutex-protected data structure. Again, the data structure is accessed only through a shared
pointer. This ensures that the data is not destroyed until after the last thread exits.

This data is only modifyable by the owning thread. This thread will check out the mutex, then modify the data, then
release the mutex.

Any other thread that wants to read will to likewise: checkout the mutex, then read, then release the mutex.

The mutex used is a shared mutex, which enables multiple reader threads to access the data at the same time, so long
as no other thread is writing.

It's important that reader threads hold the mutex for as little time as possible, so that the writer thread is not
blocked.

(Note: as of this writing, we use a simple atomic object instead of the mutex. That will change in future)


## Announcements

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


# Other Notes

## Text Strings

We want all of our strings to support Unicode. When Unicode strings enter/leave our code (to a library, to disk,
whatever), we want them stored as UTF8-encoded Unicode.

There are multiple effective ways of doing this. This app kinda doesn't care about the details, but two of our
libraries do: SQLite and TurboVision.

Sadly, these two libraries disagree on how to do this:
 - SQLite gives us text as `unsigned char*`
 - TurboVision expects text as `std::string`, which is a wrapped `char*`.

Either works, but they are not the same thing.  That's because C++ specifies that `char`, `signed char` and
`unsigned char` are three different types. It's implementation-defined whether `char` will be signed or not.

So, we are going to have to convert between the two schemes somewhere in between the SQLite boundary and the
TurboVision boundary.

SQLite has probably made the better choice here. However, TurboVision text is used/accessed/modified quite often,
whereas we only pull in text from the database occasionally. Therefore, this app uses the TurboVision scheme
(a `std::string`) everywhere. When we pull in SQLite-style text data from the database, we immediately convert it to
TurboVision-style text.
