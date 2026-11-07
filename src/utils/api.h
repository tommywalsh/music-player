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


// Mainly for debugging. Call this to get a handle to a stream that will write to a log file.
std::ofstream& log();


/**
 * This class is a simple string object that supports any Unicode string.
 *
 * The goal is to use this class for virtually all strings in the app. When we take in text data from a 3rd-party API,
 * we immediately convert to UnicodeString. Likewise, when we pass text out, we want until the last moment to convert
 * from this class.
 *
 * We don't do a ton of string processing in this app. Usually we're just passing string from one place to another.
 * So, this class isn't designed to be particularly easy to work with, nor has much thought been put into efficiency
 * of text modfication.
 *
 * This class intentionally does not provide "helpful" implicit conversions to/from other C++ string types, such as
 * std::string or char*, etc. This is because it wants to force the programmer to keep a clear distinction between
 * three concepts that are often confused/comingled, but are actually three TOTALLY DIFFERENT THINGS:
 *    - The bytes used to represent the string in memory or storage (sometimes called "characters")
 *    - The Unicode codepoints that comprise the string (sometimes called "characters")
 *    - The visible text units used to display the string (sometimes called "characters")
 *
 * So, for example, this class does not have a "length()" method. That's because "length" is ambiguous. Do you want to
 * know the number of bytes? Or the number of codepoints? Or how many visible text items? This class forces you to
 * explicitly choose one.
 *
 * The internal representation of the string is purposefully hidden behind a private implementation. These details
 * should not matter to users of the class.
 *
 * If/when we need to do any text processing on these strings in the future (e.g. searching, capatilization, etc.),
 * helper methods should be added to this class. (We shouldn't, for example, convert to a std::string, then do an
 * operation, then convert back).
 */
class UnicodeStringImpl;
class UnicodeString {
    std::unique_ptr<UnicodeStringImpl> impl;
    public:
        // Note: the most common way to create a UnicodeString is with a literal (see operator"" below)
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

        // Returns first N codepoints of the string
        UnicodeString codepoint_prefix(std::size_t length) const;
        bool starts_with(const UnicodeString& prefix) const;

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


/*
 * A simple data structure holding an integer ID, and a text representation
 * This is meant to hold values for different types of data, such as a Band or an Album
 */
struct PropValue {
    int id;
    UnicodeString text;
    PropValue() = default;
    PropValue(int id, const UnicodeString& text): id(id), text(text) {}
};
