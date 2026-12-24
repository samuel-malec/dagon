#include <format>
#include <stdexcept>

#include "lexer.hpp"

namespace qthu::js2ct {
    void lexer::next() {
        drop_blanks();
        if (empty())
            return;

        // single line comment
        if (try_drop("//")) {
            do {
                ptr = sv.find('\n', ptr);
                if (ptr == sv.npos)
                    throw std::runtime_error("no newline after single-line comment");
                ++ptr;
            } while (ptr > 1 && sv[ptr - 2] == '\\' ||
                     ptr > 2 && sv.substr(ptr - 3, 2) == "\\\r");
            return;
        }

        // multi-line comment
        if (try_drop("/*")) {
            ptr = sv.find("*/");
            if (ptr == sv.npos)
                throw std::runtime_error("unterminated multi-line comment");
            ptr += 2;
            return;
        }

        // string literal; the escapes are translated in hir2linear, once the text is copied out of the source
        if (sv[0] == '"') {
            int end = 1;
            while (end < sv.size() && sv[end] != '"') {
                if (sv[end] == '\\') {
                    ++end;
                    // a .ct string cannot contain a quote, so \" has no translation
                    if (end >= sv.size() || std::string_view("ntr\\'").find(sv[end]) == sv_t::npos)
                        throw std::runtime_error(std::format(
                            "unsupported escape sequence in string literal at file: '{}', Ln {}, Col {}",
                            loc.doc->name, loc.line, loc.col));
                }
                ++end;
            }

            if (end >= sv.size())
                throw std::runtime_error(std::format(
                    "unterminated string literal at file: '{}', Ln {}, Col {}",
                    loc.doc->name, loc.line, loc.col));

            out.push(token{loc, sv.substr(1, end - 1), cat::str});
            ptr = end + 1;
            return;
        }

        // keyword
        auto word = shift_word();
        if (keywords.contains(word)) {
            push(cat::keyword);
            return;
        }

        // identifier
        if (!word.empty()) {
            push(cat::ident);
            return;
        }

        // punctuation
        for (int l: {3, 2, 1}) {
            if (sv.size() < l)
                continue;

            auto s = sv.substr(0, l);
            if (punct.contains(s)) {
                ptr += l;
                push(cat::punct);
                return;
            }
        }

        // number
        if (try_number()) {
            push(cat::number);
            return;
        }

        throw std::runtime_error(std::format("unexpected input at file: '{}', Ln {}, Col {}",
                                             loc.doc->name, loc.line, loc.col));
    }
}
