#pragma once
// OUTLAND_BENCH: a repeatable in-game benchmark. The game skips the home screen, enters the
// chosen mode, turns the camera slowly through a full circle, records every frame for a fixed
// time after a warm-up, writes a report and quits. Laptops, desktops and phones (Termux) can then
// be compared on the same numbers before and after an engine change.
//
//   OUTLAND_BENCH=explore|royale   mode to measure (anything else: explore)
//   OUTLAND_BENCH_SECONDS=30       measured time (after the warm-up)
//   OUTLAND_BENCH_WARMUP=8         seconds of streaming/loading not recorded
//   OUTLAND_BENCH_UNCAPPED=1       (default) no 60 FPS cap, so the frame cost is visible
//
// Unlike FrameTimings' moving averages, this keeps every sample and reports percentiles.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace outland::engine {

class FrameBench {
public:
    // Simulation, Terrain, Foliage, World, Characters, then the rest (HUD, present, swap).
    static constexpr std::size_t stage_count = 6;
    static constexpr std::array<const char*, stage_count> stage_names{
        "sim", "terrain", "grass", "world", "bodies", "hud+present"};

    struct Stats { double mean{0}, p50{0}, p95{0}, p99{0}, max{0}; };

    static FrameBench from_environment() {
        FrameBench bench;
        const char* mode = std::getenv("OUTLAND_BENCH");
        if (!mode || !*mode || *mode == '0') return bench;
        bench.enabled_ = true;
        bench.royale_ = std::string(mode) == "royale";
        if (const char* s = std::getenv("OUTLAND_BENCH_SECONDS"); s && *s) bench.seconds_ = std::max(1.0, std::atof(s));
        if (const char* s = std::getenv("OUTLAND_BENCH_WARMUP"); s && *s) bench.warmup_ = std::max(0.0, std::atof(s));
        if (const char* s = std::getenv("OUTLAND_BENCH_UNCAPPED"); s && *s == '0') bench.uncapped_ = false;
        return bench;
    }
    static FrameBench for_test(double warmup, double seconds) {
        FrameBench bench; bench.enabled_ = true; bench.warmup_ = warmup; bench.seconds_ = seconds; return bench;
    }

    bool enabled() const { return enabled_; }
    bool royale() const { return royale_; }
    bool uncapped() const { return uncapped_; }
    // True once the run is over: the caller writes the report and leaves the loop.
    bool finished() const { return enabled_ && started_ && clock_ >= warmup_ + seconds_; }
    bool recording() const { return enabled_ && started_ && clock_ >= warmup_; }
    // Camera yaw offset for the slow full turn (radians); one turn over the measured time.
    float yaw(float base) const {
        if (!recording()) return base;
        return base + static_cast<float>((clock_ - warmup_) / seconds_ * 6.283185307179586);
    }

    // Called once the world is in play (not on the home screen).
    void start() { started_ = true; }
    // One frame: its wall time (seconds) and the CPU milliseconds of each stage.
    void frame(double frame_seconds, const std::array<double, stage_count>& stage_ms) {
        if (!enabled_ || !started_) return;
        const bool was_recording = recording();
        clock_ += frame_seconds;
        if (!was_recording) return;
        frames_.push_back(frame_seconds * 1000.0);
        for (std::size_t i = 0; i < stage_count; ++i) stages_[i].push_back(stage_ms[i]);
    }

    std::size_t samples() const { return frames_.size(); }
    static Stats stats(std::vector<double> values) {
        Stats out;
        if (values.empty()) return out;
        std::sort(values.begin(), values.end());
        double sum = 0; for (double v : values) sum += v;
        const auto at = [&](double q) { return values[std::min(values.size() - 1, static_cast<std::size_t>(q * static_cast<double>(values.size())))]; };
        out.mean = sum / static_cast<double>(values.size());
        out.p50 = at(.50); out.p95 = at(.95); out.p99 = at(.99); out.max = values.back();
        return out;
    }
    Stats frame_stats() const { return stats(frames_); }
    Stats stage_stats(std::size_t i) const { return stats(stages_[i]); }

    std::string report(const std::string& title) const {
        std::string out = "OUTLAND BENCH " + title + "\n";
        char line[200];
        const Stats f = frame_stats();
        std::snprintf(line, sizeof line, "frames %zu  avg fps %.1f  1%% low fps %.1f\n", frames_.size(),
            f.mean > 0 ? 1000.0 / f.mean : 0.0, f.p99 > 0 ? 1000.0 / f.p99 : 0.0);
        out += line;
        std::snprintf(line, sizeof line, "%-12s %8s %8s %8s %8s %8s\n", "ms", "mean", "p50", "p95", "p99", "max");
        out += line;
        const auto row = [&](const char* name, const Stats& s) {
            std::snprintf(line, sizeof line, "%-12s %8.2f %8.2f %8.2f %8.2f %8.2f\n", name, s.mean, s.p50, s.p95, s.p99, s.max);
            out += line;
        };
        row("frame", f);
        for (std::size_t i = 0; i < stage_count; ++i) row(stage_names[i], stage_stats(i));
        return out;
    }

private:
    bool enabled_{false}, royale_{false}, uncapped_{true}, started_{false};
    double seconds_{30}, warmup_{8}, clock_{0};
    std::vector<double> frames_;
    std::array<std::vector<double>, stage_count> stages_{};
};

}
