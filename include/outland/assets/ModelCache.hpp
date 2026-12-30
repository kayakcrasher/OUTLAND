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
    // Between begin_frame() calls nothing drawn in the last in_view frames is evicted: a view that needs more
    // models than there is room for gets the room. (They used to push each other out, one a frame, and whole
    // streets blinked for as long as you looked: BUG-054.) What is over goes once nobody looks at it.
    [[nodiscard]] Model* load(const std::string& path, const std::function<bool(Model&)>& prepare = {}, bool animations = false);
    // Budget only new GPU models; hot cache hits remain available immediately.
    void begin_frame(int loads);
    static constexpr std::uint64_t in_view = 30;
    bool deferred() const { return deferred_; }
    // Room for this many models from now on. Made smaller, the longest unused go (call it between frames:
    // pointers to those are gone).
    void set_capacity(std::size_t capacity);
    [[nodiscard]] std::size_t capacity() const { return capacity_; }
    std::span<const ModelAnimation> animations(const Model* model) const;
    bool posed(const Model* model) const;
    void mark_posed(const Model* model,bool value);
    [[nodiscard]] std::size_t size() const { return entries_.size(); }
    // How many different models were asked for in this frame or the one before.
    [[nodiscard]] std::size_t in_use() const { return static_cast<std::size_t>(std::count_if(entries_.begin(),entries_.end(),[&](const auto& e){return e.second.last_frame+1>=frame_;})); }
    void clear();

private:
    struct Entry { Model model{}; std::uint64_t last_used{0}, last_frame{0}; ModelAnimation* clips{nullptr}; int clip_count{0}; bool animation_attempted{false}, posed{false}; };
    bool drop_oldest();   // false: everything is in view
    std::unordered_map<std::string, Entry> entries_;
    std::unordered_map<std::string, std::string> resolved_paths_;
    std::size_t capacity_;
    std::uint64_t sequence_{0}, frame_{0};   // (frame 0: nobody counts frames, plain least-recently-used)
    int remaining_loads_{std::numeric_limits<int>::max()};
    bool deferred_{false};
};

} // namespace outland::assets
