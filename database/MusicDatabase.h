#pragma once

#include <string>
#include <optional>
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

class MusicDatabase : public Database {
    protected:
        MusicDatabase(bool allowWriting);
    public:
        MusicDatabase();
};

class sqlite3_stmt;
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

        int add_album(const std::string& path, const std::string& name, int bandId);
        int add_album(const std::string& path, const std::string& name, int bandId, const std::string& year);

        int add_song(const std::string& path, const std::string& name, int bandId, std::optional<int> albumId, std::optional<int> trackIndex, std::optional<std::string> year);

};
