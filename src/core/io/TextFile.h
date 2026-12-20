#pragma once
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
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

class Reader {
public:
    explicit Reader(std::istream& input) : input_(input) {}
    int line = 0;

    Fields next(bool required = true) {
        std::string text;
        while (std::getline(input_, text)) {
            ++line;
            if (line == 1 && text.compare(0, 3, "\xef\xbb\xbf") == 0) text.erase(0, 3);
            if (text.find('\0') != std::string::npos) throw std::runtime_error("Unexpected NUL byte");
            std::istringstream row(text);
            Fields fields;
            while (row >> std::ws && !row.eof() && row.peek() != '#') {
                std::string field;
                if (!(row >> std::quoted(field))) throw std::runtime_error("Invalid quoted value");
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
