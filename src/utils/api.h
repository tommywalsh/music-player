#pragma once

#include <any>
#include <experimental/propagate_const>
#include <memory>
#include <mutex>
#include <fstream>
#include <vector>
#include <optional>
#include <string>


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
 * Also, this class has no implicit conversions from std::string or char*, etc. Rather, you have to explicitly declare
 * what you are converting from, e.g by calling "from_utf8_string()". Hopefully this will cause you to take a second
 * to confirm that you, in fact, are aware of what exactly you are converting from.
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
        UnicodeString(UnicodeString&& other);

        UnicodeString& operator=(const UnicodeString& other);
        UnicodeString& operator=(UnicodeString&& other);

        ~UnicodeString();
        static UnicodeString from_utf8_uchar(const unsigned char* bytes);
        static UnicodeString from_utf8_char(const char* bytes);
        static UnicodeString from_utf8_string(const std::string& utf8String);
        std::string to_utf8_string() const;
        std::size_t byte_length() const;
        std::size_t codepoint_length() const;
        std::size_t glyph_length() const;

        std::vector<UnicodeString> split_on_codepoint(uint32_t codepoint);

        bool operator == (const UnicodeString& other) const;
        bool operator < (const UnicodeString& other) const;

        void operator += (const UnicodeString& other);
        friend UnicodeString operator + (UnicodeString lhs, const UnicodeString& rhs);
};

/*
 * C++ has a complex and arcane scheme for what characters are allowed in which situations, and how they may or
 * may not be encoded. As of C++ 23, FINALLY, UTF-8 source files are guaranteed to be supported, and in such files
 * a literal string will automatically be compiled as UTF-8 bytes.
 *
 * And, that means, we can have UnicodeString literals using syntax like:
 * "n → ∞"_us
 *
 * This code assumes the compiler supports UTF-8 source files, although we don't currently assume full C++23 support.
 */
UnicodeString operator ""_us(const char*, std::size_t);


struct PropValue {
    int id;
    UnicodeString text;
    PropValue() = default;
    PropValue(int id, const UnicodeString& text): id(id), text(text) {}
};
