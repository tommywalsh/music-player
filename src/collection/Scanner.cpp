#include "MusicDatabase.h"

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <set>
#include <json.hpp>

using json = nlohmann::json;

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

    auto albumId = db->add_album(albumDir.path().string(), name, bandId, year);

    for (auto const& dir_entry : std::filesystem::directory_iterator{albumDir.path()}) {
        if (is_song_file(dir_entry)) {
            process_album_song_file(db, dir_entry, bandId, albumId, year);
        }
    }
}

std::optional<json> read_metadata(const std::filesystem::path& parentDir) {
    auto filePath = parentDir / "metadata.json";
    if (std::filesystem::is_regular_file(filePath)) {
        std::ifstream file{filePath};
        json jsonData = json::parse(file);
        return jsonData;
    }
    return std::optional<json>();
}

void process_band_location(WritableMusicDatabase* db, int bandId, const std::string& locationSpec) {
    // Look up full spec -> if exists, add band then return
    // Break up spec into parts
    // Look for most-specific part that does exist
    // If none exists, then add all from top
    // If so, then add any non-existing ones
    auto fullLocation = UnicodeString::from_utf8_string(locationSpec);
    auto parts = fullLocation.split_on_codepoint('/');
    std::optional<int> parentId;
    for (auto part : parts) {
        auto maybeId = db->get_location_id(part.to_utf8_string(), parentId);
        if (!maybeId) {
            maybeId = db->add_location(part.to_utf8_string(), parentId);
            log() << "Adding location " << *maybeId << ": " << part.to_utf8_string()  << "\n";
        } else {
            log() << "Location " << *maybeId << " already in DB: " << part.to_utf8_string() << "\n";
        }
        assert(maybeId);
        db->add_band_location(bandId, *maybeId);
        parentId = maybeId;
    }
}

void process_band_dir(WritableMusicDatabase* db, const std::filesystem::directory_entry& bandDir) {

    auto bandName = bandDir.path().stem().string();

    // Proactively read metadata file (if it exits) first, because it might affect the band's row in the DB table.
    auto maybeMetadata = read_metadata(bandDir.path());
    if (maybeMetadata) {
        auto metadata = *maybeMetadata;
        if (metadata.contains("name")) {
            bandName = metadata["name"];
        }
    } else {
        db->add_warning(bandDir.path().string(), "No metadata file");
    }

    auto bandId = db->add_band(bandDir.path().string(), bandName, bandDir.path().stem().string());

    if (maybeMetadata) {
        auto metadata = *maybeMetadata;
        if (metadata.contains("location")) {
            auto locationSpec = metadata["location"];
            if (locationSpec.type() == json::value_t::string) {
                process_band_location(db, bandId, locationSpec);
            } else {
                assert (locationSpec.type() == json::value_t::array);
                for (auto location : locationSpec) {
                    process_band_location(db, bandId, location);
                }
            }
        } else {
            db->add_warning(bandDir.path().string(), "No location provided");
        }
    }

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
