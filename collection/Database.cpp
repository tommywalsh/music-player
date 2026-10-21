#include "collection.h"
#include "MusicDatabase.h"
#include "sqlite3.h"
#include "Scanner.h"

#include <vector>
#include <string>
#include <optional>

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

/*
 * Use "semantic" versioning when changing DB format.  mcotp-x.y.z.sqlite:
 *   - Change Z when making backwards-compatible behavior changes
 *       (e.g. adding an index to speed up certain queries)
 *   - Change Y when making backwards-compatible API changes
 *       (e.g. adding a new field to a table)
 *   - Change X when making incompatible changes
 *       (e.g. changing the name of an existing table)
 */
const char* DB_FILENAME="mcotp-0.0.1.sqlite";


void MusicDatabase::initialize_statements() {
    sqlite3_prepare_v2(cx, "SELECT id, name, path FROM Band WHERE id = ?", -1, &getBandStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path FROM Band ORDER BY random()", -1, &getRandomBandStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, year FROM Album WHERE id = ?", -1, &getAlbumStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, year FROM Album ORDER BY random()", -1, &getRandomAlbumStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song ORDER BY random()", -1, &getRandomSongStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song WHERE bandId = ? ORDER BY random()", -1, &getRandomSongForBandStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song WHERE albumId = ? ORDER BY random()", -1, &getRandomSongForAlbumStmt, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song WHERE year = ? ORDER BY random()", -1, &getRandomSongForYear, nullptr);
    sqlite3_prepare_v2(cx, "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song WHERE albumId = ? ORDER BY trackIndex", -1, &getOrderedSongsForAlbumStmt, nullptr);
}

MusicDatabase::MusicDatabase(bool allowWriting): Database(DB_FILENAME, allowWriting) {
    initialize_statements();
}

MusicDatabase::MusicDatabase() : Database(DB_FILENAME, false) {
    initialize_statements();
}

MusicDatabase::~MusicDatabase() {
    sqlite3_finalize(getBandStmt);
    sqlite3_finalize(getRandomBandStmt);
    sqlite3_finalize(getAlbumStmt);
    sqlite3_finalize(getRandomAlbumStmt);
    sqlite3_finalize(getRandomSongStmt);
    sqlite3_finalize(getRandomSongForBandStmt);
    sqlite3_finalize(getRandomSongForAlbumStmt);
    sqlite3_finalize(getRandomSongForYear);
    sqlite3_finalize(getOrderedSongsForAlbumStmt);
}

std::optional<std::string> get_optional_column_string(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_TEXT) {
        std::string value = reinterpret_cast<const char*>(sqlite3_column_text(stmt, col));
        return value;
    } else {
        return std::optional<std::string>();
    }
}

std::optional<int> get_optional_column_int(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_INTEGER) {
        return sqlite3_column_int(stmt, col);
    } else {
        return std::optional<int>();
    }
}

std::string get_column_string(sqlite3_stmt* stmt, int col) {
    const unsigned char* unsigned_chars = sqlite3_column_text(stmt, col);
    /*
     * This app stores text as UTF8-encoded `std::string` objects (that is, a wrapped `char*`) because that's what
     * TurboVision expects. However, SQLite supplies text as a UTF8-encoded `unsigned char*`. In C++ `char` might
     * be the same as `unsigned char`, or it might not be. So, we have to convert the text here.
     *
     * While SQLite and TurboVision disagree on the C++ type, they both use UTF8. Therefore, they actually agree on
     * the underlying bit pattern of the data. And, this app doesn't care one way or the other because we never
     * INTERPRET the text data. We just store it for a little while, then pass it to TurboVision.
     *
     * Therefore, a reinterpret_cast is fine here. We keep the same underlying bit pattern, and change the C++ type.
     */
    const char* bare_chars = reinterpret_cast<const char*>(unsigned_chars);
    return std::string(bare_chars);
}


DBBand MusicDatabase::get_band(int bandId) {
    sqlite3_reset(getBandStmt);
    sqlite3_clear_bindings(getBandStmt);
    sqlite3_bind_int(getBandStmt, 1, bandId);

    auto result = sqlite3_step(getBandStmt);

    DBBand bandData;
    if (result == SQLITE_ROW) {
        bandData.id = sqlite3_column_int(getBandStmt, 0);
        bandData.name = get_column_string(getBandStmt, 1);
        bandData.path = get_column_string(getBandStmt, 2);
    }
    return bandData;
}

