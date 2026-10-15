#include "database.h"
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

const char* DB_FILENAME="mcotp.sqlite";


MusicDatabase::MusicDatabase(bool allowWriting) : Database(DB_FILENAME, allowWriting) {}
MusicDatabase::MusicDatabase() : Database(DB_FILENAME, false) {}

WritableMusicDatabase::WritableMusicDatabase() : MusicDatabase(true) {}

WritableMusicDatabase::~WritableMusicDatabase() {
    sqlite3_finalize(createBandStmt);
    sqlite3_finalize(createAlbumStmt);
}

void _add_album(sqlite3_stmt* createAlbumStmt, const std::string &path, const std::string &name, int bandId, std::optional<std::string> year) {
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
}

int WritableMusicDatabase::add_album(const std::string &path, const std::string &name, int bandId, const std::string& year) {
    _add_album(createAlbumStmt, path, name, bandId, std::optional<std::string>(year));
    return sqlite3_last_insert_rowid(cx);
}

int WritableMusicDatabase::add_album(const std::string &path, const std::string &name, int bandId) {
    _add_album(createAlbumStmt, path, name, bandId, std::optional<std::string>());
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
    const std::vector<std::string> commands{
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

MusicCollection::MusicCollection() {
    // We always begin with a read-only database connection.
    // We might need to make another connection later, if we need to build it from scratch.
    db = std::make_shared<MusicDatabase>();
}

bool MusicCollection::is_initialized() {
    return db->is_connected();
}

#include <cassert>
void scan_files_into_new_database() {
    WritableMusicDatabase wdb;
    assert(wdb.is_connected());

    wdb.initialize();

    scan_mcotp(&wdb);
}

void MusicCollection::initialize() {
    assert(!db->is_connected());

    scan_files_into_new_database();

    // Now, we have a database to connect to, so swap in a new connection
    db = std::make_shared<MusicDatabase>();
    assert(db->is_connected());
}
