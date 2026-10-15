#include "MusicDatabase.h"

#include <filesystem>
#include <optional>
#include <string>
#include <set>

const char* MCOTP_ROOT = "/net/vault.local/storage/media/music/mcotp/";

const std::set<std::string> ALLOWED_SONG_SUFFIXES {
    ".flac",
    ".m4a",
    ".mp3",
    ".mp4",
    ".ogg"
};


using PrefixAndStem = std::pair<std::optional<std::string>, std::string>;

PrefixAndStem split_at_first_dash(const std::string& fullString) {
    auto prefixEnd = fullString.find(" - ");
    int albumId = 0;
    if (prefixEnd == std::string::npos) {
        // There is no dash in this string
        return std::make_pair(std::optional<std::string>(), fullString);
    } else {
        auto prefix = fullString.substr(0, prefixEnd);
        auto stemStart = prefixEnd + 3;
        auto stem = fullString.substr(stemStart, std::string::npos);
        return std::make_pair(prefix, stem);
    }
}

bool is_band_dir(const std::filesystem::directory_entry& entry) {
    auto dirname = entry.path().stem().string();
    return entry.is_directory() && !dirname.empty() && dirname[0] != '[';
}

bool is_album_dir(const std::filesystem::directory_entry& entry) {
    auto dirname = entry.path().stem().string();
    return entry.is_directory() && !dirname.empty() && dirname[0] != '[';
}


bool is_song_file(const std::filesystem::directory_entry& entry) {
    auto suffix = entry.path().extension().string();
    return entry.is_regular_file() && ALLOWED_SONG_SUFFIXES.contains(suffix);
}

bool is_metadata_file(const std::filesystem::directory_entry& entry) {
    return entry.is_regular_file() && entry.path().filename() == "metadata.json";
}

void process_loose_song_file(WritableMusicDatabase* db, const std::filesystem::directory_entry& songFile, int bandId) {
    auto stem = songFile.path().stem().string();
    auto yearAndName = split_at_first_dash(stem);
    auto year = yearAndName.first;
    auto name = yearAndName.second;
    db->add_song(songFile.path().string(), name, bandId, std::optional<int>(), std::optional<int>(), year);
}

std::optional<int> string_to_int(const std::string& str) {
    char *end;
    long val;
    errno = 0;
    val = strtol(str.c_str(), &end, 10);
    if (errno == 0) {
        return static_cast<int>(val);
    }
    return std::optional<int>();
}

void process_album_song_file(WritableMusicDatabase* db, const std::filesystem::directory_entry& songFile, int bandId, int albumId, std::optional<std::string> year) {
    auto stem = songFile.path().stem().string();
    auto trackAndName = split_at_first_dash(stem);
    auto trackStr = trackAndName.first;
    std::optional<int> trackNum;
    if (trackStr) {
        trackNum = string_to_int(*trackStr);
    }

    auto name = trackAndName.second;
    db->add_song(songFile.path().string(), name, bandId, albumId, trackNum, year);
}


void process_album_dir(WritableMusicDatabase* db, const std::filesystem::directory_entry& albumDir, int bandId) {
    auto stem = albumDir.path().stem().string();
    auto yearAndName = split_at_first_dash(stem);
    auto year = yearAndName.first;
    auto name = yearAndName.second;

    int albumId = 0;
    if (year) {
        albumId = db->add_album(albumDir.path().string(), name, bandId, *year);
    } else {
        albumId = db->add_album(albumDir.path().string(), name, bandId);
    }

    for (auto const& dir_entry : std::filesystem::directory_iterator{albumDir.path()}) {
        if (is_song_file(dir_entry)) {
            process_album_song_file(db, dir_entry, bandId, albumId, year);
        }
    }
}

void process_band_dir(WritableMusicDatabase* db, const std::filesystem::directory_entry& bandDir) {
    auto bandId = db->add_band(bandDir.path().string(), bandDir.path().stem().string());
    // TODO: process metadata file
    for (auto const& dir_entry : std::filesystem::directory_iterator{bandDir.path()}) {
        if (is_album_dir(dir_entry)) {
            process_album_dir(db, dir_entry, bandId);
        } else if (is_song_file(dir_entry)) {
            process_loose_song_file(db, dir_entry, bandId);
        }
    }
}


void scan_mcotp(WritableMusicDatabase* db) {
    for (auto const& dir_entry : std::filesystem::directory_iterator{MCOTP_ROOT}) {
        if (is_band_dir(dir_entry)) {
            process_band_dir(db, dir_entry);
        }
    }
}