DBBand MusicDatabase::get_random_band() {
    sqlite3_reset(getRandomBandStmt);
    auto result = sqlite3_step(getRandomBandStmt);
    DBBand bandData;
    if (result == SQLITE_ROW) {
        bandData.id = sqlite3_column_int(getRandomBandStmt, 0);
        bandData.name = get_column_string(getRandomBandStmt, 1);
        bandData.path = get_column_string(getRandomBandStmt, 2);
    }
    return bandData;
}

DBAlbum MusicDatabase::get_album(int albumId) {
    sqlite3_reset(getAlbumStmt);
    sqlite3_clear_bindings(getAlbumStmt);
    sqlite3_bind_int(getAlbumStmt, 1, albumId);

    auto result = sqlite3_step(getAlbumStmt);

    DBAlbum albumData;
    if (result == SQLITE_ROW) {
        albumData.id = sqlite3_column_int(getAlbumStmt, 0);
        albumData.name = get_column_string(getAlbumStmt, 1);
        albumData.path = get_column_string(getAlbumStmt, 2);
        albumData.bandId = sqlite3_column_int(getAlbumStmt, 3);
        albumData.year = get_optional_column_string(getAlbumStmt, 4);
    }
    return albumData;
}

DBAlbum MusicDatabase::get_random_album() {
    sqlite3_reset(getRandomAlbumStmt);

    auto result = sqlite3_step(getRandomAlbumStmt);
    DBAlbum albumData;
    if (result == SQLITE_ROW) {
        albumData.id = sqlite3_column_int(getAlbumStmt, 0);
        albumData.name = get_column_string(getAlbumStmt, 1);
        albumData.path = get_column_string(getAlbumStmt, 2);
        albumData.bandId = sqlite3_column_int(getAlbumStmt, 3);
        albumData.year = get_optional_column_string(getAlbumStmt, 4);
    }
    return albumData;
}

DBSong MusicDatabase::get_random_song_from_entire_database() {
    sqlite3_reset(getRandomSongStmt);
    auto result = sqlite3_step(getRandomSongStmt);

    DBSong songData;
    if (result == SQLITE_ROW) {
        songData.id = sqlite3_column_int(getRandomSongStmt, 0);
        songData.name = get_column_string(getRandomSongStmt, 1);
        songData.path = get_column_string(getRandomSongStmt, 2);
        songData.bandId = sqlite3_column_int(getRandomSongStmt, 3);
        songData.albumId = get_optional_column_int(getRandomSongStmt, 4);
        songData.trackIndex = get_optional_column_int(getRandomSongStmt, 5);
        songData.year = get_optional_column_string(getRandomSongStmt, 6);
    }
    return songData;
}

DBSong MusicDatabase::get_random_song_for_band(int bandId) {
    sqlite3_reset(getRandomSongForBandStmt);
    sqlite3_clear_bindings(getRandomSongForBandStmt);
    sqlite3_bind_int(getRandomSongForBandStmt, 1, bandId);

    auto result = sqlite3_step(getRandomSongForBandStmt);

    DBSong songData;
    if (result == SQLITE_ROW) {
        songData.id = sqlite3_column_int(getRandomSongForBandStmt, 0);
        songData.name = get_column_string(getRandomSongForBandStmt, 1);
        songData.path = get_column_string(getRandomSongForBandStmt, 1);
        songData.bandId = sqlite3_column_int(getRandomSongForBandStmt, 3);
        songData.albumId = get_optional_column_int(getRandomSongForBandStmt, 4);
        songData.trackIndex = get_optional_column_int(getRandomSongForBandStmt, 5);
        songData.year = get_optional_column_string(getRandomSongForBandStmt, 6);
    }
    return songData;
}

DBSong MusicDatabase::get_random_song_for_album(int albumId) {
    sqlite3_reset(getRandomSongForAlbumStmt);
    sqlite3_clear_bindings(getRandomSongForAlbumStmt);
    sqlite3_bind_int(getRandomSongForAlbumStmt, 1, albumId);

    auto result = sqlite3_step(getRandomSongForAlbumStmt);

    DBSong songData;
    if (result == SQLITE_ROW) {
        songData.id = sqlite3_column_int(getRandomSongForAlbumStmt, 0);
        songData.name = get_column_string(getRandomSongForAlbumStmt, 1);
        songData.path = get_column_string(getRandomSongForAlbumStmt, 2);
        songData.bandId = sqlite3_column_int(getRandomSongForAlbumStmt, 3);
        songData.albumId = get_optional_column_int(getRandomSongForAlbumStmt, 4);
        songData.trackIndex = get_optional_column_int(getRandomSongForAlbumStmt, 5);
        songData.year = get_optional_column_string(getRandomSongForAlbumStmt, 6);
    }
    return songData;
}

