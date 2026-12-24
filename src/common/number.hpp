#pragma once

#include <array>
#include <charconv>
#include <string>

namespace qthu {
    // Shortest decimal that reads back as the same double, never in exponent form: 1.5, 3000000000.
    inline std::string number_to_string(double value) {
        std::array<char, 512> buf{}; // the longest double in this form takes under 400 characters
        const auto res = std::to_chars(buf.data(), buf.data() + buf.size(), value, std::chars_format::fixed);
        return {buf.data(), res.ptr};
    }
}
