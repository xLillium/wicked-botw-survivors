#pragma once
#include "Simulation.h"
#include <filesystem>

namespace wild {
struct Upgrade {
    const char* name;
    const char* effect;
    std::array<int,5> cost;
};
extern const std::array<Upgrade,6> upgrades;
inline constexpr std::array<int,7> frameLimits={60,90,120,144,165,240,0};
struct Settings {
    int quality=2, music=65, effects=80, shake=80;
    bool mute=false, calm=false, lowFlash=false, vsync=false, numbers=true, fullscreen=false;
    int frameLimit=165;
};
struct Rewards {
    int kills=0,time=0,shrines=0,bosses=0,victory=0;
    int total() const { return kills+time+shrines+bosses+victory; }
};
struct Entry {
    bool found=false;
    int count=0;
};
struct Profile {
    int rupees=0, lifetime=0, runs=0, victories=0, bestSeconds=0, bestKills=0;
    std::array<int,6> ranks{};
    std::array<Entry,24> codex{};
    Settings settings;
    Profile() { codex[0].found=true; }
    int unlocked() const;
    Bonuses bonuses() const;
    int price(int index) const;
    int spent() const;
    bool buy(int index);
    int refund();
    bool load(const std::filesystem::path& file);
    bool save(const std::filesystem::path& file) const;
    std::string serialize() const;
    bool parse(const std::string& data);
};

// One ledger covers the initial victory and any continuation into Endless.
struct RunLedger {
    Rewards reward,credit; // Running total and the most recent deposit, respectively.
    uint32_t discovered=0;
    bool settled=false,bestTime=false,bestKills=false;
    int discoveries() const {
        int count=0;
        for(auto bits=discovered;bits;bits&=bits-1) ++count;
        return count;
    }
    void begin(const Profile& profile);
    bool observe(Profile& profile,const World& world);
    int settle(Profile& profile,const World& world);
private:
    uint64_t lastBatch=~uint64_t(0);
    uint32_t equipped=0;
    int bosses=0, percent=100, settledThrough=-1;
};
} // namespace wild
