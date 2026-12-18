#pragma once

#include <raylib.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <functional>
#include <span>
#include <unordered_map>
#include <limits>
#include <algorithm>

namespace outland::assets {

// Transform all eight AABB corners so rotated imported geometry remains bounded.
[[nodiscard]] BoundingBox transformed_model_bounds(const Model& model);

// Lazy GPU model cache. Call clear() before closing the graphics context.
class ModelCache {
public:
    explicit ModelCache(std::size_t capacity = 64);
    ~ModelCache();
    ModelCache(const ModelCache&) = delete;
    ModelCache& operator=(const ModelCache&) = delete;

    // Optional preparation runs before grounding, once per actual GPU load (also after eviction).
    // Use a consistent preparation policy for each path within a cache instance.
    // The pointer remains valid until another load() evicts it or clear() runs.
    [[nodiscard]] Model* load(const std::string& path, const std::function<bool(Model&)>& prepare = {}, bool animations = false);
    // Budget only new GPU models; hot cache hits remain available immediately. A cache that is
    // given frames never evicts a model drawn this frame or the last: with more models in view
    // than `capacity`, it grows (up to four times) instead of throwing out what is on screen,
    // which used to make whole buildings blink out and back in, frame after frame.
    void begin_frame(int loads) { remaining_loads_=std::max(0,loads); previous_frame_=frame_start_; frame_start_=sequence_; framed_=true; }
    bool deferred() const { return deferred_; }
    // A model already loaded (and counted as drawn), or nullptr - never loads, never waits on the
    // filesystem. The world's draw pass asks this first, then loads what it is missing in order
    // of how much of the screen each fills (grant() lifts the frame's budget for those).
    [[nodiscard]] Model* loaded(const std::string& path);
    void grant(int loads) { loads=std::max(0,loads); remaining_loads_=remaining_loads_>std::numeric_limits<int>::max()-loads ? std::numeric_limits<int>::max() : remaining_loads_+loads; }
    std::span<const ModelAnimation> animations(const Model* model) const;
    bool posed(const Model* model) const;
    void mark_posed(const Model* model,bool value);
    [[nodiscard]] std::size_t size() const { return entries_.size(); }
    void clear();

private:
    struct Entry { Model model{}; std::uint64_t last_used{0}; ModelAnimation* clips{nullptr}; int clip_count{0}; bool animation_attempted{false}, posed{false}; };
    std::unordered_map<std::string, Entry> entries_;
    std::unordered_map<std::string, std::string> resolved_paths_;
    std::size_t capacity_;
    std::uint64_t sequence_{0};
    int remaining_loads_{std::numeric_limits<int>::max()};
    bool deferred_{false};
    std::uint64_t frame_start_{0}, previous_frame_{0};
    bool framed_{false};
};

} // namespace outland::assets
