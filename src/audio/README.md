# Audio

The audio module is what actually plays music.

## AudioController

The `AudioController` class is the interface to the rest of the app.

Apart from setup/teardown (which happens on the main thread), the controller must be run on its own thread, separate from the rest of the system

Communication with other modules/threads is handled like this:

  - Commands to the audio system are made through the `AudioController::API` interface. This interface may be safely used by any thread.
  - Requests for information are also made through the `AudioController::API`. Again, these may be safely used by any thread.
  - Annoucements about changes are made through the `AudioListener` interface, which is an abstract class that is specialized by each other module that wants information. Methods are called exclusively from the audio thread.
  - Listeners must be registered with the audio system in order to work.

The audio thread will exit in response to a call to the API's `end_main_loop` method.

## AudioPlayer

The `AudioPlayer` class is internal to this module. It uses "GStreamer" to actually play audio files.

This code is in charge of starting/stopping playback, loading new songs into GStreamer, etc.

GStreamer, in fact, runs on its own thread, and so does most `AudioPlayer` code. However, do not confuse this with the "audio thread", which is where our
`AudioController` runs. The rest of the app does not know or need to know about the fact that there is a separate
GStreamer thread.


## SongProvider

The `SongProvider` class is also internal to this module. It is in charge of sequencing songs.

This code is in charge of selecting which songs to play, in what order, and retreiving them from the collection.


## Messages from other threads

The `AudioController` runs an "infinite" loop on its own thread.

This loop watches a shared cross-thread work queue, spending 99+% of its time just waiting for a new message to appear.

When a message does appear, the thread wakes up and processes the message, then goes back to waiting for another message.

These messages are generated from other threads via the `AudioController::API` methods. Those methods are run on other threads, and their sole job is to create a new message and put it onto the work queue.

The actual work of processing the message will involve coordinating with the `AudioPlayer` and/or `SongProvider`.
