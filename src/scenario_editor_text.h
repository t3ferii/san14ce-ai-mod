#pragma once
// Scenario editor, te1223: the free text of an edit (trait description, tactic name and description, officer names, biography).
// An op holds three numbers, so its c is the number of the text in a list that only grows (0 = no text): undo, the keyed replacement and the
// comparison of a save with its scenario work on texts as on numbers, and a pointer into the list stays good for the life of the process.
// Written to a file as "text <a> <b> <the text>". Included by scenario_editor_model.h only.
#include <memory>
#include <mutex>
#include <unordered_map>
#include <string>
#include <vector>
namespace sedit {
// b of a Text op. a = the trait, the tactic, the officer, the 국호, the policy, the 주 or the 지역이점.
enum TextKind:unsigned {TextTraitDesc=1,TextTacticName=2,TextTacticDesc=3,TextBio=4,TextSurname=5,TextGiven=6,TextStyle=7,
    TextKingdomName=8,TextPolicyName=9,TextPolicyDesc=10,TextStateName=11,TextGeoName=12,TextKingdomDesc=13,TextScenicName=14,
    TextShipName=15,TextShipShort=16,TextShipDesc=17,TextNavyDesc=18,TextKinds=19};   // map1224-20, 22: a = the 국호, the policy; 30: the 주, the 지역이점; 85: the 명승지
inline unsigned text_limit(unsigned kind) {static const unsigned n[TextKinds]={0,50,4,150,300,6,6,2,3,5,45,4,4,50,6,6,2,40,45};return kind<TextKinds?n[kind]:0;}
inline bool officer_text(unsigned kind) {return kind>=TextBio && kind<=TextStyle;}
inline bool officer_name_text(unsigned kind) {return kind>=TextSurname && kind<=TextStyle;}
struct TextPool {
    std::mutex lock;std::vector<std::unique_ptr<const std::wstring>> list;std::unordered_map<std::wstring,uint32_t> at;
    static TextPool &get() {static TextPool *p=new TextPool;return *p;}   // never destroyed: hooks may still ask while the process ends
};
inline uint32_t intern_text(const std::wstring &s) {
    TextPool &p=TextPool::get();std::lock_guard<std::mutex> hold(p.lock);
    const auto i=p.at.find(s);if(i!=p.at.end())return i->second;
    p.list.emplace_back(new std::wstring(s));const uint32_t id=static_cast<uint32_t>(p.list.size());p.at.emplace(s,id);return id;
}
inline const std::wstring &text_of(uint32_t id) {
    static const std::wstring none;TextPool &p=TextPool::get();std::lock_guard<std::mutex> hold(p.lock);
    return id && id<=p.list.size()?*p.list[id-1]:none;
}
inline bool text_known(uint32_t id) {TextPool &p=TextPool::get();std::lock_guard<std::mutex> hold(p.lock);return id && id<=p.list.size();}
// One line of a file: \ and the line break are written as \\ and \n; other control characters do not go in.
inline std::wstring text_to_line(const std::wstring &s) {std::wstring o;for(wchar_t c:s) {if(c==L'\\')o+=L"\\\\";else if(c==L'\n')o+=L"\\n";else if(c>=32)o+=c;}return o;}
inline std::wstring text_from_line(const std::wstring &s) {
    std::wstring o;
    for(size_t i=0;i<s.size();++i) {if(s[i]==L'\\' && i+1<s.size()) {++i;o+=s[i]==L'n'?L'\n':s[i];}else if(s[i]>=32)o+=s[i];}
    return o;
}
}
