#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/Highways.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace outland::world::roads {
namespace {
constexpr float merge = 1.5F; // metres: ends this close to a road join it
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
// Where the right-hand lane runs: a quarter of the way across a two-lane road; wide streets keep
// a parking lane at the kerb, so traffic runs nearer the middle; on a divided highway, the outer
// (slow) lane of the right-hand carriageway.
float lane_of(float width, bool divided = false) {
    if (width >= highways::min_width) return highways::slow_lane;
    // A city boulevard (narrower, a planted median down the middle, cars parked at the kerb):
    // between the two, clear of the median's kerb.
    if (divided) return width * .5F - 4.5F;
    return width >= 10 ? width * .15F : width * .25F;
}
// Lane changes (a highway onto a street, a street onto a wider one) ease over this far either
// side of the corner instead of jumping.
constexpr float lane_ease = 16;
Vector3 flat_dir(Vector3 a, Vector3 b) {
    const float l = flat(a, b);
    return l < 1e-4F ? Vector3{0, 0, 1} : Vector3{(b.x - a.x) / l, 0, (b.z - a.z) / l};
}
// Parameter of the point on segment ab nearest p (unclamped) and the distance to the clamped point.
float project(Vector3 p, Vector3 a, Vector3 b, float& distance) {
    const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    const float t = l2 < 1e-8F ? 0 : ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2;
    const float c = std::clamp(t, 0.0F, 1.0F);
    distance = std::hypot(p.x - (a.x + dx * c), p.z - (a.z + dz * c));
    return t;
}
}

int RoadGraph::node(Vector3 p) {
    for (std::size_t i = 0; i < nodes_.size(); ++i) if (flat(nodes_[i], p) < merge) return static_cast<int>(i);
    nodes_.push_back({p.x, 0, p.z});
    adjacent_.emplace_back();
    return static_cast<int>(nodes_.size() - 1);
}

