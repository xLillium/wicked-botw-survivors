#pragma once
#include "render/Device.h"
#include "audio/Score.h"

namespace wild {
// Offline replay at one video frame per 60 Hz simulation step. A separate
// score instance advances from the same packets on the same timeline.
class Recording {
    static constexpr int samples=audio::rate/60;
    static_assert(audio::rate%60==0);
    HANDLE raw=nullptr;
    int skipped=0,total=0,sent=0;
    wi::vector<uint8_t> pixels;
    std::ofstream track;
    std::unique_ptr<audio::Score> score;
    audio::Listener listener;
public:
    void open(const std::filesystem::path& audioPath,int frames,int skip);
    void mix(const Session& game);
    void frame(const gfx::Texture& screen);
    void finish();
};
} // namespace wild
