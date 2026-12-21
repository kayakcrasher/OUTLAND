#include "outland/engine/junctions/Bank.hpp"
#include "outland/engine/junctions/Surface.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include <cassert>

using namespace outland;
using namespace engine::junctions;
namespace hw=world::highways;

int main() {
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
        for (float side:{-1.F,1.F}) {
            assert(entrance(j,{j.at.x+side*outer*j.outward.x,y,j.at.z+side*outer*j.outward.z}));
            for (float lateral:{-1.F,1.F}) {
                const auto bank=profile(j,side,lateral);
                assert(bank.size()>2);
                for (std::size_t i=1;i<bank.size();++i) {
                    const auto& row=bank[i].surface;
                    assert(std::abs(row.front().y-bank[i-1].surface.front().y)<.4F);
                    float offset=std::hypot(row.back().x,row.back().z)-std::hypot(j.at.x,j.at.z);
                    assert(std::abs(offset)<hw::slip_offset-hw::slip_width/2);
                    for (const auto p:row) assert(std::isfinite(p.y));
                }
            }
        }
    }
}
