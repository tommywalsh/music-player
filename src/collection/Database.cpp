#include "collection.h"
#include "MusicDatabase.h"
#include "sqlite3.h"
#include "Scanner.h"

#include <vector>
#include <string>
#include <optional>
#include <cassert>

/*
 * Use "semantic" versioning when changing DB format.  mcotp-x.y.z.sqlite:
 *   - Change Z when making backwards-compatible behavior changes
 *       (e.g. adding an index to speed up certain queries)
 *   - Change Y when making backwards-compatible API changes
 *       (e.g. adding a new field to a table)
 *   - Change X when making incompatible changes
 *       (e.g. changing the name of an existing table)
 */
const char* DB_FILENAME="mcotp-0.2.0.sqlite";

const std::string BASE_BAND_SELECT = "SELECT id, name, path FROM Band ";
const std::string BASE_ALBUM_SELECT = "SELECT id, name, path, bandId, year FROM Album ";
const std::string BASE_SONG_SELECT = "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song ";


std::optional<UnicodeString> get_optional_column_ustring(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_TEXT) {
        return UnicodeString::from_uchar(sqlite3_column_text(stmt, col));
    } else {
        return std::optional<UnicodeString>();
    }
}

std::optional<int> get_optional_column_int(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_INTEGER) {
        return sqlite3_column_int(stmt, col);
    } else {
        return std::optional<int>();
    }
}

UnicodeString get_column_ustring(sqlite3_stmt* stmt, int col) {
    return UnicodeString::from_uchar(sqlite3_column_text(stmt, col));
}

DBBand extract_band(sqlite3_stmt* stmt) {
    return DBBand(
        sqlite3_column_int(stmt, 0),
        get_column_ustring(stmt, 1),
        get_column_ustring(stmt, 2));
}

DBAlbum extract_album(sqlite3_stmt* stmt) {
    DBAlbum albumData;
    albumData.id = sqlite3_column_int(stmt, 0);
    albumData.name = get_column_ustring(stmt, 1);
    albumData.path = get_column_ustring(stmt, 2);
    albumData.bandId = sqlite3_column_int(stmt, 3);
    albumData.year = get_optional_column_ustring(stmt, 4);
    return albumData;
}

DBSong extract_song(sqlite3_stmt* stmt) {
    DBSong songData;
    songData.id = sqlite3_column_int(stmt, 0);
    songData.name = get_column_ustring(stmt, 1);
    songData.path = get_column_ustring(stmt, 2);
    songData.bandId = sqlite3_column_int(stmt, 3);
    songData.albumId = get_optional_column_int(stmt, 4);
    songData.trackIndex = get_optional_column_int(stmt, 5);
    songData.year = get_optional_column_ustring(stmt, 6);
    return songData;
}


void SelectQuery::prepare(sqlite3* cx) {
    assert(stmt == nullptr);
    std::string queryText = get_query_text();
    auto result = sqlite3_prepare_v2(cx, queryText.c_str(), -1, &stmt, nullptr);
    //assert(result == SQLITE_OK);
}

void SelectQuery::run(sqlite3* cx) {
    sqlite3_reset(stmt);
    sqlite3_clear_bindings(stmt);
    rebind_query_params(stmt);
    bool keepGoing = false;
    do {
        auto result = sqlite3_step(stmt);
        if (result != SQLITE_ROW) break;
        keepGoing = process_row(stmt);
    } while(keepGoing);
}

void SelectQuery::dispose() {
    if (stmt) {
        sqlite3_finalize(stmt);
    }
}

bool SingleBandQuery::process_row(sqlite3_stmt *stmt) {
    band = extract_band(stmt);
    return false;
}

std::string BandQuery::get_query_text() {
    return BASE_BAND_SELECT + "where id = ?";
}

void BandQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, bandId);
}

std::string RandomBandQuery::get_query_text() {
    return BASE_BAND_SELECT + "ORDER BY random()";
}


bool SingleAlbumQuery::process_row(sqlite3_stmt *stmt) {
    album = extract_album(stmt);
    return false;
}

