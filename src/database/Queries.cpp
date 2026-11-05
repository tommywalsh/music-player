#include "database.h"
#include "utils.h"

#include "Queries.h"
#include "sqlite3.h"

#include <string>
#include <cassert>

const std::string BASE_BAND_SELECT = "SELECT id, name, sortName FROM Band ";
const std::string BASE_ALBUM_SELECT = "SELECT id, name, bandId, year FROM Album ";
const std::string BASE_SONG_SELECT = "SELECT id, name, path, bandId, albumId, trackIndex, year FROM Song ";


std::optional<UnicodeString> get_optional_column_ustring(sqlite3_stmt* stmt, int col) {
    if (sqlite3_column_type(stmt, col) == SQLITE_TEXT) {
        return UnicodeString::from_utf8_uchar(sqlite3_column_text(stmt, col));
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
    return UnicodeString::from_utf8_uchar(sqlite3_column_text(stmt, col));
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
    albumData.bandId = sqlite3_column_int(stmt, 2);
    albumData.year = get_optional_column_ustring(stmt, 3);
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
    assert(result == SQLITE_OK);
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

bool LonelyLocationQuery::process_row(sqlite3_stmt* stmt) {
    lonely_ids.insert(sqlite3_column_int(stmt, 0));
    return true;
};


bool VersionQuery::process_row(sqlite3_stmt* stmt) {
    version.major = sqlite3_column_int(stmt, 0);
    version.minor = sqlite3_column_int(stmt, 1);
    version.patch = sqlite3_column_int(stmt, 2);
    return false;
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


std::string AlbumsForBandQuery::get_query_text() {
    return "SELECT id, name FROM Album WHERE bandId = ? ORDER BY year, yearOrdinal, name";
}

void AlbumsForBandQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, bandId);
    albums.clear();
}

bool AlbumsForBandQuery::process_row(sqlite3_stmt* stmt) {
    albums.push_back(extract_album(stmt));
    return true;
}


bool SingleSongQuery::process_row(sqlite3_stmt *stmt) {
     song = extract_song(stmt);
     return false; // Always ask for only one song
}

std::string SongQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE id = ?";
}

void SongQuery::rebind_query_params(sqlite3_stmt *stmt) {
    sqlite3_bind_int(stmt, 1, songId);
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

std::string RandomSongForLocationQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE bandId IN (SELECT bandId FROM BandLocation WHERE locationId = ?) ORDER BY random()";
}

void RandomSongForLocationQuery::rebind_query_params(sqlite3_stmt *stmt) {
    sqlite3_bind_int(stmt, 1, locationId);
};

std::string OrderedSongsForAlbumQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE albumId = ? ORDER BY trackIndex";
}

void OrderedSongsForAlbumQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, album);
    songs.clear();
}

bool OrderedSongsForAlbumQuery::process_row(sqlite3_stmt* stmt) {
    songs.push_back(extract_song(stmt));
    return true; // Always ask for additional songs (if available)
}

std::string OrderedSongsForBandQuery::get_query_text() {
    return BASE_SONG_SELECT + "WHERE bandId = ? ORDER BY year, yearOrdinal, trackIndex";
}

void OrderedSongsForBandQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, band);
}

bool OrderedSongsForBandQuery::process_row(sqlite3_stmt* stmt) {
    songs.push_back(extract_song(stmt));
    return true; // Always ask for additional songs (if available)
}


void LocationFromIdQuery::rebind_query_params(sqlite3_stmt* stmt){
    sqlite3_bind_int(stmt, 1, locationId);
}

bool LocationFromIdQuery::process_row(sqlite3_stmt* stmt) {
    location.id = sqlite3_column_int(stmt, 0);
    location.name = get_column_ustring(stmt, 1);
    location.parentId = sqlite3_column_int(stmt, 2);
    return false;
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

void BandLocationQuery::rebind_query_params(sqlite3_stmt* stmt) {
    sqlite3_bind_int(stmt, 1, bandId);
    locations.clear();
}

bool BandLocationQuery::process_row(sqlite3_stmt* stmt) {
    auto id = sqlite3_column_int(stmt, 0);
    auto name = get_column_ustring(stmt, 1);
    auto parent = get_optional_column_int(stmt, 2);
    locations.push_back(DBLocation(id, name, parent));
    return true;
}

std::string AllYearQuery::get_query_text() {
    return "SELECT DISTINCT year FROM Song WHERE year IS NOT NULL ORDER BY year";
}

void AllYearQuery::rebind_query_params(sqlite3_stmt* stmt) {
    years.clear();
}

bool AllYearQuery::process_row(sqlite3_stmt* stmt) {
    years.push_back(get_column_ustring(stmt, 0));
    return true;
}
