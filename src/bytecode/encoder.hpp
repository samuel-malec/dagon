#pragma once

#include <bit>
#include <cstdint>
#include <vector>
#include <string>

#include "../common/utf8.hpp"

namespace qthu::bc {
    using bytes = std::vector<uint8_t>;

    inline void encode_u8(bytes &buf, uint8_t val) {
        buf.push_back(val);
    }

    inline void encode_i8(bytes &buf, int8_t val) {
        buf.push_back(static_cast<uint8_t>(val));
    }

    template<typename T>
    void encode_int_le(bytes &buf, T value, int width) {
        auto u = static_cast<std::make_unsigned_t<T>>(value);
        for (int i = 0; i < width; i++)
            buf.push_back(static_cast<uint8_t>((u >> (i * 8)) & 0xFF));
    }

    inline void encode_u16(bytes &buf, uint16_t val) {
        encode_int_le(buf, val, 2);
    }

    inline void encode_i16(bytes &buf, int16_t val) {
        encode_int_le(buf, val, 2);
    }

    inline void encode_u32(bytes &buf, uint32_t val) {
        encode_int_le(buf, val, 4);
    }

    inline void encode_i32(bytes &buf, int32_t val) {
        encode_int_le(buf, val, 4);
    }

    inline void encode_f64(bytes &buf, double val) {
        encode_int_le(buf, std::bit_cast<uint64_t>(val), 8);
    }

    inline void encode_leb128_u(bytes &buf, uint32_t val) {
        do {
            uint8_t byte = val & 0x7f;
            val >>= 7;
            if (val != 0)
                byte |= 0x80;
            buf.push_back(byte);
        } while (val != 0);
    }

    inline void encode_leb128_i(bytes &buf, int32_t val) {
        bool more = true;
        while (more) {
            uint8_t byte = val & 0x7f;
            val >>= 7;
            if ((val == 0 && (byte & 0x40) == 0) || (val == -1 && (byte & 0x40) != 0))
                more = false;
            else
                byte |= 0x80;
            buf.push_back(byte);
        }
    }

    inline void encode_atom(bytes &buf, uint32_t atom_index) {
        encode_leb128_u(buf, atom_index << 1);
    }

    // QuickJS stores a string as Latin-1 if every character fits in a byte, and as UTF-16 otherwise;
    // the lowest bit of the length says which. `str` is UTF-8.
    inline void encode_string(bytes &buf, const std::string &str) {
        std::u16string units;
        bool wide = false;

        for (std::string_view rest = str; !rest.empty();) {
            auto [ch, next] = decode_utf8(rest, false);
            rest = next;
            wide |= ch > 0xFF;
            if (ch > 0xFFFF) {
                units.push_back(static_cast<char16_t>(0xD800 + ((ch - 0x10000) >> 10)));
                units.push_back(static_cast<char16_t>(0xDC00 + ((ch - 0x10000) & 0x3FF)));
            } else
                units.push_back(static_cast<char16_t>(ch));
        }

        encode_leb128_u(buf, static_cast<uint32_t>(units.size() << 1 | wide));
        for (char16_t u: units)
            if (wide)
                encode_u16(buf, u);
            else
                encode_u8(buf, static_cast<uint8_t>(u));
    }
} // namespace qthu
