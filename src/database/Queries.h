#pragma once

#include "database.h"

class sqlite3;
class sqlite3_stmt;

struct DBVersion {
    int major;
    int minor;
    int patch;
    DBVersion(int major, int minor, int patch): major(major), minor(minor), patch(patch) {}
};



/*
 * These definitions are used to set up our generic query-running mechanism.
 *
 * That mechanism needs some insight into query parameters and column results: how many there are, and what
 * types they are.
 */

enum DBType {
    INT,
    TEXT
};

struct TypeAndValue {
    DBType type;
    std::any value;
    TypeAndValue(DBType type, std::any value): type(type), value(value) {}
};

struct ColumnTypeSpec {
    DBType type;
    bool isOptional;
    ColumnTypeSpec(DBType type, bool isOptional):  type(type), isOptional(isOptional) {}
};

using InputParameterPack = std::vector<TypeAndValue>;
using ColumnTypePack = std::vector<ColumnTypeSpec>;
using SingleRowOutput = std::vector<std::any>;
using QueryOutput = std::vector<SingleRowOutput>;





/*
 * This class acts as a very simple base class for all queries. It handles storing SQLite-specific objects,
 * and handles the setup/teardown that is required at app startup/close.
 */
class BaseQuery {
    private:
        sqlite3* cx;
        UnicodeString sql;

    protected:
        sqlite3_stmt* stmt = nullptr;

    public:
        BaseQuery(const UnicodeString& sql);
        void prepare(sqlite3* cx);
        void finalize();
};



QueryOutput run_statement(sqlite3_stmt* stmt, const InputParameterPack& inputs, const ColumnTypePack& outputTypes);

/*
 * This template class is a gateway to all of the functionality of actually running a query (those details are not in
 * this header file).
 *
 * Individual queries will subclass from this, and provide query-specific information:
 *   - The actual SQL code
 *   - The input parameters, if any, along with their types
 *   - How to pull data from one row of the query result
 *
 * The subclasses merely need to call the superclass's constructor, and implement the `process_row` method.
 */
template<typename T>
class QuerySpec: public BaseQuery {
    private:
        ColumnTypePack types;
    protected:
        QuerySpec(const UnicodeString& sql, ColumnTypePack types): BaseQuery(sql), types(types) {}

        virtual T process_row(const SingleRowOutput& row) = 0;

        std::vector<T> run_query(const InputParameterPack& inputs) {
            auto output = run_statement(stmt, inputs, types);
            std::vector<T> locations;
            for (auto row: output) {
                locations.push_back(process_row(row));
            }
            return locations;
        }
};


// Retrieves the database version
class VersionQuery: public QuerySpec<DBVersion> {
    protected:
        DBVersion process_row(const SingleRowOutput& row);
    public:
    VersionQuery();
    DBVersion run();
};



// Base class for queries that return DBBand objects
class BandQueryBase: public QuerySpec<DBBand> {
    protected:
        DBBand process_row(const SingleRowOutput& row);
    public:
        BandQueryBase(const UnicodeString& sqlSuffix);
};

// Get a Band, given its ID
class BandQuery : public BandQueryBase {
    public:
        BandQuery();
        std::vector<DBBand> run(int bandId);
};

// Get a single Band, chosen at random
class RandomBandQuery : public BandQueryBase {
    public:
        RandomBandQuery();
        std::vector<DBBand> run();
};

// Get a list of all Bands
class AllBandQuery : public BandQueryBase {
    public:
        AllBandQuery();
        std::vector<DBBand> run();
};

class LocationBandQuery: public BandQueryBase {
    public:
        LocationBandQuery();
        std::vector<DBBand> run(int locationId);
};

// Get a list of Bands whose sortnames begin with the given prefix
class BandWithPrefixQuery : public BandQueryBase {
    public:
        BandWithPrefixQuery();
        std::vector<DBBand> run(const UnicodeString& prefix);
};




// Base class for queries that return DBAlbum objects
class AlbumQueryBase: public QuerySpec<DBAlbum> {
    protected:
        DBAlbum process_row(const SingleRowOutput& row);
    public:
        AlbumQueryBase(const UnicodeString& sqlSuffix);
};

// Get an Album, give its ID
class AlbumQuery : public AlbumQueryBase {
    public:
        AlbumQuery();
        std::vector<DBAlbum> run(int albumId);
};