void RoadGraph::build(const VerdaRegion& region) {
    nodes_.clear(); edges_.clear(); adjacent_.clear();
    struct Segment { Vector3 a, b; float width; std::vector<float> cuts; bool one_way, ramp, highway, ring; };
    std::vector<Segment> segments;
    for (const auto& town : region.settlements()) for (const auto& road : town.roads)
        if (flat(road.start, road.end) > .5F && std::isfinite(road.start.x) && std::isfinite(road.end.x))
            segments.push_back({road.start, road.end, std::max(2.0F, road.width), {0, 1}, one_way(road.type), road.type == RoadType::Ramp,
                                road.type == RoadType::Highway,
                                road.type == RoadType::Highway && std::abs(std::hypot(road.start.x, road.start.z) - 1500) < 2 &&
                                    std::abs(std::hypot(road.end.x, road.end.z) - 1500) < 2});
    // Where the ring rides over an interchange's roundabout on its bridge, nothing below meets it.
    const auto bridged = [&](const Segment& s, const Segment& o, Vector3 at) {
        if (!s.ring && !o.ring) return false;
        return std::any_of(highways::interchanges().begin(), highways::interchanges().end(),
                           [&](const highways::Interchange& x) { return flat(x.at, at) < highways::deck_half + 5; });
    };
    for (std::size_t i = 0; i < segments.size(); ++i) for (std::size_t j = 0; j < segments.size(); ++j) {
        if (i == j) continue;
        auto& s = segments[i];
        const auto& o = segments[j];
        // The other road's ends stop on this one: a T-junction, or overlapping segments.
        for (const Vector3 end : {o.a, o.b}) {
            float d = 0;
            const float t = project(end, s.a, s.b, d);
            if (d < merge && t > 0 && t < 1 && !bridged(s, o, end)) s.cuts.push_back(t);
        }
        // A proper crossing.
        const float rx = s.b.x - s.a.x, rz = s.b.z - s.a.z, qx = o.b.x - o.a.x, qz = o.b.z - o.a.z;
        const float denominator = rx * qz - rz * qx;
        if (std::abs(denominator) < 1e-6F) continue;
        const float t = ((o.a.x - s.a.x) * qz - (o.a.z - s.a.z) * qx) / denominator;
        const float u = ((o.a.x - s.a.x) * rz - (o.a.z - s.a.z) * rx) / denominator;
        if (!(t > 0 && t < 1 && u >= 0 && u <= 1)) continue;
        if (bridged(s, o, Vector3Lerp(s.a, s.b, t))) continue;
        s.cuts.push_back(t);
    }
    for (auto& s : segments) {
        std::sort(s.cuts.begin(), s.cuts.end());
        int previous = -1;
        for (const float t : s.cuts) {
            const int n = node(Vector3Lerp(s.a, s.b, t));
            if (previous >= 0 && n != previous) {
                const bool known = std::any_of(adjacent_[static_cast<std::size_t>(n)].begin(), adjacent_[static_cast<std::size_t>(n)].end(),
                    [&](int e) {return edges_[static_cast<std::size_t>(e)].a == previous || edges_[static_cast<std::size_t>(e)].b == previous;});
                if (!known) {
                    edges_.push_back({previous, n, flat(nodes_[static_cast<std::size_t>(previous)], nodes_[static_cast<std::size_t>(n)]), s.width, s.one_way, s.ramp,
                                      s.highway && s.width < highways::min_width});
                    adjacent_[static_cast<std::size_t>(previous)].push_back(static_cast<int>(edges_.size() - 1));
                    adjacent_[static_cast<std::size_t>(n)].push_back(static_cast<int>(edges_.size() - 1));
                }
            }
            previous = n;
        }
    }
    // A road that stops just short of another (a lane laid to the end of a street, not onto it)
    // still joins it: dead ends within 15 m of another node get a short link.
    const auto link = [&](int a, int b) {
        edges_.push_back({a, b, flat(nodes_[static_cast<std::size_t>(a)], nodes_[static_cast<std::size_t>(b)]),
                          edges_[static_cast<std::size_t>(adjacent_[static_cast<std::size_t>(a)].front())].width});
        adjacent_[static_cast<std::size_t>(a)].push_back(static_cast<int>(edges_.size() - 1));
        adjacent_[static_cast<std::size_t>(b)].push_back(static_cast<int>(edges_.size() - 1));
    };
    for (std::size_t n = 0; n < nodes_.size(); ++n) {
        if (adjacent_[n].size() != 1) continue;
        const auto& own = edges_[static_cast<std::size_t>(adjacent_[n].front())];
        if (own.one_way) continue;   // (a ramp's or a roundabout's ends are laid where they join)
        const int neighbour = own.a == static_cast<int>(n) ? own.b : own.a;
        int best = -1;
        float best_distance = 15;
        for (std::size_t m = 0; m < nodes_.size(); ++m) {
            if (m == n || static_cast<int>(m) == neighbour) continue;
            const float d = flat(nodes_[n], nodes_[m]);
            if (d < best_distance) {best_distance = d; best = static_cast<int>(m);}
        }
        if (best >= 0) link(static_cast<int>(n), best);
    }
}

RoadSpot RoadGraph::nearest(Vector3 point) const {
    RoadSpot best;
    best.distance = std::numeric_limits<float>::max();
    for (std::size_t e = 0; e < edges_.size(); ++e) {
        const auto& edge = edges_[e];
        const Vector3 a = nodes_[static_cast<std::size_t>(edge.a)], b = nodes_[static_cast<std::size_t>(edge.b)];
        float d = 0;
        const float t = std::clamp(project(point, a, b, d), 0.0F, 1.0F);
        if (d < best.distance) best = {Vector3Lerp(a, b, t), flat_dir(a, b), edge.width, d, static_cast<int>(e)};
    }
    return best;
}