std::string AlbumQuery::get_query_text() {
    return BASE_ALBUM_SELECT + "where id = ?";
}

void AlbumQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, albumId);
}

std::string RandomAlbumQuery::get_query_text() {
    return BASE_BAND_SELECT + "ORDER BY random()";
}

bool SingleSongQuery::process_row(sqlite3_stmt *stmt) {
     song = extract_song(stmt);
     return false; // Always ask for only one song
}

std::string RandomSongQuery::get_query_text() {
    return BASE_SONG_SELECT + "ORDER BY random()";
}

std::string RandomSongForBandQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE bandId = ? ORDER BY random()";
}

void RandomSongForBandQuery::rebind_query_params(sqlite3_stmt *stmt) {
    sqlite3_bind_int(stmt, 1, band);
};

std::string RandomSongForAlbumQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE albumId = ? ORDER BY random()";
}

void RandomSongForAlbumQuery::rebind_query_params(sqlite3_stmt *stmt) {
    sqlite3_bind_int(stmt, 1, album);
};

std::string RandomSongForYearQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE year = ? ORDER BY random()";
}

void RandomSongForYearQuery::rebind_query_params(sqlite3_stmt *stmt) {
    auto yearStr = std::to_string(year);
    sqlite3_bind_text(stmt, 1, yearStr.c_str(), -1, nullptr);
};

std::string OrderedSongsForAlbumQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE albumId = ? ORDER BY trackIndex";
}

void OrderedSongsForAlbumQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, album);
}

bool OrderedSongsForAlbumQuery::process_row(sqlite3_stmt* stmt) {
    songs.push_back(extract_song(stmt));
    return true; // Always ask for additional songs (if available)
}

std::string OrderedSongsForBandQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE bandId = ? ORDER BY year, trackIndex";
}

void OrderedSongsForBandQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, band);
}

bool OrderedSongsForBandQuery::process_row(sqlite3_stmt* stmt) {
    songs.push_back(extract_song(stmt));
    return true; // Always ask for additional songs (if available)
}


bool LocationQuery::process_row(sqlite3_stmt* stmt) {
    locationId = sqlite3_column_int(stmt, 0);
    return false;
}

std::string RootLocationQuery::get_query_text() {
    return "SELECT id FROM Location WHERE name = ? and parentId IS NULL";
}

void RootLocationQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, nullptr);
    locationId = std::optional<int>();
}

std::string ChildLocationQuery::get_query_text() {
    return "SELECT id FROM Location WHERE name = ? AND parentId = ?";
}

void ChildLocationQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, nullptr);
    sqlite3_bind_int(stmt, 2, parentId);
    locationId = std::optional<int>();
}

Database::Database(const std::string& file, bool allowWriting) {
    int flags = allowWriting ? (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE) : SQLITE_OPEN_READONLY;
    auto result = sqlite3_open_v2(file.c_str(), &cx, flags, nullptr);
    opened = (result == SQLITE_OK);
}

Database::~Database() {
    sqlite3_close(cx);
}

bool Database::is_connected() {
    return opened;
}

MusicDatabase::MusicDatabase(bool allowWriting): Database(DB_FILENAME, allowWriting) {
}

MusicDatabase::MusicDatabase() : Database(DB_FILENAME, false) {
}

MusicDatabase::~MusicDatabase() {
    for (auto q: allQueries) {
        q->dispose();
    }
}

void MusicDatabase::initialize_statements() {
    allQueries.push_back(&bandQuery);
    allQueries.push_back(&randomBandQuery);
    allQueries.push_back(&albumQuery);
    allQueries.push_back(&randomAlbumQuery);
    allQueries.push_back(&randomSongQuery);
    allQueries.push_back(&randomSongForBandQuery);
    allQueries.push_back(&randomSongForAlbumQuery);
    allQueries.push_back(&randomSongForYearQuery);
    allQueries.push_back(&orderedSongsForAlbumQuery);
    allQueries.push_back(&orderedSongsForBandQuery);
    allQueries.push_back(&rootLocationQuery);
    allQueries.push_back(&childLocationQuery);
    for (auto q: allQueries) {
        q->prepare(cx);
    }
}

