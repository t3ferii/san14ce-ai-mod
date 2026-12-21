#pragma once
// The advisor overlay as the report sees it from another DLL (refactor s63c, 2026-12-16; docs/PACKAGE_RULES.md 1.17). Owned by
// shared-overlay: the overlay, its input and its faces stay in SAN14_Convenience.dll (native_advisor_overlay_bridge.inl fills the table),
// the report runs in SAN14F_advisor.dll (package_advisor_overlay.h gives the functions their old names there). Plain C only: the model
// crosses as pointers and counts that are valid during the call, and the overlay side copies it into its own Model.
#include <stddef.h>
#include <stdint.h>
#include <windows.h>
#include <string>
#include <vector>
#include "advisor_overlay_model.h"
struct ID3D11Texture2D;
namespace advisor_overlay_bridge {
struct Text {const wchar_t *at;uint32_t size;};
struct Chip {Text text;unsigned tone;};
struct Row {Text name,summary,day,detail,topic;const Chip *chips;uint32_t chip_count;unsigned person;bool unread,named,place,header;};
struct TextList {const Text *at;uint32_t count;};
struct ModelView {
    uint32_t size;
    Text adviser,title,body,note;
    unsigned unread,page,pages,generation,tickets,offers,offer_kind;
    bool collecting,open,city_list,offer,advice,settings;
    TextList names,cities;
    bool report,kinds;
    unsigned selected;
    TextList tabs,facts,records;
    const Row *rows;uint32_t row_count;
    Text detail_title,detail_caption,detail_body;
    int every_tab;
    unsigned skin;
    bool skins,estate,log_view;
};
struct Overlay {
    uint32_t size;
    void (__cdecl *start)();   // the shared overlay's own install (idempotent)
    bool (__cdecl *available)();
    bool (__cdecl *is_visible)();
    bool (__cdecl *publish)(const ModelView *next,bool show,bool accepted_input);   // next nullptr = the model handed over last; false = not taken
    void (__cdecl *forget)();
    unsigned (__cdecl *take)(unsigned *generation);
    void (__cdecl *toast)(const wchar_t *text);
    void (__cdecl *set_extended)(bool on);
    void (__cdecl *progress_flags)(bool show,bool clean,bool update_visible);
    void (__cdecl *player_context)(bool player);
    void (__cdecl *mask_report)(bool value);
    bool (__cdecl *set_duel)(bool on);
    unsigned (__cdecl *warm_glyphs)(const wchar_t *chars,uint32_t count,unsigned kinds);
    bool (__cdecl *captured)(int revision);
    void (__cdecl *request_portrait)(const float *rect,int revision);   // x, y, w, h
    void (__cdecl *offer_face)(ID3D11Texture2D *texture,int revision);   // takes the reference over
    bool (__cdecl *offer_face_pixels)(const unsigned char *pixels,size_t bytes,int revision);
    bool (__cdecl *offer_row_face)(ID3D11Texture2D *texture,unsigned person);   // true = took the reference over
    bool (__cdecl *offer_row_face_pixels)(const unsigned char *pixels,size_t bytes,unsigned person);
    bool (__cdecl *row_face_ready)(unsigned person);
    bool (__cdecl *row_face_busy)();
    long (__cdecl *row_view_first)();
    void (__cdecl *forget_row_faces)();
};
#ifndef SPLIT_PACKAGE
inline const Overlay *overlay=nullptr;   // core.runtime bridge_cell "advisor_overlay.table"
#endif
// The report's side: the arrays a view points at, kept by the caller for the call.
struct Flat {std::vector<Text> texts;std::vector<Chip> chips;std::vector<Row> rows;ModelView view;};
inline Text text(const std::wstring &s) {return {s.data(),static_cast<uint32_t>(s.size())};}
inline const ModelView *flatten(const briefing_overlay::Model &m,Flat &f) {
    f.texts.clear();f.chips.clear();f.rows.clear();
    size_t chips=0;for(const auto &r:m.rows)chips+=r.chips.size();
    f.texts.reserve(m.names.size()+m.cities.size()+m.tabs.size()+m.facts.size()+m.records.size());f.chips.reserve(chips);f.rows.reserve(m.rows.size());   // no move below
    const auto list=[&f](const std::vector<std::wstring> &from) {
        const size_t first=f.texts.size();for(const auto &s:from)f.texts.push_back(text(s));
        return TextList{f.texts.data()+first,static_cast<uint32_t>(from.size())};
    };
    for(const auto &r:m.rows) {
        const size_t first=f.chips.size();for(const auto &c:r.chips)f.chips.push_back({text(c.text),c.tone});
        f.rows.push_back({text(r.name),text(r.summary),text(r.day),text(r.detail),text(r.topic),f.chips.data()+first,static_cast<uint32_t>(r.chips.size()),
            r.person,r.unread,r.named,r.place,r.header});
    }
    f.view={sizeof(ModelView),text(m.adviser),text(m.title),text(m.body),text(m.note),m.unread,m.page,m.pages,m.generation,m.tickets,m.offers,m.offer_kind,
        m.collecting,m.open,m.city_list,m.offer,m.advice,m.settings,list(m.names),list(m.cities),m.report,m.kinds,m.selected,list(m.tabs),list(m.facts),list(m.records),
        f.rows.data(),static_cast<uint32_t>(f.rows.size()),text(m.detail_title),text(m.detail_caption),text(m.detail_body),m.every_tab,m.skin,m.skins,m.estate,m.log_view};
    return &f.view;
}
// The report hands its model over every frame; only a changed one is copied across. last = what the overlay side was given.
struct Sender {
    SRWLOCK lock=SRWLOCK_INIT;   // the frame and the progress thread both publish; the overlay side's copy is written under it too
    briefing_overlay::Model last;Flat flat;bool given=false;
    void send(const Overlay &to,const briefing_overlay::Model &next,bool show,bool accepted_input) {
        AcquireSRWLockExclusive(&lock);
        try {
            if(given && fields(next)==fields(last))to.publish(nullptr,show,accepted_input);
            else {
                given=false;last=next;
                given=to.publish(flatten(last,flat),show,accepted_input);
            }
        } catch(...) {given=false;}   // out of memory: the overlay keeps what it shows
        ReleaseSRWLockExclusive(&lock);
    }
};
// The overlay's side.
inline void rebuild(const ModelView &v,briefing_overlay::Model &m) {
    const auto put=[](std::wstring &to,const Text &from) {if(from.size)to.assign(from.at,from.size);else to.clear();};
    const auto list=[&put](std::vector<std::wstring> &to,const TextList &from) {to.resize(from.count);for(uint32_t i=0;i<from.count;++i)put(to[i],from.at[i]);};
    put(m.adviser,v.adviser);put(m.title,v.title);put(m.body,v.body);put(m.note,v.note);
    m.unread=v.unread;m.page=v.page;m.pages=v.pages;m.generation=v.generation;m.tickets=v.tickets;m.offers=v.offers;m.offer_kind=v.offer_kind;
    m.collecting=v.collecting;m.open=v.open;m.city_list=v.city_list;m.offer=v.offer;m.advice=v.advice;m.settings=v.settings;
    list(m.names,v.names);list(m.cities,v.cities);m.report=v.report;m.kinds=v.kinds;m.selected=v.selected;
    list(m.tabs,v.tabs);list(m.facts,v.facts);list(m.records,v.records);
    m.rows.resize(v.row_count);
    for(uint32_t i=0;i<v.row_count;++i) {
        const Row &from=v.rows[i];auto &to=m.rows[i];
        put(to.name,from.name);put(to.summary,from.summary);put(to.day,from.day);put(to.detail,from.detail);put(to.topic,from.topic);
        to.chips.resize(from.chip_count);for(uint32_t k=0;k<from.chip_count;++k){put(to.chips[k].text,from.chips[k].text);to.chips[k].tone=from.chips[k].tone;}
        to.person=from.person;to.unread=from.unread;to.named=from.named;to.place=from.place;to.header=from.header;
    }
    put(m.detail_title,v.detail_title);put(m.detail_caption,v.detail_caption);put(m.detail_body,v.detail_body);m.every_tab=v.every_tab;m.skin=v.skin;m.skins=v.skins;m.estate=v.estate;m.log_view=v.log_view;
}
}
