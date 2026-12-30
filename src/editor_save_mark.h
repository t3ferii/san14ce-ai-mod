#pragma once
// The scenario editor's file beside a save (<game>\AI_TacticsMod\data\scenario_editor\saves\<name>_<hash>.mark): its name, and the one question
// another DLL asks of it. SAN14_ScenarioEditor.dll writes and reads the file; native_save_limits.inl (SAN14_Convenience.dll) only looks whether
// the save needs the editor (audit1226-13, S1). No state, plain functions: each DLL may have its own copy.
#include <stdint.h>
#include <stdlib.h>
#include <string>
namespace editor_mark {
// The path in the original's load/save context +0x50 (MSVC std::string: buffer or pointer, size +0x60, capacity +0x68), filled by 337D00 / 337FE0.
inline std::string context_path(const uint8_t *ctx) {
    if(!ctx)return {};
    const uint64_t size=*reinterpret_cast<const uint64_t *>(ctx+0x60),cap=*reinterpret_cast<const uint64_t *>(ctx+0x68);
    if(!size || size>=1024 || cap<size)return {};
    const char *p=cap>15?*reinterpret_cast<const char *const *>(ctx+0x50):reinterpret_cast<const char *>(ctx+0x50);
    return p?std::string(p,static_cast<size_t>(size)):std::string();
}
inline std::wstring file_name(const std::string &save) {
    unsigned long long hash=1469598103934665603ull;
    for(char c:save) {char l=(c>='A' && c<='Z')?static_cast<char>(c+32):(c=='/'?'\\':c);hash=(hash^static_cast<unsigned char>(l))*1099511628211ull;}
    const size_t slash=save.find_last_of("\\/");const std::string last=slash==std::string::npos?save:save.substr(slash+1);
    std::wstring name;
    for(char c:last) {if(name.size()>=48)break;name+=((c>='0' && c<='9') || (c>='A' && c<='Z') || (c>='a' && c<='z') || c=='.' || c=='-' || c=='_')?static_cast<wchar_t>(c):L'_';}
    static const wchar_t digit[]=L"0123456789ABCDEF";
    name+=L'_';for(int i=60;i>=0;i-=4)name+=digit[(hash>>i)&15u];
    return name+L".mark";
}
// Cities and gates behind the original's 61 are not in the save itself: without the editor its officers and troops stand in places that do not
// exist. Lines "basecreate <number, kind and wall in one> ..." and "basefound <number> ..." (sedit::serialize).
inline bool needs_editor(const std::string &text) {
    for(size_t at=0;at<text.size();) {
        size_t end=text.find('\n',at);if(end==std::string::npos)end=text.size();
        for(const char *word:{"basecreate ","basefound "}) {
            const size_t n=std::char_traits<char>::length(word);
            if(end-at>n && !text.compare(at,n,word) && (strtoul(text.c_str()+at+n,nullptr,10)&0xFFu)>61)return true;
        }
        at=end+1;
    }
    return false;
}
}
