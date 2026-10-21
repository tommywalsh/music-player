#pragma once

#include "utils/utils.h"

#include <string>
#include <optional>
#include <vector>
class sqlite3;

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
    std::string name;
    std::string path;
};

struct DBAlbum {
    int id;
    std::string name;
    std::string path;
    int bandId;
    std::optional<std::string> year;
};

struct DBSong {
    int id;
    std::string name;
    std::string path;
    std::optional<std::string> year;
    int bandId;
    std::optional<int> albumId;
    std::optional<int> trackIndex;
};

class sqlite3_stmt;

class MusicDatabase : public Database {
    private:
        /*
         * I don't love how SQL statements are handled here. It works fine, but whenever you want to add a new query,
         * you have to add code in like 7 different places. It'd be better if each statement's related code could all
         * go in one single place. So, I'd prefer if each query type were its own class, which implementes a common
         * abstract "Query" interface.  There are a couple of roadbocks to that, though.
         *
         * Each query statement needs to be "prepared" once. Then, it needs a new "binding" every time it is called,
         * and it needs a new "processing" step for each row in the returned data. But, different queries have
         * different numbers and types of data for the binding/processing, so this doesn't suit itself well to a
         * unified interface. We could instead use templates, or a union datatype like std::any, but the amount of
         * boilerplate necessary is even more of a pain than the current scheme.
         *
         * We probably won't need to add a ton more queries, so I guess it's best to just hold my nose and accept
         * this imperfect system
         */
        sqlite3_stmt* getBandStmt;
        sqlite3_stmt* getRandomBandStmt;
        sqlite3_stmt* getAlbumStmt;
        sqlite3_stmt* getRandomAlbumStmt;
        sqlite3_stmt* getRandomSongStmt;
        sqlite3_stmt* getRandomSongForBandStmt;
        sqlite3_stmt* getRandomSongForAlbumStmt;
        sqlite3_stmt* getRandomSongForYear;
        sqlite3_stmt* getOrderedSongsForAlbumStmt;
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

        int add_band(const std::string& path, const std::string& name);

        int add_album(const std::string& path, const std::string& name, int bandId, std::optional<std::string> year);

        int add_song(const std::string& path, const std::string& name, int bandId, std::optional<int> albumId, std::optional<int> trackIndex, std::optional<std::string> year);

};
