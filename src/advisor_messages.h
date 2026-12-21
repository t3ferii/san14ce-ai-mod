// The adviser's short messages (user 2026-12-18 skin1218-8/9): one at a time, the words come out letter by letter, a click shows the
// whole message and the next click goes on to the next one. No Windows calls and no drawing: the caller passes GetTickCount64().
#pragma once
#include <algorithm>
#include <deque>
#include <string>
namespace advisor_messages {
inline constexpr unsigned long long kLetterMs=36,   // 28 letters a second
    kHoldMs=6000,                                   // reading time after the last letter, also when another message waits (user: 5-7 s)
    kFadeMs=500,kStepMs=250;                        // the clock runs only while frames are drawn: a long frame counts this much at most
inline constexpr size_t kWaiting=8;                 // more than this: the oldest waiting message goes
inline constexpr unsigned kGroupShift=24;           // toast_for's ms: the top byte is a group (below), the rest the reading time
struct Typing {
    unsigned long long age=0,last=0,done_at=0;size_t length=0;
    void start(size_t letters,unsigned long long now){age=0;last=now;length=letters;done_at=letters*kLetterMs;}
    void advance(unsigned long long now,bool held){if(now>last && !held)age+=(std::min)(now-last,kStepMs);last=now;}
    bool done() const {return age>=done_at;}
    size_t shown() const {return done()?length:(std::min)(length,static_cast<size_t>(age/kLetterMs)+1);}
    unsigned long long rest() const {return done()?age-done_at:0;}
    void finish(){if(!done())done_at=age;}
};
struct Queue {
    struct Item {std::wstring text;unsigned long long hold;unsigned group;};
    std::deque<Item> items;Typing typing;unsigned serial=0;   // serial: changes with the message on screen, so a click never falls on the next one
    bool empty() const {return items.empty();}
    const std::wstring &text() const {return items.front().text;}
    void clear(){items.clear();++serial;}
    void begin(unsigned long long now){++serial;if(!items.empty())typing.start(items.front().text.size(),now);}
    // A message of a group (an on/off button) takes the place of the group's older ones, the one on screen too. The same words are not repeated.
    void push(const std::wstring &text,unsigned long long hold,unsigned group,unsigned long long now) {
        if(text.empty())return;
        if(group && !items.empty()) {
            items.erase(std::remove_if(items.begin()+1,items.end(),[&](const Item &i){return i.group==group;}),items.end());
            if(items.front().group==group) {const bool same=items.front().text==text;items.front()={text,hold,group};if(!same)begin(now);return;}
        }
        for(const Item &i:items)if(i.text==text)return;
        if(items.size()>kWaiting)items.erase(items.begin()+1);
        items.push_back({text,hold,group});if(items.size()==1)begin(now);
    }
    unsigned long long hold() const {return items.size()>1?kHoldMs:(std::max)(kHoldMs,items.front().hold);}
    void next(unsigned long long now){if(!items.empty())items.pop_front();begin(now);}
    void advance(unsigned long long now,bool held){if(items.empty())return;typing.advance(now,held);if(typing.done() && typing.rest()>=hold())next(now);}
    void click(unsigned long long now){if(items.empty())return;if(typing.done())next(now);else typing.finish();}
    float alpha() const {   // the last message fades; one that gives way to the next does not
        if(items.size()!=1 || !typing.done())return 1;
        const unsigned long long rest=typing.rest(),end=hold();return rest+kFadeMs<=end?1.0f:rest>=end?0.0f:static_cast<float>(end-rest)/kFadeMs;
    }
};
}
