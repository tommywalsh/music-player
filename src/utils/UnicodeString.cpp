#include "utils.h"

#include <cstdint>
#include <cwchar>

class UnicodeStringImpl {
    public:
        // We store our text as a "string" of Unicode codepoint numbers.
        std::basic_string<uint32_t> codepoints;
};



/*
 * Utility functions for decoding text from bytes
 */
namespace decode {

size_t get_byte_count_from_leading_utf8_byte(unsigned char leadingByte) {
    // The first few bits of the first byte gives the number of bytes used for a UTF8-encoded codepoint.
    if (leadingByte < 0b10000000) {
        return 1;
    } else if (leadingByte < 0b11100000) {
        return 2;
    } else if (leadingByte < 0b11110000) {
        return 3;
    } else {
        return 4;
    }
}

// Pulls the semantically-significant bits from the first byte of a UTF8-encoded codepoint.
uint8_t get_utf8_leading_bits(unsigned char leadingByte, size_t bytesInChar) {
    auto shift = 7 - bytesInChar;
    auto mask = 0xff >> shift;
    return leadingByte & mask;
}

// Pulls the semantically-significant bits from a not-first byte of a UTF8-encoded codepoint.
uint8_t get_utf8_trailing_bits(unsigned char trailingByte) {
    return trailingByte & 0x3f;
}


// This template works for bytestrings using `char*` `signed char*` and `unsigned char*`
// It will extract the Unicode codepoints from the given UTF8-encoded bytestring
template <typename CharType>
void codepoints_from_utf8_char_ptr(std::basic_string<uint32_t>& encodedStr, CharType* bytes) {
    const CharType* nextCodepoint = bytes;
    while (*nextCodepoint != '\0') {
        auto firstByte = *nextCodepoint;
        auto numBytes = get_byte_count_from_leading_utf8_byte(firstByte);
        if (numBytes == 1) {
            // 1-byte chars are stored as-is
            char codepoint = *(reinterpret_cast<char*>(&firstByte));
            encodedStr.push_back(codepoint);
            ++nextCodepoint;
        } else {
            // Otherwise, we have to pull out certain bits
            uint32_t bitsSoFar = get_utf8_leading_bits(*nextCodepoint, numBytes);
            ++nextCodepoint;
            if (*nextCodepoint == '\0') return; // malformed UTF8!
            bitsSoFar <<= 6;
            bitsSoFar |= get_utf8_trailing_bits(*nextCodepoint);
            ++nextCodepoint;
            if (numBytes > 2) {
                if (*nextCodepoint == '\0') return; // malformed UTF8!
                bitsSoFar <<= 6;
                bitsSoFar |= get_utf8_trailing_bits(*nextCodepoint);
                ++nextCodepoint;
                if (numBytes == 4) {
                    if (*nextCodepoint == '\0') return; // malformed UTF8!
                    bitsSoFar <<= 6;
                    bitsSoFar |= get_utf8_trailing_bits(*nextCodepoint);
                    ++nextCodepoint;
                }
            }
            encodedStr.push_back(bitsSoFar);
        }
    }
}

} // namespace decode



/*
 * Utility functions for encoding text as bytes
 */
namespace encode {
    void encode_utf8_single_byte_codepoint(std::string& str, uint32_t codepoint) {
        // Single-byte codepoints are stored as-is for UTF-8.
        uint8_t byte = codepoint;
        str.push_back(byte);
    }

    void encode_utf8_multibyte_codepoint(std::string& str, uint32_t codepoint) {
        uint32_t bits = codepoint;
        uint8_t leadingByte;
        uint8_t trailingBytes[3];

        // Different codepoints use different numbers of bytes, based on the minimum number of bits needed to store
        // the codepoint number: 2 bytes for 11 bits or less, 3 bytes for 16 bits, 4 bytes for the rest.
        std::size_t num_trailers = (codepoint < 0x800) ? 1 : ( (codepoint < 0x10000) ? 2 : 3);

        // Working backwards, we store six bits into each trailing byte, and add a two-bit header.
        const uint32_t SIX_BITS = 0x3f;
        const uint8_t TRAILING_HEADER = 0x80;
        trailingBytes[2] = (bits & SIX_BITS) | TRAILING_HEADER;
        bits >>= 6;
        if (num_trailers > 1) {
            trailingBytes[1] = (bits & SIX_BITS) | TRAILING_HEADER;
            bits >>= 6;
            if (num_trailers > 2) {
                trailingBytes[0] = (bits & SIX_BITS) | TRAILING_HEADER;
                bits >>= 6;
            }
        }

        // The leading byte has a prefix that depends on the number of bytes, plus then space for
        // three to five additional bits used for the codepoint.
        auto numLeadingOnes = num_trailers + 1;
        auto shiftAmount = 8 - numLeadingOnes;
        auto header = 0xff << shiftAmount;
        leadingByte = bits | header;

        // Finally, we serialize our bytes to the provided std::string
        str.push_back(leadingByte);
        if (num_trailers > 1) {
            if (num_trailers > 2) {
                str.push_back(trailingBytes[0]);
            }
            str.push_back(trailingBytes[1]);
        }
        str.push_back(trailingBytes[2]);
    }

