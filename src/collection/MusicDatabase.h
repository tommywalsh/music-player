#pragma once

#include "utils.h"

#include <string>
#include <optional>
#include <vector>
class sqlite3;
class sqlite3_stmt;

class Database {
    protected:
        sqlite3* cx;
        bool opened;
    public:
        Database(const std::string& file, bool allowWriting);
        ~Database();
        bool is_connected();
};

struct DBBand {
    int id;
    UnicodeString name;
    UnicodeString path;
    DBBand() = default;
    DBBand(int id, const UnicodeString& name, const UnicodeString& path) : id(id), name(name), path(path) {}
    DBBand(const DBBand& other) = default;
};

struct DBAlbum {
    int id;
    UnicodeString name;
    UnicodeString path;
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



class sqlite3_stmt;

class MusicDatabase : public Database {
    private:
        BandQuery bandQuery;
        RandomBandQuery randomBandQuery;
        AlbumQuery albumQuery;
        RandomAlbumQuery randomAlbumQuery;
        RandomSongQuery randomSongQuery;
        RandomSongForBandQuery randomSongForBandQuery;
        RandomSongForAlbumQuery randomSongForAlbumQuery;
        RandomSongForYearQuery randomSongForYearQuery;
        OrderedSongsForAlbumQuery orderedSongsForAlbumQuery;
        OrderedSongsForBandQuery orderedSongsForBandQuery;
        std::vector<SelectQuery*> allQueries;
        void initialize_statements();

    protected:
        MusicDatabase(bool allowWriting);
    public:
        MusicDatabase();
        ~MusicDatabase();

        DBBand get_band(int bandId);
        DBBand get_random_band();

        DBAlbum get_album(int albumId);
        DBAlbum get_random_album();

        DBSong get_random_song_from_entire_database();

        DBSong get_random_song_for_band(int bandId);
        std::vector<DBSong> get_ordered_songs_for_band(int bandId);

        DBSong get_random_song_for_album(int albumId);
        std::vector<DBSong> get_ordered_songs_for_album(int albumId);

        DBSong get_random_song_for_year(int year);
};

class WritableMusicDatabase : public MusicDatabase {
    private:
        sqlite3_stmt* createBandStmt;
        sqlite3_stmt* createAlbumStmt;
        sqlite3_stmt* createSongStmt;
    public:
        WritableMusicDatabase();
        ~WritableMusicDatabase();

        // This will initialize a brand-new database with table definitions
        void initialize();

        int add_band(const std::string& path, const std::string& name, const std::string& sortName);

        int add_album(const std::string& path, const std::string& name, int bandId, std::optional<std::string> year);

        int add_song(const std::string& path, const std::string& name, int bandId, std::optional<int> albumId, std::optional<int> trackIndex, std::optional<std::string> year);

};
