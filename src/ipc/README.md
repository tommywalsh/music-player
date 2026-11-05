# IPC

The "IPC" module is used to handle communications with other apps running on the same computer.

This is handled by talking to the "D-Bus", which is a standard way for desktop apps to communicate with one another.
Specifically, it partially implements the MPRIS interface, which allows other multimedia-aware apps to interact with
us in a standardized way.

We're using a GLib-based interface to D-Bus. G-Lib is a C-based library intended to be a full framework for building
all sorts of apps (sorta similar to Qt or Windows MFC).

Honestly, the main use case for this whole module right now is just so that multimedia keyboard buttons work. So, it's
is probably a bit of overkill to have a whole separate module with its own thread using a whole framework library 
just for that. However, in future, it's likely (or at least POSSIBLE) that we'd want to more fully participate in 
MPRIS (e.g. to have a desktop widget, or a status bar display, etc.). And I anyhow, I REALLY wanted the keyboard 
buttons to work!


## IPC Controller

The `IPCController` runs on its own thread, and presents a very simple interface to the rest of the app.

The IPC thread handles communications similarly to the audio thread, using the same shared queue scheme for sending 
messages to the IPC thread from elsewhere. However, a big difference here is that the audio thread blocks while
waiting for new messages, whereas the IPC thread only checks for new messages when G-Lib has idle time. 

Basically, we provide an audio listener (for reacting to changes in song playback). The only other "functionality"
right now is that there is a way to kill the IPC thread.