    void encode_single_codepoint_as_utf8(std::string& str, uint32_t codepoint) {
        if (codepoint <= 0x80) {
            encode_utf8_single_byte_codepoint(str, codepoint);
        } else {
            encode_utf8_multibyte_codepoint(str, codepoint);
        }
    }
} // namespace encode

UnicodeString::UnicodeString(): impl(std::make_unique<UnicodeStringImpl>()) {}

std::string UnicodeString::to_utf8_string() const {
    std::string result;
    for (auto codepoint: impl->codepoints) {
        encode::encode_single_codepoint_as_utf8(result, codepoint);
    }
    return result;
}

std::size_t UnicodeString::byte_length() const {
    return to_utf8_string().length();
}

std::size_t UnicodeString::codepoint_length() const {
    return impl->codepoints.length();
}

std::size_t UnicodeString::glyph_length() const {
    std::basic_string<wchar_t> wcstr;
    for (auto cp : impl->codepoints) {
        wchar_t wcp = cp;
        wcstr.push_back(wcp);
    }

    // wcswidth gives the number of "columns" needed to display the text.
    auto w = wcswidth(wcstr.c_str(), impl->codepoints.length());
    return w;
}

std::vector<UnicodeString> UnicodeString::split_on_codepoint(uint32_t codepoint) {
    std::vector<UnicodeString> allStrings;
    UnicodeString thisString;
    for (auto other : impl->codepoints) {
        if (codepoint == other) {
            allStrings.push_back(thisString);
            thisString = UnicodeString();
        } else {
            thisString.impl->codepoints.push_back(other);
        }
    }
    allStrings.push_back(thisString);
    return allStrings;
}

UnicodeString UnicodeString::codepoint_prefix(std::size_t length) const {
    UnicodeString prefix;
    prefix.impl->codepoints = impl->codepoints.substr(0, length);
    return prefix;
}

bool UnicodeString::starts_with(const UnicodeString& prefix) const {
    return impl->codepoints.starts_with(prefix.impl->codepoints);
}



UnicodeString UnicodeString::from_utf8_uchar(const unsigned char* bytes) {
    UnicodeString str;
    decode::codepoints_from_utf8_char_ptr(str.impl->codepoints, bytes);
    return str;
}

UnicodeString UnicodeString::from_utf8_char(const char* bytes) {
    UnicodeString str;
    decode::codepoints_from_utf8_char_ptr(str.impl->codepoints, bytes);
    return str;
}

UnicodeString UnicodeString::from_utf8_string(const std::string& utf8String) {
    return from_utf8_char(utf8String.c_str());
}


UnicodeString::UnicodeString(const UnicodeString& other) : impl(std::make_unique<UnicodeStringImpl>()) {
    impl->codepoints = other.impl->codepoints;
}

UnicodeString::UnicodeString(UnicodeString&& other) {
    impl = std::move(other.impl);
}


UnicodeString& UnicodeString::operator =(const UnicodeString& other) {
    impl->codepoints = other.impl->codepoints;
    return *this;
}

UnicodeString& UnicodeString::operator=(UnicodeString&& other) {
    impl = std::move(other.impl);
    return *this;
}

bool UnicodeString::operator == (const UnicodeString& other) const {
    return impl->codepoints == other.impl->codepoints;
}

bool UnicodeString::operator < (const UnicodeString& other) const {
    return impl->codepoints < other.impl->codepoints;
}


UnicodeString::~UnicodeString() {}


void UnicodeString::operator += (const UnicodeString& other) {
    impl->codepoints.append(other.impl->codepoints);
}

UnicodeString operator + (UnicodeString lhs, const UnicodeString& rhs) {
    lhs += rhs;
    return lhs;
}

UnicodeString operator ""_us(const char* bytes, std::size_t) {
    return UnicodeString::from_utf8_char(bytes);
}
