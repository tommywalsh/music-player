This directory contains a D-Bus server, which implements the APIs that are defined in the `common/dbus_shared` directory.

This server installs itself onto the desktop's session bus, and interacts with any other app that wants to talk to it.

This code's job is to connect together those other apps with our backend. 90+% of the work here is merely serializing/deserializing data to convert between this codebases's datatypes and the C-based D-Bus API.

# MPRIS

Although our code *implements* all methods/properties/signals that are required by the MPRIS spec, it doesn't actually *support* all of them.

For example, the MPRIS spec assumes that every multimedia player works off of a "playlist", but this codebase does not have the concept of a playlist at all. So, the playlist-related MPRIS methods are all no-ops.

Where MPRIS allows us to say "we don't support this", we do so. But, this is not always the case.
