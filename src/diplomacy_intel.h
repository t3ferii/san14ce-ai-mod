#pragma once
#include <cmath>
#include <cstdint>

// 2026-10-26 user: incoming computer diplomacy, one last reply (over-investment archived 2026-12-07).
namespace diplomacy_intel_core {
inline int probability(int score) {return score<0?0:score>100?100:score;}
struct Round {
    bool extra=false,done=false,deferred=false;
    bool defer(bool feature_on,bool incoming,bool fixed) {
        if(!feature_on || !incoming || fixed || extra || done)return false;
        deferred=true;return true;
    }
    bool reopen() {if(!deferred || extra || done)return false;deferred=false;extra=true;return true;}
    void finish() {deferred=false;extra=false;done=true;}
};
}
