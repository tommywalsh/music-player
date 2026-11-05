#pragma once

#include "database.h"
#include <set>

class sqlite3;
class sqlite3_stmt;

struct DBVersion {
    int major;
    int minor;
    int patch;
    DBVersion(int major, int minor, int patch): major(major), minor(minor), patch(patch) {}
};

const DBVersion EXPECTED_VERSION = DBVersion(0, 3, 0);

class SelectQuery {
        sqlite3_stmt* stmt = nullptr;
    public:
        void prepare(sqlite3* cx);
        void dispose();
        void run(sqlite3* cx);

        virtual std::string get_query_text() = 0;
        virtual void rebind_query_params(sqlite3_stmt* stmt) = 0;
        virtual bool process_row(sqlite3_stmt* stmt) = 0;
};

class VersionQuery: public SelectQuery {
        DBVersion version{0,0,0};
    public:
        std::string get_query_text() { return "SELECT major, minor, patch FROM Version"; }
        void rebind_query_params(sqlite3_stmt* stmt) {}
        bool process_row(sqlite3_stmt* stmt);
        DBVersion get_version() { return version; }
};

class LocationQuery: public SelectQuery {
    protected:
        std::optional<int> locationId;
        std::string name;
    public:
        void set_name(const std::string& name) { this->name = name; }
        virtual bool process_row(sqlite3_stmt* stmt);
        std::optional<int> get_id() {return locationId;}
};

class RootLocationQuery: public LocationQuery {
    public:
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class ChildLocationQuery: public LocationQuery {
        int parentId;
    public:
        void set_params(const std::string& name, int parentId) {
            this->name = name;
            this->parentId = parentId;
        }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class LonelyLocationQuery: public SelectQuery {
    std::set<int> lonely_ids;
    public:
        std::string get_query_text() { return "SELECT locationId FROM BandLocation GROUP BY locationId HAVING count(*) < 2";}
        void rebind_query_params(sqlite3_stmt* stmt) {}
        bool process_row(sqlite3_stmt* stmt);
        std::set<int> get_ids() { return lonely_ids; }
};

class BandLocationQuery: public SelectQuery {
    int bandId;
    std::vector<DBLocation> locations;
    public:
        void set_band(int bandId) { this->bandId = bandId; }
        std::string get_query_text() { return "SELECT Location.id, Location.name, Location.parentId FROM Location, BandLocation WHERE BandLocation.locationId = Location.id AND BandLocation.BandId = ?"; }
        void rebind_query_params(sqlite3_stmt* stmt);
        bool process_row(sqlite3_stmt* stmt);
        std::vector<DBLocation> get_locations() { return locations; }
};

class SingleSongQuery : public SelectQuery {
    private:
        DBSong song;
    public:
        bool process_row(sqlite3_stmt* stmt);
        DBSong get_song() {return song;}
};

class SongQuery: public SingleSongQuery {
    private:
        int songId;
    public:
        void set_song_id(int songId) {this->songId = songId;}
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class RandomSongQuery: public SingleSongQuery {
    std::string get_query_text();
    void rebind_query_params(sqlite3_stmt* stmt) {}
};

class RandomSongForBandQuery: public SingleSongQuery {
    private:
        int band;
    public:
        void set_band(int bandId) { band = bandId; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class RandomSongForAlbumQuery: public SingleSongQuery {
    private:
        int album;
    public:
        void set_album(int albumId) { album = albumId; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class RandomSongForYearQuery: public SingleSongQuery {
    private:
        int year;
    public:
        void set_year(int yr) { year = yr; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class RandomSongForLocationQuery: public SingleSongQuery {
    private:
        int locationId;
    public:
        void set_location(int locationId) { this->locationId = locationId; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
};

class OrderedSongsForAlbumQuery: public SelectQuery {
    private:
        std::vector<DBSong> songs;
        int album;
    public:
        void set_album(int albumId) { album = albumId; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
        bool process_row(sqlite3_stmt* stmt);
        std::vector<DBSong> get_songs() {return songs;}
};

class OrderedSongsForBandQuery: public SelectQuery {
    private:
        std::vector<DBSong> songs;
        int band;
    public:
        void set_band(int bandId) { band = bandId; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
        bool process_row(sqlite3_stmt* stmt);
        std::vector<DBSong> get_songs() {return songs;}
};


class SingleBandQuery : public SelectQuery {
    private:
        DBBand band;
    public:
        bool process_row(sqlite3_stmt* stmt);
        DBBand get_band() {return band;}
};

class RandomBandQuery: public SingleBandQuery {
    public:
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt) {}
};

class BandQuery: public SingleBandQuery {
    private:
        int bandId;
    public:
    void set_band(int bandId) {
        this->bandId = bandId;
    }
    std::string get_query_text();
    void rebind_query_params(sqlite3_stmt* stmt);
};

class LocationFromIdQuery: public SelectQuery {
    private:
        int locationId;
        DBLocation location;
    public:
        std::string get_query_text() { return "SELECT id, name, parentId FROM Location WHERE id = ?";}
        void set_id(int id) {locationId = id;}
        void rebind_query_params(sqlite3_stmt* stmt);
        bool process_row(sqlite3_stmt* stmt);
        DBLocation get_location() {return location;}
};

class SingleAlbumQuery : public SelectQuery {
    private:
        DBAlbum album;
    public:
        bool process_row(sqlite3_stmt* stmt);
        DBAlbum get_album() {return album;}
};

class RandomAlbumQuery: public SingleAlbumQuery {
    public:
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt) {}
};

class AlbumQuery: public SingleAlbumQuery {
    private:
        int albumId;
    public:
    void set_album(int albumId) {
        this->albumId = albumId;
    }
    std::string get_query_text();
    void rebind_query_params(sqlite3_stmt* stmt);
};

class AlbumsForBandQuery: public SelectQuery {
    private:
        int bandId;
        std::vector<DBAlbum> albums;
    public:
        void set_band(int bandId) { this->bandId = bandId; }
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
        bool process_row(sqlite3_stmt* stmt);
        std::vector<DBAlbum> get_albums() { return albums; }
};

class AllYearQuery: public SelectQuery {
    private:
        std::vector<UnicodeString> years;
    public:
        std::string get_query_text();
        void rebind_query_params(sqlite3_stmt* stmt);
        bool process_row(sqlite3_stmt* stmt);
        std::vector<UnicodeString> get_years() { return years; }
};