Route RoadGraph::route(Vector3 from, Vector3 to) const {
    Route route;
    const auto add = [&](Vector3 p, float lane) {
        p.y = 0;
        if (!route.points.empty() && flat(route.points.back(), p) < .5F) return;
        if (!route.points.empty()) {route.lane.push_back(lane); route.length += flat(route.points.back(), p);}
        route.points.push_back(p);
    };
    if (edges_.empty()) {add(from, 0); add(to, 0); route.complete = true; return route;}
    const auto start = nearest(from), goal = nearest(to);
    const auto& se = edges_[static_cast<std::size_t>(start.edge)];
    const auto& ge = edges_[static_cast<std::size_t>(goal.edge)];
    add(from, 0);
    if (start.edge == goal.edge) {
        add(start.point, 0); add(goal.point, se.one_way ? 0.0F : lane_of(se.width, se.divided)); add(to, 0);
        route.complete = true;
        return route;
    }
    // Shortest way over states (an edge, and the end of it arrived at): one-way roads only their
    // way, no turning back along the edge just driven, and no turning left onto or off a ramp (that
    // would be across a highway's median).
    const auto edge_at = [&](int e) -> const Edge& { return edges_[static_cast<std::size_t>(e)]; };
    const auto node_of = [&](int state) { const auto& e = edge_at(state / 2); return state % 2 ? e.b : e.a; };
    const auto state_of = [&](int e, int node) { return e * 2 + (edge_at(e).b == node ? 1 : 0); };
    const auto heading = [&](int from, int to) { return flat_dir(nodes_[static_cast<std::size_t>(from)], nodes_[static_cast<std::size_t>(to)]); };
    const auto allowed = [&](int in, int n, int out) {
        const auto& e = edge_at(out);
        if (in == out || (e.one_way && e.a != n)) return false;
        const auto& before = edge_at(in);
        if (before.ramp == e.ramp) return true;   // (only joining or leaving a ramp)
        const int from = before.a == n ? before.b : before.a, to = e.a == n ? e.b : e.a;
        const Vector3 d_in = heading(from, n), d_out = heading(n, to);
        return d_out.x * -d_in.z + d_out.z * d_in.x > -.42F;   // straight on, or a right turn
    };
    const std::size_t states = edges_.size() * 2;
    std::vector<float> cost(states, std::numeric_limits<float>::max());
    std::vector<int> via(states, -1);
    using Item = std::pair<float, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<>> open;
    const auto relax = [&](int state, float c, int previous) {
        const auto i = static_cast<std::size_t>(state);
        if (c < cost[i]) {cost[i] = c; via[i] = previous; open.emplace(c, state);}
    };
    // On a divided road, starting from beside it (a kerbside space, a driveway), only the
    // carriageway on that side: the way whose right-hand lane is the near one, never across the median.
    const auto right_side = [&](Vector3 at, Vector3 on, int n) {
        const Vector3 d = flat_dir(on, nodes_[static_cast<std::size_t>(n)]);
        return (at.x - on.x) * -d.z + (at.z - on.z) * d.x >= 0;
    };
    const bool beside_start = se.divided && flat(from, start.point) > 1;
    int starts = 0;
    for (const int n : {se.a, se.b})
        if ((!se.one_way || n == se.b) && (!beside_start || right_side(from, start.point, n))) {
            relax(state_of(start.edge, n), flat(start.point, nodes_[static_cast<std::size_t>(n)]), -1);
            ++starts;
        }
    if (starts == 0)
        for (const int n : {se.a, se.b})
            if (!se.one_way || n == se.b) relax(state_of(start.edge, n), flat(start.point, nodes_[static_cast<std::size_t>(n)]), -1);
    while (!open.empty()) {
        const auto [c, state] = open.top(); open.pop();
        if (c > cost[static_cast<std::size_t>(state)]) continue;
        const int n = node_of(state);
        for (const int out : adjacent_[static_cast<std::size_t>(n)]) {
            if (!allowed(state / 2, n, out)) continue;
            const auto& edge = edge_at(out);
            relax(state_of(out, edge.a == n ? edge.b : edge.a), c + edge.length, state);
        }
    }
    // Onto the goal's edge from an end it can be driven from.
    // (On a divided road, along the carriageway on the destination's side when there is a way.)
    int last = -1;
    float best = std::numeric_limits<float>::max();
    const bool beside_goal = ge.divided && flat(to, goal.point) > 1;
    for (const bool sided : {true, false}) {
        if (last >= 0 || (!sided && !beside_goal)) break;
        for (std::size_t state = 0; state < states; ++state) {
            if (cost[state] == std::numeric_limits<float>::max()) continue;
            const int e = static_cast<int>(state / 2), n = node_of(static_cast<int>(state));
            if ((n != ge.a && n != ge.b) || (ge.one_way && n != ge.a) || !allowed(e, n, goal.edge)) continue;
            if (sided && beside_goal && right_side(to, goal.point, n)) continue;   // (arriving the other way round)
            const float c = cost[state] + flat(nodes_[static_cast<std::size_t>(n)], goal.point);
            if (c < best) {best = c; last = static_cast<int>(state);}
        }
    }
    if (last < 0) {add(start.point, 0); add(to, 0); return route;} // islands of road: nothing joins them
    std::vector<int> chain;
    for (int state = last; state >= 0; state = via[static_cast<std::size_t>(state)]) chain.push_back(state);
    std::reverse(chain.begin(), chain.end());
    const auto lane = [&](int e) { const auto& edge = edge_at(e); return edge.one_way ? 0.0F : lane_of(edge.width, edge.divided); };
    // Pulling out of a kerbside space (starting off the road's middle): onto it at its lane the way
    // the route runs, not first out to the middle (across a boulevard's median, or into oncoming
    // traffic).
    Vector3 entry = start.point;
    if (!se.one_way && !chain.empty() && flat(from, start.point) > 1 && flat(from, start.point) < se.width * .5F + 2) {
        Vector3 next = nodes_[static_cast<std::size_t>(node_of(chain.front()))];
        if (flat(next, start.point) < 1 && chain.size() > 1) next = nodes_[static_cast<std::size_t>(node_of(chain[1]))];
        const Vector3 d = flat_dir(start.point, next);
        const float l = lane_of(se.width, se.divided);
        entry = {start.point.x - d.z * l, 0, start.point.z + d.x * l};
    }
    add(entry, 0);
    for (const int state : chain) add(nodes_[static_cast<std::size_t>(node_of(state))], lane(state / 2));
    add(goal.point, ge.one_way ? 0.0F : lane_of(ge.width, ge.divided));
    add(to, 0);
    route.complete = true;
    return route;
}

