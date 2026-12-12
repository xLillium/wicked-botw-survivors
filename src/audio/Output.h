#pragma once
#include "Score.h"
#include <memory>

namespace wild::audio {
class Output {
    struct Stream;
    std::unique_ptr<Stream> stream;
    Listener listener;
    Packet discard;
public:
    Output();
    ~Output();
    bool open(bool silent=false);
    void update(const Session& game,float dt);
    void suspend(bool pause);
    float pulse() const { return listener.pulse; }
    uint64_t played() const;
};
} // namespace wild::audio
