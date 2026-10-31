#pragma once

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

class SingleSongQuery : public SelectQuery {
    private:
        DBSong song;
    public:
        bool process_row(sqlite3_stmt* stmt);
        DBSong get_song() {return song;}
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
