#include "database.h"
#include "common/utils/utils.h"

#include "Queries.h"
#include "sqlite3.h"

#include <string>
#include <cassert>


// Utility functions for pulling data from SQLite3
namespace {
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
} // end namespace





BaseQuery::BaseQuery(const UnicodeString& sql): sql(sql) {}

void BaseQuery::prepare(sqlite3* cx) {
    this->cx = cx;
    auto result = sqlite3_prepare_v2(this->cx, sql.to_utf8_string().c_str(), -1, &stmt, nullptr);
    assert(result == SQLITE_OK);
}

void BaseQuery::finalize() {
    sqlite3_finalize(stmt);
    stmt = nullptr;
    cx = nullptr;
}



// Utility functions for marshalling C++ types into SQLite paramaters
namespace {
TypeAndValue make_param(const UnicodeString& str) {
    return TypeAndValue(TEXT, str);
}

TypeAndValue make_param(int intVal) {
    return TypeAndValue(INT, intVal);
}

InputParameterPack make_params() {
    return InputParameterPack();
}

template <typename T1>
InputParameterPack make_params(T1 p1) {
    return InputParameterPack{make_param(p1)};
}

template <typename T1, typename T2>
InputParameterPack make_params(T1 p1, T2 p2) {
    return InputParameterPack{make_param(p1), make_param(p2)};
}

void bind_param(sqlite3_stmt* stmt, int position, const TypeAndValue& param) {
    if (param.type == INT) {
        sqlite3_bind_int(stmt, position, std::any_cast<int>(param.value));
    } else {
        assert(param.type == TEXT);
        auto text = std::any_cast<UnicodeString>(param.value);
        auto result = sqlite3_bind_text(stmt, position, text.to_utf8_string().c_str(), -1, SQLITE_TRANSIENT);
        assert(result == SQLITE_OK);
    }
}

void bind_params(sqlite3_stmt* stmt, const InputParameterPack& params) {

    int pos = 1;  // input params count from 1
    for (auto param: params) {
        bind_param(stmt, pos, param);
        ++pos;
    }
}
} // end namespace



// Utilty function for marshalling SQLite outputs into C++ types
namespace {
std::any get_column(sqlite3_stmt* stmt, int columnNumber, ColumnTypeSpec spec) {
    if (spec.type == INT) {
        if (spec.isOptional) {
            return get_optional_column_int(stmt, columnNumber);
        } else {
            return sqlite3_column_int(stmt, columnNumber);
        }
    } else {
        assert(spec.type == TEXT);
        if (spec.isOptional) {
            return get_optional_column_ustring(stmt, columnNumber);
        } else {
            return get_column_ustring(stmt, columnNumber);
        }
    }
}

SingleRowOutput process_single_row(sqlite3_stmt* stmt, const ColumnTypePack& outputSpecs) {
    SingleRowOutput output;
    int pos = 0; // output columns count from 0
    for (auto spec: outputSpecs) {
        output.push_back(get_column(stmt, pos, spec));
        ++pos;
    }
    return output;
}
} // end namespace




/*
 * This is the fully generic SQLite3 query runner.
 *
 * Note that this code will always process every single row of the query, and store all of the results to memory.
 *
 * It would be "better" to only process rows as they are needed. For example, by returning some sort of "accessor"
 * object, rather than returning the whole set of results.  However, this app never actually has the need to run any
 * queries with large amounts of outputs. So in our case we can skip the code (and cognitive) complexity of
 * bothering with that, at least for now.
 */

QueryOutput run_statement(sqlite3_stmt* stmt, const InputParameterPack& inputs, const ColumnTypePack& outputTypes) {
    sqlite3_reset(stmt);
    sqlite3_clear_bindings(stmt);
    bind_params(stmt, inputs);

    QueryOutput output;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        output.push_back(process_single_row(stmt, outputTypes));
    }
    return output;
}


namespace {
ColumnTypeSpec opt(DBType type) {return ColumnTypeSpec(type, true);}
ColumnTypeSpec req(DBType type) {return ColumnTypeSpec(type, false);}
}



VersionQuery::VersionQuery(): QuerySpec("SELECT major, minor, patch FROM Version"_us,
    {req(INT), req(INT), req(INT)}) {}

DBVersion VersionQuery::process_row(const SingleRowOutput& row) {
    return DBVersion{
        std::any_cast<int>(row[0]),
        std::any_cast<int>(row[1]),
        std::any_cast<int>(row[2]),
    };
}

DBVersion VersionQuery::run() {
    auto params = make_params();
    return run_query(params)[0];
}





IntQuery::IntQuery(const UnicodeString& fullSql): QuerySpec(fullSql, {req(INT)}) {}

int IntQuery::process_row(const SingleRowOutput& row) {
    return std::any_cast<int>(row[0]);
}


AllYearQuery::AllYearQuery(): IntQuery("SELECT DISTINCT year FROM Song WHERE year IS NOT NULL ORDER BY year"_us) {}

std::vector<int> AllYearQuery::run() {
    return run_query(make_params());
}


