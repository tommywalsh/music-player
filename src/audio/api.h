#pragma once

#include "collection.h"

#include <experimental/propagate_const>
#include <memory>
#include <string>
#include <optional>
#include <any>

enum MajorMode {
    NONE,
    FULL,
    BAND,
    ALBUM,
    YEAR,
    SONG,
    LOCATION
};

enum MinorMode {
    SHUFFLE,
    SEQUENTIAL
};

struct ProviderRequest {
    MajorMode major;
    std::optional<int> id;
    ProviderRequest(MajorMode major) : major(major) {}
    ProviderRequest(MajorMode major, int id) : major(major), id(id) {}
};

struct PlayMode {
    MajorMode major;
    MinorMode minor;
    std::any info;
    bool canChangeMinor;
    PlayMode(MajorMode major = FULL, MinorMode minor = SHUFFLE, bool canChangeMinor = false): major(major), minor(minor), canChangeMinor(canChangeMinor) {}
    PlayMode(MajorMode major, MinorMode minor, bool canChangeMinor, const std::any& info): major(major), minor(minor), canChangeMinor(canChangeMinor), info(info) {}
};

struct AudioStatus {
    SongInfo songInfo;
    bool isPlaying = false;
    PlayMode playMode;
};


class AudioListener {
  public:
    virtual void on_song_change(const SongInfo& songInfo) = 0;
    virtual void on_mode_change(PlayMode mode) = 0;
    virtual void on_play_state_change(bool isPlaying) = 0;
};



class AudioController {
    public:
        struct Impl;

    private:
        std::shared_ptr<Impl> impl;

    public:
        // API that may be safely called from other threads
        class API {
            public:
                virtual void switch_provider(ProviderRequest prov) = 0;
                virtual void change_minor_mode(MinorMode) = 0;

                virtual void end_main_loop() = 0;
                virtual void toggle_play_pause() = 0;
                virtual void next_song() = 0;

                virtual AudioStatus get_status() = 0;

                virtual void register_announcer(std::shared_ptr<AudioListener> announcer) = 0;
                virtual void unregister_announcer(std::shared_ptr<AudioListener> announcer) = 0;

        };

        // Object which can be used to access the threadsafe API. New object is created on each call.
        std::shared_ptr<API> get_api();

        AudioController();
        ~AudioController();

        // Must be called on its own thread
        void main_loop(MusicCollection& collection);

};