// Get a single Album, chosen at random
class RandomAlbumQuery : public AlbumQueryBase {
    public:
        RandomAlbumQuery();
        std::vector<DBAlbum> run();
};

// Get all Albums by a particular Band
class AlbumsForBandQuery : public AlbumQueryBase {
    public:
        AlbumsForBandQuery();
        std::vector<DBAlbum> run(int bandId);
};




// Base class for queries that return DBSong objects
class SongQueryBase: public QuerySpec<DBSong> {
    protected:
        DBSong process_row(const SingleRowOutput& row);
    public:
        SongQueryBase(const UnicodeString& sqlSuffix);
};

// Get a Song, given its ID
class SongQuery : public SongQueryBase {
    public:
        SongQuery();
        std::vector<DBSong> run(int songId);
};

// Select a Song at random
class RandomSongsQuery : public SongQueryBase {
    public:
        RandomSongsQuery();
        std::vector<DBSong> run(int maxBatchSize);
};

// Select a random Song, given the Band
class RandomSongsForBandQuery : public SongQueryBase {
    public:
        RandomSongsForBandQuery();
        std::vector<DBSong> run(int bandId, int maxBatchSize);
};

// Select a random Song, given the Album
class RandomSongForAlbumQuery : public SongQueryBase {
    public:
        RandomSongForAlbumQuery();
        std::vector<DBSong> run(int albumId);
};

// Select a random Song, given a Year
class RandomSongForYearQuery : public SongQueryBase {
    public:
        RandomSongForYearQuery();
        std::vector<DBSong> run(const UnicodeString& year);
};

// Select a random Song, given a Location
class RandomSongForLocationQuery : public SongQueryBase {
    public:
        RandomSongForLocationQuery();
        std::vector<DBSong> run(int locationId);
};

// Select all Songs from an Album, in order
class OrderedSongsForAlbumQuery : public SongQueryBase {
    public:
        OrderedSongsForAlbumQuery();
        std::vector<DBSong> run(int albumId);
};

// Select all Songs from a Band, in chronological order
class OrderedSongsForBandQuery : public SongQueryBase {
    public:
        OrderedSongsForBandQuery();
        std::vector<DBSong> run(int bandId);
};

// Select Songs from a Band, which are not contained on an album
class LooseSongsForBandQuery : public SongQueryBase {
    public:
        LooseSongsForBandQuery();
        std::vector<DBSong> run(int bandId);
};



// Base class for queries that return a DBLocation
class LocationQueryBase: public QuerySpec<DBLocation> {
    protected:
        DBLocation process_row(const SingleRowOutput& row);
    public:
        LocationQueryBase(const UnicodeString& sqlSuffix);
};

// Get a Location, given its ID
class LocationQuery: public LocationQueryBase {
    public:
        LocationQuery();
        std::vector<DBLocation> run(int locationId);
};

// Get Locations associated with particular Band
class BandLocationQuery : public LocationQueryBase {
    public:
        BandLocationQuery();
        std::vector<DBLocation> run(int bandId);
};

// Get "root" Locations (those without a parent)
class RootLocationQuery : public LocationQueryBase {
    public:
        RootLocationQuery();
        std::vector<DBLocation> run();
};

// Get Locations under the given location
class ChildLocationQuery : public LocationQueryBase {
    public:
        ChildLocationQuery();
        std::vector<DBLocation> run(int parentId);
};

// Locations with no more than the given number of bands
class LonelyLocationQuery : public LocationQueryBase {
    public:
        LonelyLocationQuery();
        std::vector<DBLocation> run(int maxBandCount);
};


class IntQuery: public QuerySpec<int> {
    protected:
        int process_row(const SingleRowOutput& row);
    public:
        IntQuery(const UnicodeString& fullSql);
};


// Get all Years for which the database has music
class AllYearQuery : public IntQuery {
    public:
        AllYearQuery();
        std::vector<int> run();
};

// Get all Years for which the given band has songs
class BandYearQuery : public IntQuery {
    public:
        BandYearQuery();
        std::vector<int> run(int bandId);
};



// Base class for queries that return a string
class StringQuery: public QuerySpec<UnicodeString> {
    protected:
        UnicodeString process_row(const SingleRowOutput& row);
    public:
        StringQuery(const UnicodeString& fullSql);
};

class BandPrefixQuery: public StringQuery {
    public:
        BandPrefixQuery();
        std::vector<UnicodeString> run();
};
