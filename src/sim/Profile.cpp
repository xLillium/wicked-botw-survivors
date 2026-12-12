#include "Profile.h"
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#endif

namespace wild {
const std::array<Upgrade,6> upgrades={{
    {"Heart Vessel","+10 maximum health",{25,60,115,190,290}},
    {"Ancient Edge","+6% relic damage",{30,70,130,215,325}},
    {"Traveler's Boots","+4% movement speed",{25,60,115,190,290}},
    {"Stamina Vessel","+12 stamina and +8% recovery",{20,50,100,170,260}},
    {"Magnet Charm","+10% pickup radius",{20,50,100,170,260}},
    {"Rupee Seeker","+15% rupees earned",{35,80,150,240,360}}
}};
int Profile::unlocked() const {
    return int(std::count_if(codex.begin(),codex.end(),[](auto& e){return e.found;}));
}
Bonuses Profile::bonuses() const {
    return {10*ranks[0],12*ranks[3],1+.06*ranks[1],1+.04*ranks[2],1+.08*ranks[3],1+.1*ranks[4],1+.15*ranks[5]};
}
int Profile::price(int i) const {
    return i<0 || i>=6 || ranks[i]>=5 ? -1 : upgrades[i].cost[ranks[i]];
}
int Profile::spent() const {
    int sum=0;
    for(int i=0;i<6;++i) for(int j=0;j<ranks[i];++j) sum+=upgrades[i].cost[j];
    return sum;
}
bool Profile::buy(int i) {
    int cost=price(i);
    if(cost<0 || rupees<cost) return false;
    rupees-=cost;
    ++ranks[i];
    return true;
}
int Profile::refund() {
    int amount=spent();
    ranks.fill(0);
    rupees+=amount;
    return amount;
}

namespace {
uint32_t checksum(const std::string& s) {
    uint32_t value=2166136261u;
    for(unsigned char c:s) value=(value^c)*16777619u;
    return value;
}
}
std::string Profile::serialize() const {
    std::ostringstream data;
    data<<"Wildsong 2\n"<<rupees<<' '<<lifetime<<' '<<runs<<' '<<victories<<' '<<bestSeconds<<' '<<bestKills<<'\n';
    for(int r:ranks) data<<r<<' ';
    data<<'\n';
    for(auto& e:codex) data<<e.found<<' '<<e.count<<' ';
    auto& a=settings;
    data<<'\n'<<a.quality<<' '<<a.music<<' '<<a.effects<<' '<<a.shake<<' '<<a.mute<<' '
        <<a.calm<<' '<<a.lowFlash<<' '<<a.vsync<<' '<<a.numbers<<' '<<a.fullscreen<<' '<<a.frameLimit<<'\n';
    auto payload=data.str();
    return payload+"#"+std::to_string(checksum(payload))+"\n";
}
bool Profile::parse(const std::string& data) {
    if(data.size()>4096) return false;
    auto split=data.rfind('#');
    if(split==std::string::npos) return false;
    auto payload=data.substr(0,split);
    if(data.substr(split+1)!=std::to_string(checksum(payload))+"\n") return false;
    Profile p;
    std::istringstream input(payload);
    std::string magic;
    int version=0;
    input>>magic>>version;
    if(magic!="Wildsong" || version!=2) return false;
    input>>p.rupees>>p.lifetime>>p.runs>>p.victories>>p.bestSeconds>>p.bestKills;
    for(int n:{p.rupees,p.lifetime,p.runs,p.victories,p.bestSeconds,p.bestKills}) if(n<0 || n>1000000000) return false;
    if(p.victories>p.runs) return false;
    for(auto& r:p.ranks) if(!(input>>r) || r<0 || r>5) return false;
    for(auto& e:p.codex) if(!(input>>e.found>>e.count) || e.count<0 || e.count>1000000000) return false;
    p.codex[0].found=true;
    auto& a=p.settings;
    if(!(input>>a.quality>>a.music>>a.effects>>a.shake>>a.mute>>a.calm>>a.lowFlash>>a.vsync>>a.numbers>>a.fullscreen)) return false;
    if(a.quality<0 || a.quality>2 || std::min({a.music,a.effects,a.shake})<0 || std::max({a.music,a.effects,a.shake})>100) return false;
    // Older v2 profiles end at the fullscreen flag.
    input>>std::ws;
    if(!input.eof()) {
        if(!(input>>a.frameLimit)) return false;
        if(std::find(frameLimits.begin(),frameLimits.end(),a.frameLimit)==frameLimits.end()) return false;
        input>>std::ws;
        if(!input.eof()) return false;
    }
    if(p.rupees+p.spent()!=p.lifetime) return false;
    *this=p;
    return true;
}
bool Profile::load(const std::filesystem::path& file) {
    auto backup=file;
    backup+=".bak";
    for(auto& path:{file,backup}) {
        std::ifstream in(path,std::ios::binary|std::ios::ate);
        if(!in || in.tellg()<1 || in.tellg()>4096) continue;
        std::string data(size_t(in.tellg()),'\0');
        in.seekg(0);
        if(in.read(data.data(),data.size()) && parse(data)) return true;
    }
    return false;
}
bool Profile::save(const std::filesystem::path& file) const {
    if(file.empty()) return false;
    std::error_code ec;
    if(file.has_parent_path()) std::filesystem::create_directories(file.parent_path(),ec);
    if(ec) return false;
    auto temp=file,backup=file;
    temp+=".tmp"; backup+=".bak";
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    out<<serialize();
    out.close();
    if(!out) return false;
    Profile before;
    std::ifstream previous(file,std::ios::binary|std::ios::ate);
    if(previous && previous.tellg()>0 && previous.tellg()<=4096) {
        std::string contents(size_t(previous.tellg()),'\0');
        previous.seekg(0);
        previous.read(contents.data(),contents.size());
        previous.close();
        if(before.parse(contents)) std::filesystem::copy_file(file,backup,std::filesystem::copy_options::overwrite_existing,ec);
    }
    previous.close();
#ifdef _WIN32
    return MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
    std::filesystem::rename(temp,file,ec);
    return !ec;
#endif
}
void RunLedger::begin(const Profile& p) {
    *this=RunLedger{};
    percent=100+15*p.ranks[5];
}
bool RunLedger::observe(Profile& p,const World& w) {
    auto old=discovered;
    auto unlock=[&](int i) {
        if(!p.codex[i].found) discovered|=1u<<i;
        p.codex[i].found=true;
    };
    auto equip=[&](int i) {
        if(!(equipped&(1u<<i))) { equipped|=1u<<i; ++p.codex[i].count; unlock(i); }
    };
    for(auto r:w.order) {
        equip(int(r));
        if(w.slot(r).evolved) equip(6+int(r));
    }
    for(auto b:w.blessingOrder) equip(12+int(b));
    for(auto& e:w.foes) unlock(18+int(e.kind));
    if(lastBatch!=w.batch) {
        lastBatch=w.batch;
        for(auto& e:w.events) {
            if(e.type==Effect::Kill) { unlock(18+int(e.foe)); ++p.codex[18+int(e.foe)].count; }
            if(e.type==Effect::BossKill) ++bosses;
        }
    }
    return old!=discovered;
}
int RunLedger::settle(Profile& p,const World& w) {
    if(settled && (!w.endless || w.ticks<=settledThrough)) return 0;
    observe(p,w);
    Rewards old=reward;
    int shrines=0;
    for(auto& a:w.shrines) if(a.status==Shrine::Purified) ++shrines;
    bool won=w.phase==Phase::Victory || w.endless;
    auto pay=[&](int x){return (x*percent+50)/100;};
    reward={pay(w.hero.kills/4),pay(w.ticks/600),pay(12*shrines),pay(25*std::max(bosses,int(won))),won?pay(50):0};
    // A continuation has already paid for the first Warden and victory.
    // Subtract rounded totals so even the store multiplier stays exact.
    credit={reward.kills-old.kills,reward.time-old.time,reward.shrines-old.shrines,
        reward.bosses-old.bosses,reward.victory-old.victory};
    bestKills=w.hero.kills>p.bestKills;
    bestTime=w.ticks/60>p.bestSeconds;
    p.rupees+=credit.total(); p.lifetime+=credit.total();
    if(!settled) { ++p.runs; if(won) ++p.victories; }
    p.bestKills=std::max(w.hero.kills,p.bestKills);
    p.bestSeconds=std::max(w.ticks/60,p.bestSeconds);
    settledThrough=w.ticks;
    settled=true;
    return credit.total();
}
} // namespace wild
