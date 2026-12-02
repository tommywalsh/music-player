-- Core music data
CREATE TABLE Band (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name TEXT NOT NULL, sortName TEXT NOT NULL);
CREATE TABLE Album (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name TEXT NOT NULL, year INTEGER, yearOrdinal INTEGER, bandId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id), CHECK(year IS NULL OR (year < 10000 AND year > 999)));
CREATE TABLE Song (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name TEXT NOT NULL, path TEXT NOT NULL, year INTEGER, yearOrdinal INTEGER, bandId INTEGER NOT NULL, albumId INTEGER, trackIndex INTEGER, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(albumId) REFERENCES Album(id), CHECK(year IS NULL OR (year < 10000 AND year > 999)));

-- Optional location data for bands
CREATE TABLE Location (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name TEXT NOT NULL, parentId INTEGER, FOREIGN KEY(parentId) REFERENCES Location(id));
CREATE TABLE BandLocation (bandId INTEGER NOT NULL, locationId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(locationId) REFERENCES Location(id), unique(bandId, locationId));

-- Optional free-form warnings for use by scanner
CREATE TABLE Warning (path TEXT NOT NULL, warning TEXT NOT NULL);

-- Database versioning
CREATE TABLE Version(_internal_id INTEGER PRIMARY KEY CHECK (_internal_id = 666), major INTEGER NOT NULL, minor INTEGER NOT NULL, patch INTEGER NOT NULL);
INSERT INTO Version(major, minor, patch, _internal_id) VALUES (1, 0, 0, 666);