Vector3 route_point(const Route& route, float distance, float* yaw_degrees, bool keep_lane) {
    if (route.points.empty()) return {};
    if (route.points.size() == 1) return route.points.front();
    distance = std::clamp(distance, 0.0F, route.length);
    float walked = 0;
    for (std::size_t i = 0; i + 1 < route.points.size(); ++i) {
        const Vector3 a = route.points[i], b = route.points[i + 1];
        const float l = flat(a, b);
        if (walked + l >= distance || i + 2 == route.points.size()) {
            const Vector3 d = flat_dir(a, b);
            if (yaw_degrees) *yaw_degrees = std::atan2(d.x, d.z) * RAD2DEG;
            const float t = l < 1e-4F ? 1 : std::clamp((distance - walked) / l, 0.0F, 1.0F);
            float lane = keep_lane && i < route.lane.size() ? route.lane[i] : 0;
            if (keep_lane && i < route.lane.size()) {
                const float ease = std::min(lane_ease, l * .5F), into = distance - walked, left = walked + l - distance;
                if (i > 0 && into < ease) {
                    const float w = .5F + .5F * into / ease;
                    lane = route.lane[i - 1] * (1 - w) + lane * w;
                } else if (i + 1 < route.lane.size() && left < ease) {
                    const float w = .5F - .5F * left / ease;
                    lane = lane * (1 - w) + route.lane[i + 1] * w;
                }
            }
            const Vector3 p = Vector3Lerp(a, b, t);
            return {p.x - d.z * lane, 0, p.z + d.x * lane};
        }
        walked += l;
    }
    return route.points.back();
}

float route_progress(const Route& route, Vector3 p, float hint) {
    float walked = 0, best = std::numeric_limits<float>::max(), at = hint;
    for (std::size_t i = 0; i + 1 < route.points.size(); ++i) {
        const Vector3 a = route.points[i], b = route.points[i + 1];
        const float l = flat(a, b);
        if (walked + l >= hint - 15 && walked <= hint + 80) {
            float d = 0;
            const float t = std::clamp(project(p, a, b, d), 0.0F, 1.0F);
            if (d < best) {best = d; at = walked + t * l;}
        }
        walked += l;
    }
    return at;
}

float route_speed_limit(const Route& route, float progress, float cap, float horizon, float lateral, float decel) {
    constexpr float window = 8;
    float limit = cap;
    for (float d = 0; d < horizon && progress + d < route.length; d += 2) {
        float a = 0, b = 0;
        route_point(route, progress + d, &a);
        route_point(route, std::min(route.length, progress + d + window), &b);
        const float turn = std::abs(std::remainder(b - a, 360.0F)) * DEG2RAD;
        if (turn < .05F) continue;
        const float corner = std::sqrt(lateral * window / turn);
        limit = std::min(limit, std::sqrt(corner * corner + 2 * decel * d));
    }
    return limit;
}
}
