#pragma once

#include "common/utils/utils.h"

#include <optional>
#include <vector>
#include <filesystem>
#include <memory>
#include <set>

class sqlite3;

/*
 * The following classes model the various tables in the database.
 *
 * There is no attempt to provide a helpful interface (see "collection" for that!). Each object is simply the
 * contents of one row of the relevant table.
 */
struct DBBand {
    int id;
    UnicodeString name;
    UnicodeString sortName;
    DBBand() = default;
    DBBand(int id, const UnicodeString& name, const UnicodeString& sortName) : id(id), name(name), sortName(sortName) {}
    DBBand(const DBBand& other) = default;
};

struct DBAlbum {
    int id;
    UnicodeString name;
    std::optional<int> year;
    std::optional<int> yearOrdinal;
    int bandId;
};

struct DBSong {
    int id;
    UnicodeString name;
    UnicodeString path;
    std::optional<int> year;
    std::optional<int> yearOrdinal;
    int bandId;
    std::optional<int> albumId;
    std::optional<int> trackIndex;
};

struct DBLocation {
    int id;
    UnicodeString name;
    std::optional<int> parentId;
    DBLocation(int id, const UnicodeString& name, std::optional<int> parentId): id(id), name(name), parentId(parentId) {}
    DBLocation() = default;
};


/*
 * This base class provides basic database access functionality, and doesn't know anything about music, or about the
 * music-specific database schema we use.
 *
 * This class is not intended to be used directly. See MusicDatabase instead.
 */
class Database {
    protected:
        sqlite3* cx;
        bool opened;
    public:
        Database(const std::filesystem::path& file);
        ~Database();
        bool is_connected();
};


/*
 * This class models our music database, providing methods that execute queries on the database.
 */
class MusicDatabaseImpl;
class MusicDatabase : public Database {
    private:
        std::unique_ptr<MusicDatabaseImpl> impl;
        bool valid;
    public:
        MusicDatabase(const std::filesystem::path& file);
        ~MusicDatabase();

        bool is_valid() { return valid; }

        DBBand get_band(int bandId);
        DBBand get_random_band();
        std::vector<UnicodeString> get_band_prefixes();
        std::vector<DBBand> get_all_bands();
        std::vector<DBBand> get_bands_for_location(int locationId);
        std::vector<DBBand> get_bands_with_prefix(const UnicodeString& prefix);

        DBAlbum get_album(int albumId);
        DBAlbum get_random_album();
        std::vector<DBAlbum> get_albums_for_band(int bandId);

        DBSong get_song(int songId);
        DBSong get_random_song_from_entire_database();
        std::vector<DBSong> get_random_songs_from_entire_database(int maxSongCount);

        DBSong get_random_song_for_band(int bandId);
        std::vector<DBSong> get_random_songs_for_band(int bandId, int maxSongCount);
        std::vector<DBSong> get_ordered_songs_for_band(int bandId);
        std::vector<DBSong> get_loose_songs_for_band(int bandId);

        DBSong get_random_song_for_album(int albumId);
        std::vector<DBSong> get_ordered_songs_for_album(int albumId);

        DBSong get_random_song_for_year(int yearId);
        DBSong get_random_song_for_location(int locationId);

        // A "lonely" location is a location with only one band
        std::set<int> get_lonely_location_ids();

        DBLocation get_location(int locationId);
        std::vector<DBLocation> get_locations_for_band(int bandId);
        std::vector<DBLocation> get_root_locations();
        std::vector<DBLocation> get_child_locations(int parentId);
        std::vector<DBLocation> get_lonely_locations(int maxBandCount);

        std::vector<int> get_all_years();
        std::vector<int> get_years_for_band(int bandId);
};
