This directory provides an abstract interface `Backend`, plus (as of this writing) one specific implementation.

The `active` implementation involves three components:
  - A gstreamer-based audio player
  - An SQLite database
  - A `collection` component which translates data between database format and the format the rest of this codebase uses.
