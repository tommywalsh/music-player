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


## Data storage

Here is the expected database schema (as of version 0.4.0):
```
CREATE TABLE Band (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, sortName VARCHAR(255) NOT NULL);

CREATE TABLE sqlite_sequence(name,seq);

CREATE TABLE Album (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, year VARCHAR(255), yearOrdinal INTEGER, bandId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id));

CREATE TABLE Song (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL, year TEXT, yearOrdinal INTEGER, bandId INTEGER NOT NULL, albumId INTEGER, trackIndex INTEGER, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(albumId) REFERENCES Album(id));

CREATE TABLE Location (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, parentId INTEGER, FOREIGN KEY(parentId) REFERENCES Location(id));

CREATE TABLE BandLocation (bandId INTEGER NOT NULL, locationId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(locationId) REFERENCES Location(id), unique(bandId, locationId));

CREATE TABLE Warning (path VARCHAR(255) NOT NULL, warning VARCHAR(255) NOT NULL);

CREATE TABLE Version(_internal_id INTEGER PRIMARY KEY CHECK (_internal_id = 666), major INTEGER NOT NULL, minor INTEGER NOT NULL, patch INTEGER NOT NULL);
```
