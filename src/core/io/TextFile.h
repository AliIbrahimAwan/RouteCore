#pragma once
#include <chrono>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace textfile {
namespace fs = std::filesystem;
using Fields = std::vector<std::string>;

template <typename T>
T number(const std::string& token, const char* field) {
    std::istringstream input(token);
    input.imbue(std::locale::classic());
    T value;
    if (!(input >> value) || !input.eof() || !std::isfinite(value))
        throw std::runtime_error(std::string("Invalid ") + field + ": " + token);
    return value;
}

// Reject malformed bytes before Qt can replace them and collapse distinct names.
inline bool validText(std::string_view text) {
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char lead = text[i++];
        if (lead < 0x80) {
            if (lead < 0x20 && lead != '\t') return false;
            continue;
        }
        if (lead < 0xc2 || lead > 0xf4) return false;
        const int extra = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        if (text.size() - i < static_cast<std::size_t>(extra)) return false;
        // Exclude overlong encodings, UTF-16 surrogates and values above U+10FFFF.
        const unsigned char second = text[i];
        if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second > 0x9f) ||
            (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second > 0x8f)) return false;
        for (int j = 0; j < extra; ++j)
            if ((text[i++] & 0xc0) != 0x80) return false;
    }
    return true;
}

class Reader {
public:
    explicit Reader(std::istream& input) : input_(input) {}
    int line = 0;

    Fields next(bool required = true) {
        std::string text;
        while (std::getline(input_, text)) {
            ++line;
            if (line == 1 && text.compare(0, 3, "\xef\xbb\xbf") == 0) text.erase(0, 3);
            if (!text.empty() && text.back() == '\r') text.pop_back();
            if (!validText(text)) throw std::runtime_error("Invalid UTF-8 or control character");
            std::istringstream row(text);
            Fields fields;
            while (row >> std::ws && !row.eof() && row.peek() != '#') {
                std::string field;
                if (!(row >> std::quoted(field))) throw std::runtime_error("Invalid quoted value");
                const int separator = row.peek();
                if (separator != std::char_traits<char>::eof() && separator != '#' &&
                    !std::isspace(separator))
                    throw std::runtime_error("Missing space after quoted field");
                if (field.compare(0, 3, "\xef\xbb\xbf") == 0)
                    throw std::runtime_error("Unexpected byte order mark");
                fields.push_back(field);
            }
            if (!fields.empty()) return fields;
        }
        if (input_.bad()) throw std::runtime_error("Unable to read file");
        if (required) {
            ++line;
            throw std::runtime_error("Unexpected end of file");
        }
        return {};
    }

private:
    std::istream& input_;
};

template<class Write, class Validate>
bool replaceFile(const std::string& path, std::string& error, Write write, Validate validate) {
    error.clear();
    const auto target = fs::u8path(path);
    if (target.filename().empty()) {
        error = "Missing filename";
        return false;
    }
    // Stage on the destination volume. A failed write or rename leaves the old file intact.
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto staging = target.parent_path() / (".router-" + std::to_string(nonce));
    std::error_code ec;
    if (!fs::create_directory(staging, ec)) {
        error = "Cannot create temporary file in destination folder";
        return false;
    }
    const auto temp = staging / "output.txt";
    std::ofstream out(temp);
    if (out) write(out);
    out.close();
    if (!out) error = "Could not write file";
    if (out && validate(temp.u8string())) {
        fs::rename(temp, target, ec);
        if (ec) error = "Cannot replace destination: " + ec.message();
    }
    fs::remove(temp, ec);
    fs::remove(staging, ec);
    return error.empty();
}
} // namespace textfile
