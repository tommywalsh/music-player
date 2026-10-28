#pragma once

#include <any>
#include <experimental/propagate_const>
#include <memory>
#include <mutex>
#include <fstream>
#include <vector>
#include <optional>
#include <string>


struct SongData {
    std::string uri;

    std::string bandName;
    std::string songName;

    std::optional<std::string> albumName;
    std::optional<std::string> albumTrackIndex;

    std::optional<std::string> year;

    SongData(const std::string uri, const std::string& band, const std::string& name, std::optional<std::string> album, std::optional<std::string> albumTrackIndex, std::optional<std::string> year):
        uri(uri), bandName(band), songName(name), albumName(album), albumTrackIndex(albumTrackIndex), year(year)
        {}
};


struct GenericMessage {
    int type;
    std::any payload;
    GenericMessage(int type): type(type) {}

    GenericMessage(int type, std::any payload): type(type), payload(payload) {}
};

/**
 * A very simple queue useful for passing messages from thread to thread
 */
class ConcurrentQueue {
    private:
        struct Impl;
        std::experimental::propagate_const<std::unique_ptr<Impl>> impl;
    public:
        ConcurrentQueue();
        ~ConcurrentQueue();

        void push(const GenericMessage& newVal);

        // Returns the next item on the queue, blocking if necessary until the queue is nonempty
        GenericMessage pop();

        // Pops if the queue is non-empty and is not currently being used. Otherwise does nothing
        bool try_pop(GenericMessage& newVal);
};


/**
 * A shared storage area with simple mutex-protected read/write operations
 */
template<typename StorageType>
class SharedStorage {
    private:
        std::mutex mutex;
        StorageType data;
    public:
        SharedStorage(StorageType initialValue): data(initialValue) {}
        StorageType read() {
            std::lock_guard lock{mutex};
            return data;
        }
        void write(const StorageType& newData) {
            std::lock_guard lock{mutex};
            data = newData;
        }
};

// Call this from any thread to cause the application to exit
void global_quit();

// Call this from main thread to wait for a quit request
void wait_for_global_quit();

std::ofstream& log();


/**
 * This class is a simple string object that supports any Unicode string.
 *
 * This class is not designed to be particularly efficient. We are not storing huge strings, nor are we doing lots of
 * string copies. Therefore, this class is likely "slow", but not in a way that will have any observable impact.
 *
 * Instead, this class is designed so that it's easier for the programmer to keep a clear distinction between three
 * concepts that are often confused/comingled, but are actually three TOTALLY DIFFERENT THINGS:
 *    - The bytes used to represent the string in memory or storage (sometimes called "characters")
 *    - The Unicode codepoints that comprise the string (sometimes called "characters")
 *    - The visible text units used to display the string (sometimes called "characters")
 *
 * So, for example, this class does not have a "length()" method. Instead, you must make a decision about whether you
 * care about the number of bytes, the number of codepoints, or the number of glyphs.
 *
 * The internal representation of the string is purposefully hidden behind a private implementation. These details
 * should not matter to users of the class.
 */
class UnicodeStringImpl;
class UnicodeString {
    std::unique_ptr<UnicodeStringImpl> impl;
    public:
        UnicodeString();
        UnicodeString(const UnicodeString& other);
        UnicodeString& operator=(const UnicodeString& other);
        ~UnicodeString();
        static UnicodeString from_uchar(const unsigned char* bytes);
        static UnicodeString from_char(const char* bytes);
        static UnicodeString from_utf8_string(const std::string& utf8String);
        std::string to_utf8_string() const;
        std::size_t byte_length() const;
        std::size_t codepoint_length() const;
        std::size_t glyph_length() const;

        std::vector<UnicodeString> split_on_codepoint(uint32_t codepoint);

        void operator += (const UnicodeString& other);
        friend UnicodeString operator + (UnicodeString lhs, const UnicodeString& rhs);
};

UnicodeString operator ""_us(const char*, std::size_t);
