// The pit cut in the drawn land for a basement (terrain::dig): exact edges, nothing lost, no gaps.
#include "outland/world/Policio.hpp"
#include "outland/world/terrain/Dig.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland::world;

namespace {
Mesh land(int cells, float size, float x, float z, bool coloured) {
    const int side = cells + 1;
    Mesh m{};
    m.vertexCount = side * side;
    m.triangleCount = cells * cells * 2;
    const auto room = [](std::size_t bytes) { return MemAlloc(static_cast<unsigned int>(bytes)); };
    const auto n = static_cast<std::size_t>(m.vertexCount);
    m.vertices = static_cast<float*>(room(n * 12)); m.normals = static_cast<float*>(room(n * 12)); m.texcoords = static_cast<float*>(room(n * 8));
    if (coloured) m.colors = static_cast<unsigned char*>(room(n * 4));
    m.indices = static_cast<unsigned short*>(room(static_cast<std::size_t>(m.triangleCount) * 6));
    for (int k = 0; k < side; ++k) for (int i = 0; i < side; ++i) {
        const int v = k * side + i;
        m.vertices[v * 3] = x + size * i / cells; m.vertices[v * 3 + 1] = 0; m.vertices[v * 3 + 2] = z + size * k / cells;
        m.normals[v * 3] = 0; m.normals[v * 3 + 1] = 1; m.normals[v * 3 + 2] = 0;
        m.texcoords[v * 2] = m.texcoords[v * 2 + 1] = 0;
        if (coloured) for (int c = 0; c < 4; ++c) m.colors[v * 4 + c] = 200;
    }
    int at = 0;
    for (int k = 0; k < cells; ++k) for (int i = 0; i < cells; ++i) {
        const int v = k * side + i;
        for (const int c : {v, v + side, v + 1, v + 1, v + side, v + side + 1}) m.indices[at++] = static_cast<unsigned short>(c);
    }
    return m;
}
void drop(Mesh& m) { MemFree(m.vertices); MemFree(m.normals); MemFree(m.texcoords); if (m.colors) MemFree(m.colors); MemFree(m.indices); }
}

int main() {
    // The headquarters' chunk, drawn at the three grids the land uses.
    const float x0 = policio::hq_origin.x - policio::inner_half_x, x1 = policio::hq_origin.x + policio::inner_half_x;
    const float z0 = policio::hq_origin.z - policio::inner_half_z, z1 = policio::hq_origin.z + policio::inner_half_z;
    for (const int cells : {10, 24, 64}) {
        Mesh m = land(cells, 128, -128, -256, cells == 24);
        assert(terrain::dig(m, x0, z0, x1, z1, -5));
        double top = 0, pit = 0;
        for (int t = 0; t < m.triangleCount; ++t) {
            float x[3], y[3], z[3];
            for (int c = 0; c < 3; ++c) {
                const int v = m.indices[t * 3 + c];
                assert(v < m.vertexCount);
                x[c] = m.vertices[v * 3]; y[c] = m.vertices[v * 3 + 1]; z[c] = m.vertices[v * 3 + 2];
                if (m.colors) assert(m.colors[v * 4] == 200);
            }
            const double area = ((z[1] - z[0]) * (x[2] - x[0]) - (x[1] - x[0]) * (z[2] - z[0])) * .5;
            assert(area > 0);   // (all still facing up, none empty)
            assert(y[0] == y[1] && y[1] == y[2]);
            const float mx = (x[0] + x[1] + x[2]) / 3, mz = (z[0] + z[1] + z[2]) / 3;
            const bool inside = mx > x0 && mx < x1 && mz > z0 && mz < z1;
            if (area > 1e-3) assert(inside == (y[0] < -1));   // no land left over the stairs, none missing outside
            (inside ? pit : top) += area;
        }
        std::printf("%d cells: %d triangles, %.2f m2 dug, %.2f m2 left\n", cells, m.triangleCount, pit, top);
        assert(std::abs(pit - (x1 - x0) * (z1 - z0)) < .1 && std::abs(top + pit - 128.0 * 128.0) < .5);
        drop(m);
    }
    // The next chunk is left as it was.
    Mesh other = land(24, 128, 0, -256, false);
    const int before = other.triangleCount;
    assert(!terrain::dig(other, x0, z0, x1, z1, -5) && other.triangleCount == before);
    drop(other);
    std::printf("Dig tests passed\n");
}
