#pragma once
#include "game/Session.h"
#include "render/Camera.h"

namespace wild {
// A real journey driven exclusively through Session actions and movement.
// The tour may persist screenshots but never opens the player's profile.
class Tour {
    std::filesystem::path folder;
    std::ofstream table;
    uint64_t taken=0;
    int active=0,framed=0,encounters=0,visible=0,arrival=0,lastBoss=0;
    int victories=0,stalkers=0,drafts=0,shrines=0,evolutions=0,firstClear=0;
public:
    void open(const std::filesystem::path& destination);
    void visit(const Session& game,int frame,const gfx::Texture& screen,const gfx::Camera& cam);
    void finish(const Session& game);
};
} // namespace wild
