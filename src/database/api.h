#pragma once

#include "utils.h"

#include <string>
#include <optional>
#include <vector>
#include <filesystem>
#include <memory>
#include <set>

class sqlite3;

class Database {
    protected:
        sqlite3* cx;
        bool opened;
    public:
        Database(const std::filesystem::path& file);
        ~Database();
        bool is_connected();
};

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
    int bandId;
    std::optional<UnicodeString> year;
};

struct DBSong {
    int id;
    UnicodeString name;
    UnicodeString path;
    std::optional<UnicodeString> year;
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

        DBAlbum get_album(int albumId);
        DBAlbum get_random_album();
        std::vector<DBAlbum> get_albums_for_band(int bandId);

        DBSong get_song(int songId);
        DBSong get_random_song_from_entire_database();

        DBSong get_random_song_for_band(int bandId);
        std::vector<DBSong> get_ordered_songs_for_band(int bandId);

        DBSong get_random_song_for_album(int albumId);
        std::vector<DBSong> get_ordered_songs_for_album(int albumId);

        DBSong get_random_song_for_year(int year);
        DBSong get_random_song_for_location(int locationId);

        std::optional<int> get_location_id(std::string name, std::optional<int> parentId);
        std::optional<int> get_root_location_id(std::string name);
        std::optional<int> get_child_location_id(std::string name, int parentId);
        std::set<int> get_lonely_location_ids();

        DBLocation get_location(int locationId);
        std::vector<DBLocation> get_locations_for_band(int bandId);

        std::vector<UnicodeString> get_all_years();
};
