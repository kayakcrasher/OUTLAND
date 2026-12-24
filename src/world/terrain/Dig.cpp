#include "outland/world/terrain/Dig.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace outland::world::terrain {
namespace {
struct Corner { std::array<float, 3> at, normal; std::array<float, 2> uv; std::array<float, 4> colour; };
using Shape = std::vector<Corner>;

Corner between(const Corner& a, const Corner& b, float t) {
    Corner c;
    const auto mix = [t](const auto& p, const auto& q, auto& out) { for (std::size_t i = 0; i < p.size(); ++i) out[i] = p[i] + (q[i] - p[i]) * t; };
    mix(a.at, b.at, c.at); mix(a.normal, b.normal, c.normal); mix(a.uv, b.uv, c.uv); mix(a.colour, b.colour, c.colour);
    return c;
}
// The part of a shape on one side of the line where coordinate `axis` is `line`.
Shape side(const Shape& shape, std::size_t axis, float line, bool above) {
    Shape out;
    const auto depth = [&](const Corner& c) { return above ? c.at[axis] - line : line - c.at[axis]; };
    for (std::size_t i = 0; i < shape.size(); ++i) {
        const Corner &a = shape[i], &b = shape[(i + 1) % shape.size()];
        const float da = depth(a), db = depth(b);
        if (da >= 0) out.push_back(a);
        if ((da > 0 && db < 0) || (da < 0 && db > 0)) out.push_back(between(a, b, da / (da - db)));
    }
    return out;
}
}

bool dig(Mesh& mesh, float x0, float z0, float x1, float z1, float floor) {
    if (!mesh.vertices || !mesh.normals || !mesh.texcoords || !mesh.indices) return false;
    std::vector<unsigned short> kept;
    std::vector<Corner> added;
    const auto corner = [&](unsigned short v) {
        Corner c{};
        for (std::size_t i = 0; i < 3; ++i) { c.at[i] = mesh.vertices[v * 3 + i]; c.normal[i] = mesh.normals[v * 3 + i]; }
        for (std::size_t i = 0; i < 2; ++i) c.uv[i] = mesh.texcoords[v * 2 + i];
        for (std::size_t i = 0; i < 4; ++i) c.colour[i] = mesh.colors ? static_cast<float>(mesh.colors[v * 4 + i]) : 255.0F;
        return c;
    };
    const auto add = [&](const Shape& shape) {
        if (shape.size() < 3) return;
        const auto first = static_cast<std::size_t>(mesh.vertexCount) + added.size();
        added.insert(added.end(), shape.begin(), shape.end());
        for (std::size_t i = 1; i + 1 < shape.size(); ++i) {
            const auto &a = shape[0].at, &b = shape[i].at, &c = shape[i + 1].at;
            if (std::abs((b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2])) < 1e-4F) continue;   // (a sliver)
            for (const std::size_t v : {first, first + i, first + i + 1}) kept.push_back(static_cast<unsigned short>(v));
        }
    };
    for (int t = 0; t < mesh.triangleCount; ++t) {
        const unsigned short* v = mesh.indices + t * 3;
        Shape rest{corner(v[0]), corner(v[1]), corner(v[2])};
        const auto [left, right] = std::minmax({rest[0].at[0], rest[1].at[0], rest[2].at[0]});
        const auto [near, far] = std::minmax({rest[0].at[2], rest[1].at[2], rest[2].at[2]});
        if (right <= x0 || left >= x1 || far <= z0 || near >= z1) { kept.insert(kept.end(), v, v + 3); continue; }
        // Each side of the pit takes off the land beyond it; what is left at the end is over the pit.
        const struct { std::size_t axis; float line; bool above; } sides[]{{0, x0, true}, {0, x1, false}, {2, z0, true}, {2, z1, false}};
        for (const auto& s : sides) {
            add(side(rest, s.axis, s.line, !s.above));
            rest = side(rest, s.axis, s.line, s.above);
        }
        for (auto& c : rest) c.at[1] = floor;
        add(rest);
    }
    const std::size_t vertices = static_cast<std::size_t>(mesh.vertexCount) + added.size();
    if (added.empty() || vertices > 65535) return false;   // (as many as the indices can name)
    const auto grow = [&](auto*& data, std::size_t each) {
        data = static_cast<std::remove_reference_t<decltype(data)>>(MemRealloc(data, static_cast<unsigned int>(vertices * each * sizeof(*data))));
    };
    grow(mesh.vertices, 3); grow(mesh.normals, 3); grow(mesh.texcoords, 2);
    if (mesh.colors) grow(mesh.colors, 4);
    for (std::size_t k = 0; k < added.size(); ++k) {
        const std::size_t v = static_cast<std::size_t>(mesh.vertexCount) + k;
        for (std::size_t i = 0; i < 3; ++i) { mesh.vertices[v * 3 + i] = added[k].at[i]; mesh.normals[v * 3 + i] = added[k].normal[i]; }
        for (std::size_t i = 0; i < 2; ++i) mesh.texcoords[v * 2 + i] = added[k].uv[i];
        if (mesh.colors) for (std::size_t i = 0; i < 4; ++i) mesh.colors[v * 4 + i] = static_cast<unsigned char>(added[k].colour[i] + .5F);
    }
    mesh.vertexCount = static_cast<int>(vertices);
    mesh.triangleCount = static_cast<int>(kept.size() / 3);
    mesh.indices = static_cast<unsigned short*>(MemRealloc(mesh.indices, static_cast<unsigned int>(kept.size() * sizeof(unsigned short))));
    std::copy(kept.begin(), kept.end(), mesh.indices);
    return true;
}
}
