// Link against outland_render with OUTLAND_GRADE on, pipe stdout to tools/grade_mesh.py.
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/grade/Grade.hpp"
#include <cstdio>
using namespace outland::world;
int main() {
    terrain::TerrainHeight::set_coastal_layout(true);
    for (int i=902;i<=944;++i) for (int j=16;j<=288;++j)
        std::printf("%d %d %.7f\n",i,j,terrain::TerrainHeight::generated(.5F*i,.5F*j));
    for (int i=-10;i<=22;++i) for (int j=-8;j<=20;++j) {
        using namespace grade;
        const float x=x0+(c*i-s*j)*.5F,z=z0-(s*i+c*j)*.5F;
        std::printf("%d %d %.7f\n",i,j,terrain::TerrainHeight::generated(x,z));
    }
}
