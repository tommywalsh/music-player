# Database

The "database" module is a thin layer over the SQLite3 database we're using to access music data.

This layer provides a decent C++ API for the music-related queries we're doing, so that the rest of the code does not
need to worry about the details of the generic SQLite3 C API.

Most of the rest of the codebase will not deal with this layer directly, instead using the "collection" module as an
intermediary.

## Types

This module provides data structures that mirror almost exactly the database schema. Column datatypes in the database
are (at least for now) exclusively integers or text.

So, for example, there is a `DBBand` structure that represents one row from the `Band` table in the database.

See the "collections" module for an API that adapts these types to something more friendly to the rest of the
codebase.


## Music Database

All external access is via the MusicDatabase class, which provides C++ methods that run individual pre-selected
database queries.

Note that the SQLite3 database is opened in read-only mode. We never modify the database.
