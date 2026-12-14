#include "outland/input/Prompts.hpp"
#include <cctype>
#include <cstring>

namespace outland::input::prompts {
namespace {
std::string label_ = "USE";
bool word_char(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }
}

void set_use_label(std::string label) { label_ = std::move(label); }
const std::string& use_label() { return label_; }

std::string with_keys(std::string_view text, std::string_view label) {
    if (label == "USE") return std::string(text);
    std::string out;
    out.reserve(text.size() + 8);
    std::size_t i = 0;
    // A prompt written for the keyboard's default key: "E - Talk".
    if (text.starts_with("E - ")) {out += label; out += " - "; i = 4;}
    while (i < text.size()) {
        const bool start = i == 0 || !word_char(text[i - 1]);
        if (start && text.substr(i).starts_with("E / USE") && (i + 7 >= text.size() || !word_char(text[i + 7]))) {
            out += label; i += 7; continue;
        }
        if (start && text.substr(i).starts_with("USE") && (i + 3 >= text.size() || !word_char(text[i + 3]))) {
            out += label; i += 3; continue;
        }
        out += text[i++];
    }
    return out;
}

const char* with_keys(const char* text) {
    if (!text || label_ == "USE") return text;
    if (!std::strstr(text, "USE") && std::strncmp(text, "E - ", 4) != 0) return text;
    static std::string buffer;
    buffer = with_keys(std::string_view(text), label_);
    return buffer.c_str();
}

} // namespace outland::input::prompts