BandYearQuery::BandYearQuery(): IntQuery("SELECT DISTINCT year FROM Song WHERE year IS NOT NULL AND bandId = ? ORDER BY year"_us) {}

std::vector<int> BandYearQuery::run(int bandId) {
    return run_query(make_params(bandId));
}


StringQuery::StringQuery(const UnicodeString& fullSql): QuerySpec(fullSql, {req(TEXT)}) {}

UnicodeString StringQuery::process_row(const SingleRowOutput& row) {
    return std::any_cast<UnicodeString>(row[0]);
}



BandPrefixQuery::BandPrefixQuery(): StringQuery("SELECT DISTINCT substr(name, 1, 1) AS prefix FROM Band ORDER BY prefix"_us) {}

std::vector<UnicodeString> BandPrefixQuery::run() {
    return run_query(make_params());
}





namespace {
    const auto BASE_BAND_SELECT = "SELECT id, name, sortName FROM Band "_us;
    const auto BASE_ALBUM_SELECT = "SELECT id, name, year, yearOrdinal, bandId FROM Album "_us;
    const auto BASE_SONG_SELECT = "SELECT id, name, path, year, yearOrdinal, bandId, albumId, trackIndex FROM Song "_us;
    const auto BASE_LOCATION_SELECT = "SELECT Location.id, Location.name, Location.parentId FROM Location "_us;
}


DBBand BandQueryBase::process_row(const SingleRowOutput& row) {
    return DBBand(
        std::any_cast<int>(row[0]),
        std::any_cast<UnicodeString>(row[1]),
        std::any_cast<UnicodeString>(row[2])
    );
}

BandQueryBase::BandQueryBase(const UnicodeString& sqlSuffix): QuerySpec(BASE_BAND_SELECT + sqlSuffix,
    {req(INT), req(TEXT), req(TEXT)}) {}

BandQuery::BandQuery(): BandQueryBase("where id = ?"_us) {}

std::vector<DBBand> BandQuery::run(int bandId) {
    return run_query(make_params(bandId));
}

AllBandQuery::AllBandQuery(): BandQueryBase("ORDER BY sortName"_us) {}

std::vector<DBBand> AllBandQuery::run() {
    return run_query(make_params());
}

LocationBandQuery::LocationBandQuery(): BandQueryBase("WHERE id IN (SELECT bandId FROM BandLocation WHERE locationId = ?) ORDER BY sortName"_us) {}

std::vector<DBBand> LocationBandQuery::run(int locationId) {
    return run_query(make_params(locationId));
}


RandomBandQuery::RandomBandQuery(): BandQueryBase("ORDER BY random()"_us) {}

std::vector<DBBand> RandomBandQuery::run() {
    return run_query(make_params());
}

BandWithPrefixQuery::BandWithPrefixQuery(): BandQueryBase("WHERE substr(sortName, 1, ?) == ? ORDER BY sortName"_us) {}

std::vector<DBBand> BandWithPrefixQuery::run(const UnicodeString& prefix) {
    // SQLite wants the length in CODEPOINTS (not bytes or glyphs)
    auto prefixLength = prefix.codepoint_length();
    return run_query(make_params(prefixLength, prefix));
}




DBAlbum AlbumQueryBase::process_row(const SingleRowOutput& row) {
    DBAlbum album;
    album.id = std::any_cast<int>(row[0]);
    album.name = std::any_cast<UnicodeString>(row[1]);
    album.year = std::any_cast<std::optional<int>>(row[2]);
    album.yearOrdinal = std::any_cast<std::optional<int>>(row[3]);
    album.bandId = std::any_cast<int>(row[4]);
    return album;
}

AlbumQueryBase::AlbumQueryBase(const UnicodeString& sqlSuffix): QuerySpec(BASE_ALBUM_SELECT + sqlSuffix,
    {req(INT), req(TEXT), opt(INT), opt(INT), req(INT)}) {}

AlbumQuery::AlbumQuery(): AlbumQueryBase("where id = ?"_us) {}

std::vector<DBAlbum> AlbumQuery::run(int albumId) {
    return run_query(make_params(albumId));
}

AlbumsForBandQuery::AlbumsForBandQuery(): AlbumQueryBase("WHERE bandId = ? ORDER BY year, yearOrdinal, name"_us) {}

std::vector<DBAlbum> AlbumsForBandQuery::run(int bandId) {
    return run_query(make_params(bandId));
}

RandomAlbumQuery::RandomAlbumQuery(): AlbumQueryBase("ORDER BY random()"_us) {}

std::vector<DBAlbum> RandomAlbumQuery::run() {
    return run_query(make_params());
}






DBSong SongQueryBase::process_row(const SingleRowOutput& row) {
    DBSong song;
    song.id = std::any_cast<int>(row[0]);
    song.name = std::any_cast<UnicodeString>(row[1]);
    song.path = std::any_cast<UnicodeString>(row[2]);
    song.year = std::any_cast<std::optional<int>>(row[3]);
    song.yearOrdinal = std::any_cast<std::optional<int>>(row[4]);
    song.bandId = std::any_cast<int>(row[5]);
    song.albumId = std::any_cast<std::optional<int>>(row[6]);
    song.trackIndex = std::any_cast<std::optional<int>>(row[7]);
    return song;
}