DBBand MusicDatabase::get_band(int bandId) {
    bandQuery.set_band(bandId);
    bandQuery.run(cx);
    return bandQuery.get_band();
}

DBAlbum MusicDatabase::get_album(int albumId) {
    albumQuery.set_album(albumId);
    albumQuery.run(cx);
    return albumQuery.get_album();
}

DBAlbum MusicDatabase::get_random_album() {
    randomAlbumQuery.run(cx);
    return randomAlbumQuery.get_album();
}

DBBand MusicDatabase::get_random_band() {
    randomBandQuery.run(cx);
    return randomBandQuery.get_band();
}

DBSong MusicDatabase::get_random_song_from_entire_database() {
    randomSongQuery.run(cx);
    return randomSongQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_band(int bandId) {
    randomSongForBandQuery.set_band(bandId);
    randomSongForBandQuery.run(cx);
    return randomSongForBandQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_album(int albumId) {
    randomSongForAlbumQuery.set_album(albumId);
    randomSongForAlbumQuery.run(cx);
    return randomSongForAlbumQuery.get_song();
}

DBSong MusicDatabase::get_random_song_for_year(int year) {
    randomSongForYearQuery.set_year(year);
    randomSongForYearQuery.run(cx);
    return randomSongForYearQuery.get_song();
}

std::vector<DBSong> MusicDatabase::get_ordered_songs_for_album(int albumId) {
    orderedSongsForAlbumQuery.set_album(albumId);
    orderedSongsForAlbumQuery.run(cx);
    return orderedSongsForAlbumQuery.get_songs();
}

std::vector<DBSong> MusicDatabase::get_ordered_songs_for_band(int bandId) {
    orderedSongsForBandQuery.set_band(bandId);
    orderedSongsForBandQuery.run(cx);
    return orderedSongsForBandQuery.get_songs();
}

std::optional<int> MusicDatabase::get_root_location_id(std::string name) {
    rootLocationQuery.set_name(name);
    rootLocationQuery.run(cx);
    return rootLocationQuery.get_id();
}

std::optional<int> MusicDatabase::get_child_location_id(std::string name, int parentId) {
    childLocationQuery.set_params(name, parentId);
    childLocationQuery.run(cx);
    return childLocationQuery.get_id();
}

std::optional<int> MusicDatabase::get_location_id(std::string name, std::optional<int> parentId) {
    if (parentId) {
        return get_child_location_id(name, *parentId);
    } else {
        return get_root_location_id(name);
    }
}

ReadOnlyMusicDatabase::ReadOnlyMusicDatabase(): MusicDatabase(false) {
    initialize_statements();
};

WritableMusicDatabase::WritableMusicDatabase() : MusicDatabase(true) {
    initialize();
}

WritableMusicDatabase::~WritableMusicDatabase() {
    sqlite3_finalize(createBandStmt);
    sqlite3_finalize(createAlbumStmt);
    sqlite3_finalize(createSongStmt);
}

int WritableMusicDatabase::add_album(const std::string &path, const std::string &name, int bandId, std::optional<std::string> year) {
    sqlite3_bind_text(createAlbumStmt, 1, name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(createAlbumStmt, 2, path.c_str(), -1, SQLITE_STATIC);
    if (year) {
        sqlite3_bind_text(createAlbumStmt, 3, year->c_str(), -1, SQLITE_STATIC);
    } else {
        sqlite3_bind_null(createAlbumStmt, 3);
    }
    sqlite3_bind_int(createAlbumStmt, 4, bandId);
    sqlite3_step(createAlbumStmt);
    sqlite3_reset(createAlbumStmt);
    return sqlite3_last_insert_rowid(cx);
}

int WritableMusicDatabase::add_band(const std::string& path, const std::string& name, const std::string& sortName) {
    sqlite3_bind_text(createBandStmt, 1, name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(createBandStmt, 2, sortName.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(createBandStmt, 3, path.c_str(), -1, SQLITE_STATIC);
    sqlite3_step(createBandStmt);
    sqlite3_reset(createBandStmt);
    return sqlite3_last_insert_rowid(cx);
}

int WritableMusicDatabase::add_song(const std::string& path, const std::string& name, int bandId, std::optional<int> albumId, std::optional<int> trackIndex, std::optional<std::string> year) {
    sqlite3_bind_text(createSongStmt, 1, name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(createSongStmt, 2, path.c_str(), -1, SQLITE_STATIC);
    if (year) {
        sqlite3_bind_text(createSongStmt, 3, year->c_str(), -1, SQLITE_STATIC);
    } else {
        sqlite3_bind_null(createSongStmt, 3);
    }
    sqlite3_bind_int(createSongStmt, 4, bandId);
    if (albumId) {
        sqlite3_bind_int(createSongStmt, 5, *albumId);
    } else {
        sqlite3_bind_null(createSongStmt, 5);
    }
    if (trackIndex) {
        sqlite3_bind_int(createSongStmt, 6, *trackIndex);
    } else {
        sqlite3_bind_null(createSongStmt, 6);
    }
    sqlite3_step(createSongStmt);
    sqlite3_reset(createSongStmt);
    return sqlite3_last_insert_rowid(cx);
}

void WritableMusicDatabase::add_warning(const std::string& path, const std::string& warning) {
    sqlite3_bind_text(createWarningStmt, 1, path.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(createWarningStmt, 2, warning.c_str(), -1, SQLITE_STATIC);
    sqlite3_step(createWarningStmt);
    sqlite3_reset(createWarningStmt);
}

int WritableMusicDatabase::add_location(const std::string& name, std::optional<int> parentLocation) {
    sqlite3_reset(createLocationStmt);
    sqlite3_clear_bindings(createLocationStmt);

    sqlite3_bind_text(createLocationStmt, 1, name.c_str(), -1, SQLITE_STATIC);
    if (parentLocation) {
        sqlite3_bind_int(createLocationStmt, 2, *parentLocation);
    }

    sqlite3_step(createLocationStmt);
    return sqlite3_last_insert_rowid(cx);
}

void WritableMusicDatabase::add_band_location(int bandId, int locationId) {
    sqlite3_reset(createBandLocationStmt);
    sqlite3_clear_bindings(createBandLocationStmt);
    sqlite3_bind_int(createBandLocationStmt, 1, bandId);
    sqlite3_bind_int(createBandLocationStmt, 2, locationId);
    sqlite3_step(createBandLocationStmt);
}

void WritableMusicDatabase::initialize() {
    // TODO: Add a database version?
    const std::vector<std::string> commands {
        "CREATE TABLE Band (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, sortName VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL)",
        "CREATE TABLE Album (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL, year VARCHAR(255), bandId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id))",
        "CREATE TABLE Song (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL, year TEXT, bandId INTEGER NOT NULL, albumId INTEGER, trackIndex INTEGER, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(albumId) REFERENCES Album(id));",
        "CREATE TABLE Warning (path VARCHAR(255) NOT NULL, warning VARCHAR(255) NOT NULL);",
        "CREATE TABLE Location (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, parentId INTEGER, FOREIGN KEY(parentId) REFERENCES Location(id))",
        "CREATE TABLE BandLocation (bandId INTEGER NOT NULL, locationId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(locationId) REFERENCES Location(id))"
    };

    for (auto command: commands) {
        sqlite3_exec(cx, command.c_str(), nullptr, nullptr, nullptr);
    }

    MusicDatabase::initialize_statements();

    sqlite3_prepare_v2(cx, "INSERT INTO Band VALUES (NULL, ?, ?, ?)", -1, &createBandStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO Album VALUES (NULL, ?, ?, ?, ?)", -1, &createAlbumStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO Song VALUES (NULL, ?, ?, ?, ?, ?, ?)", -1, &createSongStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO Warning VALUES (?, ?)", -1, &createWarningStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO Location VALUES (NULL, ?, ?)", -1, &createLocationStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO BandLocation VALUES (?, ?)", -1, &createBandLocationStmt, nullptr);
}
