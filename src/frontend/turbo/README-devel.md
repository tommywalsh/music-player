This directory contains a Turbo Vision UI.

Turbo Vision is a text-based GUI system from the 90s that runs inside of a terminal window.

# Components

The app behaves as its own desktop, which currently has two main windows.  

There is a controls window that is always open. This shows information about which song is playing. It allows full control over playback (pause/next/etc.), and gives some limited controls on song selection (e.g. "keep playing this same band")

There is also an "explorer" window which can be opened/closed. This allows the user to browse the entire music collection, and select specific things to listen to.


# Colors

Turbo Vision has a really fiddly palette system for deciding which color scheme(s) should be used on which parts of the screen.

Unfortunately, there are a lot of built-in assumptions about which kinds of widgets will be placed inside of which types of groupings/windows. If you decide to use a widget type in a way not envisioned by Borland in 1994, then it will look terrible.

Therefore, we bypass this palette system entirely. See details in `Basics.h` and `Basics.cpp`.
