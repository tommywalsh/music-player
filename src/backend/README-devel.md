This directory provides an abstract interface `Backend`, plus (as of this writing) two specific implementations.

The `active` implementation involves three components:
  - A gstreamer-based audio player
  - An SQLite database
  - A `collection` component which translates data between database format and the format the rest of this codebase uses.


The `dbus_client` implementation does not play audio on its own. Instead, it uses D-Bus to control an already-running music server.
