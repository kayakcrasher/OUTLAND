#include "outland/game/lan/OpeningSong.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace outland::game::lan {

float OpeningSong::join_at() {
    const float cuts = .2F * static_cast<float>(Opening::shots().size() - 1);   // (each is held in the black a moment)
    return std::max(0.0F, big_part - (Opening::length() - Opening::shots().back().seconds + Opening::lettering + cuts));
}

float OpeningSong::in_last_shot(float seconds) { return std::max(0.0F, big_part - Opening::lettering + seconds); }

void OpeningSong::stop() {
    if (music_.stream.buffer) {StopMusicStream(music_); UnloadMusicStream(music_);}
    music_ = {};
    level_ = 0;
    tried_ = behind_ = false;
}

void OpeningSong::update(const Opening& film, float dt, float volume) {
    const bool wanted = film.begun();
    if (!wanted && !tried_) return;
    if (wanted && !tried_ && IsAudioDeviceReady()) {
        tried_ = true;
        const std::string packaged = std::string(GetApplicationDirectory()) + file;
        const std::string path = FileExists(packaged.c_str()) ? packaged : file;
        if (!FileExists(path.c_str())) return;
        // A long buffer: the frames behind a cut's black load a town, and the song plays on through them.
        SetAudioStreamBufferSizeDefault(16384);
        music_ = LoadMusicStream(path.c_str());
        SetAudioStreamBufferSizeDefault(0);
        if (!music_.stream.buffer) {music_ = {}; return;}
        music_.looping = false;
        SetMusicVolume(music_, 0);
        PlayMusicStream(music_);
        SeekMusicStream(music_, join_at());
    }
    dt = std::clamp(dt, 0.0F, .1F);
    // The last cut: if the film has fallen behind the song, the song sinks into the black and comes
    // back up with the sea, where it should be.
    if (wanted && film.last_shot() && music_.stream.buffer) {
        if (film.time() <= 0) {
            if (std::abs(GetMusicTimePlayed(music_) - in_last_shot(0)) > slack) behind_ = true;
        } else if (behind_) {
            behind_ = false;
            StopMusicStream(music_);   // (what is already in the buffer goes too)
            PlayMusicStream(music_);
            SeekMusicStream(music_, in_last_shot(film.time()));
        }
    }
    level_ = std::clamp(behind_ ? level_ - dt / .4F : level_ + (wanted ? dt / fade_in : -dt / fade_out), 0.0F, 1.0F);
    if (!wanted && level_ <= 0) {stop(); return;}
    if (!music_.stream.buffer) return;
    SetMusicVolume(music_, level_ * level_ * std::clamp(volume, 0.0F, 1.0F));
    UpdateMusicStream(music_);
}

}
