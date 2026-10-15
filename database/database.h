#include <memory>

class MusicDatabase;

class MusicCollection {
    std::shared_ptr<MusicDatabase> db = nullptr;

    public:
        MusicCollection();

        /*
         * These two initialization-related methods are NOT thread-safe. They are meant to be run before any other
         * threads have the opportunity to interact with the collection.  For example:
         *
         * if (!myCollection.is_initialized() {
         *   myCollection.initialize();
         *   assert(myCollection.is_initialized());
         * }
         * start_other_threads();
         *
         */
        bool is_initialized();
        void initialize();
};