SongQueryBase::SongQueryBase(const UnicodeString& sqlSuffix): QuerySpec(BASE_SONG_SELECT + sqlSuffix,
    {req(INT), req(TEXT), req(TEXT), opt(INT), opt(INT), req(INT), opt(INT), opt(INT)}) {}

SongQuery::SongQuery(): SongQueryBase("where id = ?"_us) {}

std::vector<DBSong> SongQuery::run(int locationId) {
    return run_query(make_params(locationId));
}

RandomSongsQuery::RandomSongsQuery(): SongQueryBase("ORDER BY random() LIMIT ?"_us) {}

std::vector<DBSong> RandomSongsQuery::run(int maxBatchSize) {
    return run_query(make_params(maxBatchSize));
}

RandomSongsForBandQuery::RandomSongsForBandQuery(): SongQueryBase("WHERE bandId = ? ORDER BY random() LIMIT ?"_us) {}

std::vector<DBSong> RandomSongsForBandQuery::run(int bandId, int maxBatchSize) {
    return run_query(make_params(bandId, maxBatchSize));
}

RandomSongForAlbumQuery::RandomSongForAlbumQuery(): SongQueryBase("WHERE albumId = ? ORDER BY random() LIMIT 1"_us) {}

std::vector<DBSong> RandomSongForAlbumQuery::run(int albumId) {
    return run_query(make_params(albumId));
}

RandomSongForYearQuery::RandomSongForYearQuery(): SongQueryBase("WHERE year = ? ORDER BY random() LIMIT 1"_us) {}

std::vector<DBSong> RandomSongForYearQuery::run(const UnicodeString& year) {
    return run_query(make_params(year));
}

RandomSongForLocationQuery::RandomSongForLocationQuery(): SongQueryBase("WHERE bandId IN (SELECT bandId FROM BandLocation WHERE locationId = ?) ORDER BY random() LIMIT 1"_us) {}

std::vector<DBSong> RandomSongForLocationQuery::run(int locationId) {
    return run_query(make_params(locationId));
}

OrderedSongsForAlbumQuery::OrderedSongsForAlbumQuery(): SongQueryBase("WHERE albumId = ? ORDER BY trackIndex"_us) {}

std::vector<DBSong> OrderedSongsForAlbumQuery::run(int albumId) {
    return run_query(make_params(albumId));
}

OrderedSongsForBandQuery::OrderedSongsForBandQuery(): SongQueryBase("WHERE bandId = ? ORDER BY year, yearOrdinal, trackIndex"_us) {}

std::vector<DBSong> OrderedSongsForBandQuery::run(int bandId) {
    return run_query(make_params(bandId));
}

LooseSongsForBandQuery::LooseSongsForBandQuery(): SongQueryBase("WHERE bandId = ? AND albumId IS NULL ORDER BY year, yearOrdinal, trackIndex"_us) {}

std::vector<DBSong> LooseSongsForBandQuery::run(int bandId) {
    return run_query(make_params(bandId));
}





DBLocation LocationQueryBase::process_row(const SingleRowOutput& row) {
    return DBLocation(
        std::any_cast<int>(row[0]),
        std::any_cast<UnicodeString>(row[1]),
        std::any_cast<std::optional<int>>(row[2])
    );
}

LocationQueryBase::LocationQueryBase(const UnicodeString& sqlSuffix): QuerySpec(BASE_LOCATION_SELECT + sqlSuffix,
    {req(INT), req(TEXT), opt(INT)}) {}

LocationQuery::LocationQuery(): LocationQueryBase("where id = ?"_us) {}

std::vector<DBLocation> LocationQuery::run(int locationId) {
    return run_query(make_params(locationId));
}

BandLocationQuery::BandLocationQuery(): LocationQueryBase(", BandLocation WHERE BandLocation.locationId = Location.id AND BandLocation.bandId = ?"_us) {}

std::vector<DBLocation> BandLocationQuery::run(int bandId) {
    return run_query(make_params(bandId));
}

RootLocationQuery::RootLocationQuery(): LocationQueryBase("WHERE Location.parentId IS NULL ORDER BY name"_us) {}

std::vector<DBLocation> RootLocationQuery::run() {
    return run_query(make_params());
}

ChildLocationQuery::ChildLocationQuery(): LocationQueryBase("WHERE Location.parentId = ? ORDER BY name"_us) {}

std::vector<DBLocation> ChildLocationQuery::run(int parentId) {
    return run_query(make_params(parentId));
}

LonelyLocationQuery::LonelyLocationQuery():
    LocationQueryBase("WHERE Location.id IN (SELECT locationId FROM BandLocation GROUP BY locationId HAVING count(*) <= ?)"_us)
{}

std::vector<DBLocation> LonelyLocationQuery::run(int maxBandCount) {
    return run_query(make_params(maxBandCount));
}
