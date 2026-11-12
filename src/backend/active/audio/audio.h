#pragma once

#include "common/common.h"

#include "collection/collection.h"

#include <memory>



/*
 * This is the main interface used by the application to handle the lifecycle of the audio system.
 *
 * See below for rules about which functions may be called from which threads.
 */
class AudioController {
    public:
        struct Impl;

    private:
        std::shared_ptr<Impl> impl;

    public:
        // API that may be safely called from other threads

        // Creates an object which can be used to access the threadsafe API.
        // This method may be called from any thread, and the object may be used on that thread, or any other thread.
        std::shared_ptr<AudioApi> get_api();

        // This object should only be created and destroyed from the application's main thread.
        AudioController(std::shared_ptr<MusicCollection> collection);
        ~AudioController();

        // This function must be called on a thread that is 100% reserved for the audio system.
        // The main thread will start a new "audio thread", on which this function is called.
        void main_loop();
        virtual void end_main_loop();
};
