#include "SongProvider.h"
#include "utils/utils.h"

#include <map>
#include <string>
#include <vector>
#include <filesystem>
#include <random>
#include <optional>

class DumbProvider: public SongProvider {
        const std::vector<std::string> songURIs = {
            "file:///net/vault.local/storage/media/music/mcotp/Linda Lindas/2026 - Gotta Get Out/08 - Break.mp3",
            "file:///net/vault.local/storage/media/music/mcotp/Linda Lindas/2026 - Gotta Get Out/01 - Gotta Get Out.mp3"
        };
        std::size_t index = 0;
    public:
        SongInfo current_song();
        void advance();
};

SongInfo DumbProvider::current_song() {
    SongInfo s;
    s.uri = songURIs[index];
    return s;
}

void DumbProvider::advance() {
    // For now, implement repeating. Eventually, we want to:
    //   - Have SongProvider report when it is "spent"
    //   - Have a way to auto-replace a spent SongProvider
    index = (index + 1) % songURIs.size();
}

struct FileItem {
    std::string name;
    std::filesystem::path path;
    FileItem(const std::filesystem::path& path): path(path), name(path.filename().string()) {}
    FileItem(const std::filesystem::path& path, const std::string& name): path(path), name(name) {}
};


namespace {
    std::random_device rd;  // a seed source for the random number engine
    std::mt19937 gen(rd());
}

struct Song : public FileItem {
    Song(const std::filesystem::path& songPath): FileItem(songPath) {}
    Song(const std::filesystem::path& songPath, std::string name): FileItem(songPath, name) {}

    std::string get_uri() {
        return path.string();
    }
};

struct Album : public FileItem {
    std::optional<std::string> year; // should this be a year-specific datatype?
    Album(const std::filesystem::path& albumRoot): FileItem(albumRoot), year(year) {}
    Album(const std::filesystem::path& albumRoot, std::string name, std::string year): FileItem(albumRoot, name), year(year) {}
    std::vector<Song> get_songs() {
        std::vector<Song> songs;
        for (auto const& dir_entry : std::filesystem::directory_iterator{path}) {
            if (dir_entry.is_regular_file()) {
                auto filename = dir_entry.path().stem().string();
                if (!filename.empty() && filename[0] != '[') {
                    songs.push_back(Song(dir_entry.path(), filename));
                }
            }
        }
        return songs;
    }

    std::optional<Song> get_random_song() {
        auto songs = get_songs();
        if (songs.empty()) return std::optional<Song>();
        std::uniform_int_distribution<size_t> indexer{0, songs.size()};
        return songs[indexer(gen)];
    }
};

struct Band : public FileItem {
    std::vector<Album> get_albums() {
        std::vector<Album> albums;
        for (auto const& dir_entry : std::filesystem::directory_iterator{path}) {
            if (dir_entry.is_directory()) {
                auto filename = dir_entry.path().filename().string();
                if (!filename.empty() && filename[0] != '[') {
                    auto dashIx = filename.find("-");
                    if (dashIx != std::string::npos) {
                        auto firstSpace = filename.find(" ");
                        auto year = filename.substr(0, firstSpace);
                        auto aName = filename.substr(dashIx + 1, std::string::npos);
                        albums.push_back(Album(dir_entry.path(), aName, year));
                    } else {
                        albums.push_back(Album(dir_entry.path()));
                    }
                    log() << "    Found album " << dir_entry.path().filename() << "\n";
                }
            }
        }
        return albums;
    }

    std::optional<Album> get_random_album() {
        auto albums = get_albums();
        if (albums.empty()) return std::optional<Album>();
        std::uniform_int_distribution<size_t> indexer{0, albums.size()-1};
        return albums[indexer(gen)];
    }

    Band(const std::filesystem::path& bandRoot): FileItem(bandRoot) {}

};

std::vector<Band> parse_mcotp(const std::filesystem::path& mcotpRoot) {
    std::vector<Band> allBands;
    for (auto const& dir_entry : std::filesystem::directory_iterator{mcotpRoot}) {
        if (dir_entry.is_directory()) {
            auto filename = dir_entry.path().filename().string();
            if (!filename.empty() && filename[0] != '[') {
                allBands.push_back(Band(dir_entry.path()));
                log() << "Found dir " << dir_entry.path().filename() << "\n";
            }
        }
    }
    return allBands;
}

std::optional<Band> get_random_band(const std::vector<Band>& allBands) {
    if (allBands.empty()) return std::optional<Band>();
    std::uniform_int_distribution<size_t> indexer{0, allBands.size()};
    return allBands[indexer(gen)];
}


std::optional<SongInfo> try_get_random_song(const std::vector<Band>& allBands) {
    SongInfo s;
    auto maybeBand = get_random_band(allBands);
    if (maybeBand) {
        s.bandName = maybeBand->name;
        auto maybeAlbum = maybeBand->get_random_album();
        if (maybeAlbum) {
            AlbumSongInfo a;
            a.albumName = maybeAlbum->name;
            s.albumInfo = a;
            auto maybeSong = maybeAlbum->get_random_song();
            if (maybeSong) {
                s.name = maybeSong->name;
                s.uri = "file://" + maybeSong->path.string();
                return s;
            }
        }
    }
    return std::optional<SongInfo>();
}

SongInfo get_random_song(const std::vector<Band>& allBands) {
    while(true) {
        auto maybeSong = try_get_random_song(allBands);
        if (maybeSong) {
            return *maybeSong;
        }
    }
}

class DumbShuffleProvider: public SongProvider {
    const std::vector<Band> bands = parse_mcotp("/net/vault.local/storage/media/music/mcotp");
    SongInfo currentSong = get_random_song(bands);
    public:
        virtual SongInfo current_song() {
            return currentSong;
        }
        virtual void advance() {
            currentSong = get_random_song(bands);
        }

};


class ProviderRepository {
    private:
        std::map<SongProviderType, std::shared_ptr<SongProvider>> typeToProvider;
    public:
        ProviderRepository() {
            typeToProvider[DUMB] = std::make_shared<DumbProvider>();
            typeToProvider[SHUFFLE] = std::make_shared<DumbShuffleProvider>();
        }
        std::shared_ptr<SongProvider> get_provider(SongProviderType type) {
            return typeToProvider[type];
        }
};

namespace {
    ProviderRepository globalProviderRepo;
}

std::shared_ptr<SongProvider> lookup_song_provider(SongProviderType type) {
    parse_mcotp(std::filesystem::path("/net/vault.local/storage/media/music/mcotp"));
    return globalProviderRepo.get_provider(type);
}
