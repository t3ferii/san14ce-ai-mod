// 등용 조언 (hireadv1218, user 2026-12-18 「군사보고 초상화가 마우스를 일정거리와 딜레이를 두고 따라다녀」): where the adviser's head and his words
// stand while an officer window of the recruit screen is open. Design pixels (1920 x 1080); no Windows calls and no drawing.
#pragma once
#include <algorithm>
#include <cmath>
#include "advisor_briefing.h"
namespace advisor_companion {
using advisor_briefing_core::Rect;using advisor_briefing_core::bounded;
inline constexpr float kHead=44,kGap=150,kSpace=10,kWidest=560;
inline constexpr double kDelay=.30;   // seconds to come two thirds of the way
// The head stays inside the area, kGap away from the pointer, and arrives late. With the pointer inside the area (still) it stands still, so the
// words can be read and the buttons pressed.
struct Follow {
    float x=0,y=0;bool placed=false;
    void advance(Rect area,bool still,bool pointed,float px,float py,double dt) {
        const float x0=area.x+kHead,x1=(std::max)(x0,area.x+area.w-kHead),y0=area.y+kHead,y1=(std::max)(y0,area.y+area.h-kHead);
        if(!placed){placed=true;x=x0;y=pointed?bounded(py,y0,y1):y0;return;}
        float tx=x,ty=y;
        if(pointed && !still) {
            float dx=x-px,dy=y-py,away=std::sqrt(dx*dx+dy*dy);if(away<1){dx=1;dy=0;away=1;}
            tx=px+dx/away*kGap;ty=py+dy/away*kGap;
        }
        const float k=static_cast<float>(1-std::exp(-(std::min)(dt,.1)/kDelay));
        x=bounded(x+(bounded(tx,x0,x1)-x)*k,x0,x1);y+=(bounded(ty,y0,y1)-y)*k;   // longer words ask for more room: he goes up to make it, no jump
    }
};
// A low area has the words beside the head, a high one under it.
inline bool beside(Rect area){return area.h<320;}
inline float box_width(Rect area){return beside(area)?(std::min)(kWidest+120,area.w-2*kHead-kSpace):(std::min)(kWidest,area.w);}
inline Rect box(Rect area,float hx,float hy,float h) {
    const float w=box_width(area);
    if(beside(area)) {
        const bool right=hx+kHead+kSpace+w<=area.x+area.w;
        const float x=right?hx+kHead+kSpace:(std::max)(area.x,hx-kHead-kSpace-w);
        return {x,bounded(hy-h/2,area.y,(std::max)(area.y,area.y+area.h-h)),w,h};
    }
    return {bounded(hx-w/2,area.x,area.x+area.w-w),bounded(hy+kHead+kSpace,area.y,(std::max)(area.y,area.y+area.h-h)),w,h};
}
// Where the head may stand so that words of that height fit: left of them in a low area, over them in a high one.
inline Rect head_area(Rect area,float words) {
    if(beside(area))return {area.x,area.y,(std::max)(2*kHead,area.w-box_width(area)-kSpace),area.h};
    return {area.x,area.y,area.w,(std::max)(2*kHead,area.h-words-kSpace)};
}
inline Rect button(Rect b,bool accept){return {b.x+b.w-(accept?236.0f:120.0f),b.y+b.h-52,104,38};}
}
