#pragma once
// A one-mesh .glb's corners, normals and texture places, read without a window (the models that
// tools/banka_build.py and tools/police-hq_build.py write: four corners to a panel).
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace outland::test {
struct GlbPanels { std::vector<float> at, normal, uv; };
inline GlbPanels glb_panels(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    const std::string data((std::istreambuf_iterator<char>(file)), {});
    if (data.size() < 20) return {};
    std::uint32_t json = 0;
    std::memcpy(&json, data.data() + 12, 4);
    const std::string head = data.substr(20, json);
    const auto number = [&](std::size_t from, const char* key) {
        const auto at = head.find(std::string("\"") + key + "\":", from);
        return at == std::string::npos ? 0UL : std::strtoul(head.c_str() + at + std::strlen(key) + 3, nullptr, 10);
    };
    const auto entry = [&](const char* list, std::size_t index) {
        int depth = 0;
        for (std::size_t k = head.find('[', head.find(std::string("\"") + list + "\"")) + 1, n = 0; k < head.size(); ++k) {
            if (head[k] == '{' && depth++ == 0) { if (n == index) return k; ++n; }
            if (head[k] == '}') --depth;
        }
        return std::string::npos;
    };
    const auto attributes = head.find("\"attributes\"");
    const auto floats = [&](const char* name, std::size_t each) {
        const auto a = entry("accessors", number(attributes, name)), v = entry("bufferViews", number(a, "bufferView"));
        std::vector<float> out(number(a, "count") * each);
        std::memcpy(out.data(), data.data() + 20 + json + 8 + number(v, "byteOffset"), out.size() * 4);
        return out;
    };
    return {floats("POSITION", 3), floats("NORMAL", 3), floats("TEXCOORD_0", 2)};
}
}
