#include "outland/engine/junctions/Bank.hpp"
#include "outland/engine/junctions/Surface.hpp"
#include "outland/engine/render/GeometryRecorder.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include <cassert>
#include <vector>

using namespace outland;
using namespace engine::junctions;
namespace hw=world::highways;

namespace {
// A bridge once came out as its last third: rlgl had emptied the full batch and started again, and
// what was left looked like a whole recording. (Batches made up here: no window needed.)
void overflow_is_noticed() {
    using Recorder=engine::GeometryRecorder;
    std::vector<float> uv(16,0.F);
    rlVertexBuffer buffer{};
    buffer.texcoords=uv.data();
    std::vector<rlDrawCall> calls(RL_DEFAULT_BATCH_DRAWCALLS);
    rlRenderBatch batch{};
    batch.vertexBuffer=&buffer;
    batch.draws=calls.data();
    batch.drawCounter=2;
    calls[0].vertexCount=Recorder::marker_vertices;
    calls[1].vertexCount=26310;
    const auto whole=[&](int vertices=Recorder::capacity) {return Recorder::whole(batch,vertices);};
    assert(!whole());                       // no marker: emptied on the way
    uv[0]=Recorder::marker_u;uv[1]=Recorder::marker_v;
    assert(whole());
    calls[1].vertexCount=Recorder::capacity;
    assert(!whole() && whole(Recorder::capacity*2));
    calls[1].vertexCount=26310;
    batch.drawCounter=RL_DEFAULT_BATCH_DRAWCALLS;
    assert(!whole());
    batch.drawCounter=1;calls[0].vertexCount=0;
    assert(!whole());                       // emptied, and nothing drawn since
}
}

int main() {
    overflow_is_noticed();
    world::VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    const auto& network=hw::network(region);
    assert(hw::interchanges().size()==4);
    for (const auto& j:hw::interchanges()) {
        const float y=world::terrain::TerrainHeight::sample(j.at.x,j.at.z);
        int gaps=0;
        for(int k=0;k<sides;++k) {
            auto at=[&](float angle,float r,float offset=0.F) {
                return Vector3{j.at.x+r*std::cos(angle)-offset*std::sin(angle),y,
                               j.at.z+r*std::sin(angle)+offset*std::cos(angle)};
            };
            float a=k*step;
            if (entrance(j,at(a,outer)) && !entrance(j,at(a-step,outer))) ++gaps;
            assert(!network.barrier_hit(at(a,hw::roundabout_radius),.9F));
            // Seven-metre-wide approach crossing the boundary. Check all
            // bearings, including the wrap through zero.
            float area=0;
            Face lane{at(a,40,-3.5F),at(a,40,3.5F),at(a,48,3.5F),at(a,48,-3.5F)};
            outside(j.at,lane,[&](Vector3 p,Vector3 q,Vector3 r) {
                for (auto v:{p,q,r}) assert(std::hypot(v.x-j.at.x,v.z-j.at.z)>outer-.01F);
                area+=.5F*((q.z-p.z)*(r.x-p.x)-(q.x-p.x)*(r.z-p.z));
            });
            assert(area>28.3F && area<28.45F);
        }
        assert(gaps==6);
        std::size_t vertices=0;
        for (float side:{-1.F,1.F}) {
            assert(entrance(j,{j.at.x+side*outer*j.outward.x,y,j.at.z+side*outer*j.outward.z}));
            for (float lateral:{-1.F,1.F}) {
                const auto bank=profile(j,side,lateral);
                assert(bank.size()>2);
                vertices+=(bank.size()-1)*(12*12+12+3*12)+2*12+24*12;   // as retaining() draws it
                for (std::size_t i=1;i<bank.size();++i) {
                    const auto& row=bank[i].surface;
                    assert(std::abs(row.front().y-bank[i-1].surface.front().y)<.4F);
                    float offset=std::hypot(row.back().x,row.back().z)-std::hypot(j.at.x,j.at.z);
                    assert(std::abs(offset)<hw::slip_offset-hw::slip_width/2);
                    for (const auto p:row) assert(std::isfinite(p.y));
                }
            }
        }
        // The banks are most of a bridge: they must leave room for the road, slab and rails.
        assert(vertices<engine::GeometryRecorder::most/2);
    }
}