DBSong MusicDatabase::get_random_song_for_year(int year) {
    sqlite3_reset(getRandomSongForYear);
    sqlite3_clear_bindings(getRandomSongForYear);

    // TODO: Make years into ints or dates?
    auto yearStr = std::to_string(year);
    sqlite3_bind_text(getRandomSongForYear, 1, yearStr.c_str(), -1, nullptr);

    auto result = sqlite3_step(getRandomSongForYear);

    DBSong songData;
    if (result == SQLITE_ROW) {
        songData.id = sqlite3_column_int(getRandomSongForYear, 0);
        songData.name = get_column_string(getRandomSongForYear, 1);
        songData.path = get_column_string(getRandomSongForYear, 2);
        songData.bandId = sqlite3_column_int(getRandomSongForYear, 3);
        songData.albumId = get_optional_column_int(getRandomSongForYear, 4);
        songData.trackIndex = get_optional_column_int(getRandomSongForYear, 5);
        songData.year = get_optional_column_string(getRandomSongForYear, 6);
    }
    return songData;
}


std::vector<DBSong> MusicDatabase::get_ordered_songs_for_album(int albumId) {
    sqlite3_reset(getOrderedSongsForAlbumStmt);
    sqlite3_clear_bindings(getOrderedSongsForAlbumStmt);
    sqlite3_bind_int(getOrderedSongsForAlbumStmt, 1, albumId);

    auto result = sqlite3_step(getOrderedSongsForAlbumStmt);

    std::vector<DBSong> songs;
    DBSong songData;
    while (result == SQLITE_ROW) {
        songData.id = sqlite3_column_int(getOrderedSongsForAlbumStmt, 0);
        songData.name = get_column_string(getOrderedSongsForAlbumStmt, 1);
        songData.path = get_column_string(getOrderedSongsForAlbumStmt, 2);
        songData.bandId = sqlite3_column_int(getOrderedSongsForAlbumStmt, 3);
        songData.albumId = get_optional_column_int(getOrderedSongsForAlbumStmt, 4);
        songData.trackIndex = get_optional_column_int(getOrderedSongsForAlbumStmt, 5);
        songData.year = get_optional_column_string(getOrderedSongsForAlbumStmt, 6);
        result = sqlite3_step(getOrderedSongsForAlbumStmt);
        songs.push_back(songData);
    }
    return songs;
}

WritableMusicDatabase::WritableMusicDatabase() : MusicDatabase(true) {}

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

int WritableMusicDatabase::add_band(const std::string &path, const std::string &name) {
    sqlite3_bind_text(createBandStmt, 1, name.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(createBandStmt, 2, path.c_str(), -1, SQLITE_STATIC);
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


void WritableMusicDatabase::initialize() {
    // TODO: Add a database version?
    const std::vector<std::string> commands {
        "CREATE TABLE Band (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL)",
        "CREATE TABLE Album (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL, year VARCHAR(255), bandId INTEGER NOT NULL, FOREIGN KEY(bandId) REFERENCES Band(id))",
        "CREATE TABLE Song (id INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, name VARCHAR(255) NOT NULL, path VARCHAR(255) NOT NULL, year TEXT, bandId INTEGER NOT NULL, albumId INTEGER, trackIndex INTEGER, FOREIGN KEY(bandId) REFERENCES Band(id), FOREIGN KEY(albumId) REFERENCES Album(id));"
    };

    for (auto command: commands) {
        sqlite3_exec(cx, command.c_str(), nullptr, nullptr, nullptr);
    }

    sqlite3_prepare_v2(cx, "INSERT INTO Band VALUES (NULL, ?, ?)", -1, &createBandStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO Album VALUES (NULL, ?, ?, ?, ?)", -1, &createAlbumStmt, nullptr);
    sqlite3_prepare_v2(cx, "INSERT INTO Song VALUES (NULL, ?, ?, ?, ?, ?, ?)", -1, &createSongStmt, nullptr);
}
