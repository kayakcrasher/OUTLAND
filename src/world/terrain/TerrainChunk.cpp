#ifdef OUTLAND_HIGHLANDS
#include "outland/world/highlands/Land.hpp"
#endif
#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/Town.hpp"
#endif
#ifdef OUTLAND_DRIVEWAYS
#include "outland/world/driveways/Driveways.hpp"
#endif
#include "outland/world/terrain/TerrainChunk.hpp"
#include "outland/world/terrain/Dig.hpp"
#include "outland/world/Policio.hpp"

#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/terrain/TerrainEdits.hpp"

#include "outland/engine/render/WorldShading.hpp"
#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <cmath>
#include "outland/world/Highways.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/MountainRoad.hpp"

namespace outland::world::terrain {

TerrainChunk::TerrainChunk(
    const int chunk_x,
    const int chunk_z,
    const float size,
    const int resolution
)
    : chunk_x_(chunk_x),
      chunk_z_(chunk_z),
      size_(size),
      resolution_(resolution) {
    build();
}

TerrainChunk::~TerrainChunk() {
    if (loaded_) {
        UnloadModel(model_);
    }
}

namespace {
// The paved strips, bucketed by 32 m cells of the map.
struct Paving {
    std::vector<TerrainChunk::Paved> strips;
    std::unordered_map<long long,std::vector<std::size_t>> cells;
    std::uint64_t revision=0;
};
Paving& paving() { static Paving value; return value; }
constexpr float paving_cell=32;
long long paving_key(int x,int z) { return (static_cast<long long>(x)<<32)^static_cast<unsigned>(z); }
}

void TerrainChunk::pave(std::vector<Paved> strips) {
    auto& p=paving();
    p.strips=std::move(strips);
    p.cells.clear();
    for(std::size_t i=0;i<p.strips.size();++i) {
        const auto& s=p.strips[i];
        const float reach=s.half+paving_fade;
        const int x0=static_cast<int>(std::floor((std::min(s.a.x,s.b.x)-reach)/paving_cell)),x1=static_cast<int>(std::floor((std::max(s.a.x,s.b.x)+reach)/paving_cell));
        const int z0=static_cast<int>(std::floor((std::min(s.a.y,s.b.y)-reach)/paving_cell)),z1=static_cast<int>(std::floor((std::max(s.a.y,s.b.y)+reach)/paving_cell));
        for(int x=x0;x<=x1;++x) for(int z=z0;z<=z1;++z) p.cells[paving_key(x,z)].push_back(i);
    }
    ++p.revision;
}
void TerrainChunk::pave(const VerdaRegion& region) {
    std::vector<Paved> strips;
    for(const auto& town:region.settlements())
        for(const auto& road:town.roads) {
            if(road.type==RoadType::Highway || road.type==RoadType::Ramp || road.type==RoadType::Roundabout) continue;
            if(road.width<=0 || std::hypot(road.end.x-road.start.x,road.end.z-road.start.z)<.001F) continue;
            strips.push_back({{road.start.x,road.start.z},{road.end.x,road.end.z},road.width*.5F});
        }
#ifdef OUTLAND_DRIVEWAYS
    // The freight yards' driveways, wider toward the highway than the road under them.
    for(const auto& yard:layout::freight_yards) {
        const auto cut=driveways::yard_cut(yard);
        constexpr int pieces=5;
        for(int i=0;i<pieces;++i) {
            const auto a=cut.at(cut.length*i/pieces,0),b=cut.at(cut.length*(i+1)/pieces,0);
            strips.push_back({{a.x,a.z},{b.x,b.z},cut.half_at(cut.length*(i+1)/pieces)});
        }
    }
#endif
    pave(std::move(strips));
}
std::uint64_t TerrainChunk::paving_revision() { return paving().revision; }

// How much lower than the land the grid point (x, z) is drawn. Only drawn: the ground everything
// stands and drives on is unchanged.
// - Under the road ribbons (pave), paving_sink, fading out over paving_fade beyond their edges: the
//   grid's triangles span several metres, and where the land between its points bends, a triangle
//   could stand a few centimetres proud of the ribbon (6 cm over the land) and grass showed through.
// - Under La Ringo's paving (its car park and truck park, laid 2 cm proud of the land), so the land
//   never flickers through the slab from afar.
float TerrainChunk::sink(float x, float z) {
    float paved=0;
    if(const auto& p=paving();!p.strips.empty()) {
        const auto found=p.cells.find(paving_key(static_cast<int>(std::floor(x/paving_cell)),static_cast<int>(std::floor(z/paving_cell))));
        if(found!=p.cells.end())
            for(const auto i:found->second) {
                const auto& s=p.strips[i];
                const float dx=s.b.x-s.a.x,dz=s.b.y-s.a.y,length2=dx*dx+dz*dz;
                const float t=length2>0 ? std::clamp(((x-s.a.x)*dx+(z-s.a.y)*dz)/length2,0.0F,1.0F) : 0;
                const float edge=std::hypot(x-s.a.x-dx*t,z-s.a.y-dz*t)-s.half;
                paved=std::max(paved,paving_sink*std::clamp(1-edge/paving_fade,0.0F,1.0F));
                if(paved>=paving_sink) break;
            }
    }
    if(!TerrainHeight::coastal_layout()) return paved;
    struct Slab { Vector3 centre; float yaw, half_x, half_z; };
    static const std::vector<Slab> slabs=[] {
        std::vector<Slab> out;
        for(const auto& rest:highways::rest_areas()) {
            out.push_back({rest.lot,rest.lot_yaw,33,33});
            out.push_back({rest.truck_park,rest.truck_park_yaw,41,15});
        }
        return out;
    }();
    for(const auto& slab:slabs) {
        const float a=slab.yaw*DEG2RAD,dx=x-slab.centre.x,dz=z-slab.centre.z;
        const float lx=dx*std::cos(a)-dz*std::sin(a),lz=dx*std::sin(a)+dz*std::cos(a);
        if(std::abs(lx)<slab.half_x && std::abs(lz)<slab.half_z) return std::max(paved,.12F);
    }
    return paved;
}

// The land as the chunk (chunk_x, chunk_z) at `cells` draws it over (x, z): the grid's triangles,
// each cell split from (x+1, z) to (x, z+1) as build() lays its indices.
float TerrainChunk::drawn_height(int chunk_x, int chunk_z, float size, int cells, float x, float z) {
    const float step=size/static_cast<float>(cells);
    const float fx=(x-static_cast<float>(chunk_x)*size)/step,fz=(z-static_cast<float>(chunk_z)*size)/step;
    const int ix=std::clamp(static_cast<int>(std::floor(fx)),0,cells-1),iz=std::clamp(static_cast<int>(std::floor(fz)),0,cells-1);
    const float a=fx-static_cast<float>(ix),b=fz-static_cast<float>(iz);
    const auto h=[&](int gx,int gz) {
        const float px=static_cast<float>(chunk_x)*size+static_cast<float>(gx)*step,pz=static_cast<float>(chunk_z)*size+static_cast<float>(gz)*step;
        return TerrainHeight::sample(px,pz)-sink(px,pz);
    };
    const float h00=h(ix,iz),h10=h(ix+1,iz),h01=h(ix,iz+1),h11=h(ix+1,iz+1);
    return a+b<=1 ? h00+(h10-h00)*a+(h01-h00)*b : h11+(h01-h11)*(1-a)+(h10-h11)*(1-b);
}

void TerrainChunk::build() {
    // Shared grid vertices: sample each terrain point once, not six times per cell.
    resolution_=std::clamp(resolution_,1,254); // unsigned-short index limit
    if(size_<=0) size_=128;
    const int cells=resolution_,side=cells+1;
    Mesh mesh{};
    mesh.vertexCount=side*side;
    mesh.triangleCount=cells*cells*2;
    mesh.vertices=static_cast<float*>(MemAlloc(mesh.vertexCount*3*sizeof(float)));
    mesh.normals=static_cast<float*>(MemAlloc(mesh.vertexCount*3*sizeof(float)));
    mesh.texcoords=static_cast<float*>(MemAlloc(mesh.vertexCount*2*sizeof(float)));
    mesh.indices=static_cast<unsigned short*>(MemAlloc(mesh.triangleCount*3*sizeof(unsigned short)));
    const float step=size_/cells,origin_x=chunk_x_*size_,origin_z=chunk_z_*size_;
    // The land at every grid point, with one ring beyond the chunk's edge (for the slopes there,
    // so the shading runs on unbroken into the next chunk). Each point sampled once.
    const int ring=side+2;
    std::vector<float> height(static_cast<std::size_t>(ring*ring));
    for(int z=-1;z<=side;++z) for(int x=-1;x<=side;++x)
        height[static_cast<std::size_t>((z+1)*ring+x+1)]=TerrainHeight::sample(origin_x+x*step,origin_z+z*step);
    // (Then drawn a little lower where something is laid over it: see sink.)
    for(int z=-1;z<=side;++z) for(int x=-1;x<=side;++x)
        height[static_cast<std::size_t>((z+1)*ring+x+1)]-=sink(origin_x+x*step,origin_z+z*step);
    const auto h=[&](int x,int z){return height[static_cast<std::size_t>((z+1)*ring+x+1)];};
    // Land that could not be worked out (never expected) lies at the sea, not off to infinity:
    // one bad point must not take the chunk's triangles with it.
    for(auto& value:height) if(!std::isfinite(value)) value=layout::sea_level;
    min_y_=*std::min_element(height.begin(),height.end());max_y_=*std::max_element(height.begin(),height.end());
    for(int z=0;z<side;++z) for(int x=0;x<side;++x) {
        const int v=z*side+x;
        mesh.vertices[v*3]=origin_x+x*step;mesh.vertices[v*3+1]=h(x,z);mesh.vertices[v*3+2]=origin_z+z*step;
        // The slope, so hillsides catch the sun or fall into shade.
        const Vector3 normal=Vector3Normalize({h(x-1,z)-h(x+1,z),2*step,h(x,z-1)-h(x,z+1)});
        mesh.normals[v*3]=normal.x;mesh.normals[v*3+1]=normal.y;mesh.normals[v*3+2]=normal.z;
        mesh.texcoords[v*2]=static_cast<float>(x)/cells;mesh.texcoords[v*2+1]=static_cast<float>(z)/cells;
    }
    // Painted ground (the builder's TerrainEdits): vertex colours, the island's green elsewhere.
    constexpr Color natural{112,151,77,255};
    // Sand along the shore (and, below, the mountain's rock): the beaches above the waterline, wet sand at it, the sea floor below.
    constexpr Color sand{214,198,152,255}, wet{168,150,112,255};
    // Bare rock on Sovaĝa Monto's steepest slopes, and grey-brown scree toward the summit.
    constexpr Color rock{126,120,110,255}, scree{138,136,112,255};
    const auto ground=[&](int x,int z) {
        const float y=h(x,z);
#ifdef OUTLAND_FORA_HAVENO
        // (Gardens, not sand, in the far harbour town, low as it lies.)
        if(TerrainHeight::coastal_layout() && fora_haveno::on_level(origin_x+x*step,origin_z+z*step)) return natural;
#endif
        if(TerrainHeight::coastal_layout() && y>layout::sea_level+6) {
            const float px=origin_x+x*step,pz=origin_z+z*step;
#ifdef OUTLAND_HIGHLANDS
            if(mountain::massif(px,pz)<6 && !(highlands::in_box(px,pz) && highlands::massif(px,pz)>=6)) return natural;
#else
            if(mountain::massif(px,pz)<6) return natural;
#endif
            const float steep=std::hypot(h(x+1,z)-h(x-1,z),h(x,z+1)-h(x,z-1))/(2*step);
            const auto smooth=[](float v){v=std::clamp(v,0.0F,1.0F);return v*v*(3-2*v);};
            const Color high=ColorLerp(natural,scree,smooth((y-200)/70)*.8F);
            return ColorLerp(high,rock,smooth((steep-.85F)/.5F)*.8F);
        }
        if(!TerrainHeight::coastal_layout() || y>layout::sea_level+6) return natural;
        if(y>layout::sea_level+3.5F) return ColorLerp(sand,natural,(y-layout::sea_level-3.5F)/2.5F);
        if(y>layout::sea_level+.8F) return sand;
        return ColorLerp(wet,sand,std::clamp((y-layout::sea_level+1.5F)/2.3F,0.0F,1.0F));
    };
    bool shore=false;
    for(int z=0;z<side && !shore;++z) for(int x=0;x<side;++x) if(ground(x,z).g!=natural.g) {shore=true;break;}
    bool painted=false;
    if(!TerrainEdits::empty() || shore) {
        std::vector<unsigned char> colours(static_cast<std::size_t>(mesh.vertexCount)*4);
        for(int z=0;z<side;++z) for(int x=0;x<side;++x) {
            const Color base=ground(x,z);
            Color c=base;
            painted|=base.g!=natural.g;
            if(!TerrainEdits::empty()) painted|=TerrainEdits::colour_at(origin_x+x*step,origin_z+z*step,base,c);
            const auto v=static_cast<std::size_t>(z*side+x)*4;
            colours[v]=c.r;colours[v+1]=c.g;colours[v+2]=c.b;colours[v+3]=255;
        }
        if(painted) {
            mesh.colors=static_cast<unsigned char*>(MemAlloc(mesh.vertexCount*4));
            std::copy(colours.begin(),colours.end(),mesh.colors);
        }
    }
    for(int z=0;z<cells;++z) for(int x=0;x<cells;++x) {
        const int i=(z*cells+x)*6,v=z*side+x;
        mesh.indices[i]=v;mesh.indices[i+1]=v+side;mesh.indices[i+2]=v+1;
        mesh.indices[i+3]=v+1;mesh.indices[i+4]=v+side;mesh.indices[i+5]=v+side+1;
    }
    // The headquarters' basement: the land is not drawn across the stairs down to it.
    static_assert(policio::hq_yaw==180);
    if(TerrainHeight::coastal_layout()) {
        const auto& hq=policio::hq_origin;
        const float floor=policio::cellar_floor()-1;
        if(dig(mesh,hq.x-policio::inner_half_x,hq.z-policio::inner_half_z,hq.x+policio::inner_half_x,hq.z+policio::inner_half_z,floor)) min_y_=std::min(min_y_,floor);
    }
    UploadMesh(&mesh,false);
    if(IsWindowReady() && mesh.vaoId==0 && (mesh.vboId==nullptr || mesh.vboId[0]==0)) {
        // The driver refused it: the chunk stays out of the scene and is built again later.
        TraceLog(LOG_WARNING,"OUTLAND terrain: chunk (%d, %d) at %d cells did not upload",chunk_x_,chunk_z_,resolution_);
        UnloadMesh(mesh);
        return;
    }
    model_=LoadModelFromMesh(mesh);
    model_.materials[0].maps[MATERIAL_MAP_DIFFUSE].color=painted ? WHITE : natural;
    engine::render::shade_model(model_);
    loaded_=true;
}

void TerrainChunk::draw() const {
    if (!loaded_) {
        return;
    }

    DrawModel(
        model_,
        Vector3{
            0.0F,
            0.0F,
            0.0F
        },
        1.0F,
        WHITE
    );
}

int TerrainChunk::chunk_x() const {
    return chunk_x_;
}

int TerrainChunk::chunk_z() const {
    return chunk_z_;
}

float TerrainChunk::size() const {
    return size_;
}

} // namespace outland::world::terrain
