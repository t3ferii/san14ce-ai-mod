// Portraits for the scenario editor (user 2026-12-19 baseid-69·77: 초상화 줄). Included by scenario_editor_ui.inl inside namespace panel. Own worker, as in native_advisor_briefing.inl (that one lives in another DLL): it reads the original archive 0002\ScreenLayout.rdb and
// 0005\*.bin through the pure functions of advisor_face_files.h. Files are only read; no game memory, no game function on the worker.
#include "face_reader.inl"
constexpr unsigned ArtCut=faces_read::ItemFace*2,ArtLetter=faces_read::ItemFace*3;   // + tactic: its pictures of the original (map1224-62)
constexpr unsigned ArtShelf=faces_read::ItemFace*4;   // + place: a picture inside an .s14art, without a number of this PC (artmix1226, share::board)
namespace faces_read {
static bool tactic_page(const std::uint8_t *g,size_t n,unsigned page,std::vector<std::uint8_t> &px) {   // any size, whole, in the middle of the square
    art::Image from;if(!art::read_page(g,n,page,from))return false;
    px.clear();
    if(from.w>=from.h*3) {   // map1225-8: a writing keeps its width: 192 x 48 in the room of the large picture; one byte more says so
        const art::Image wide=art::fitted(from,face_files::kLarge*2,face_files::kLarge/2,face_files::kLarge*2,false),low=art::fitted(from,face_files::kSmall,face_files::kSmall,face_files::kSmall,false);
        px=wide.px;px.insert(px.end(),low.px.begin(),low.px.end());px.push_back(1);return px.size()==face_files::kPixelBytes+1;
    }
    for(const unsigned side:{face_files::kLarge,face_files::kSmall}) {const art::Image s=art::fitted(from,side,side,side,false);px.insert(px.end(),s.px.begin(),s.px.end());}
    return px.size()==face_files::kPixelBytes;
}
static void tactic_index(const std::map<std::uint32_t,const face_files::Entry *> &textures) {
    for(unsigned id=1;id<=tactic_pictures::Count;++id)for(unsigned k=0;k<2;++k) {
        const std::uint32_t key=k?tactic_pictures::table[id-1].letter:tactic_pictures::table[id-1].cut;const auto e=key?textures.find(key):textures.end();if(e==textures.end())continue;
        Spot s;s.bank=e->second->bank;s.sub=e->second->sub;s.offset=e->second->offset;s.size=e->second->size;s.page=k;index[(k?ArtLetter:ArtCut)+id]=s;
    }
}
// edui1228-6, -23: the pictures of the original formations (000_cmn_icon_jin_*, sedit::form_icon_number), read once by the worker; the editor shows them beside the ones a formation of the player's can have.
static art::Image form_icon[sedit::FormPlaces];static volatile LONG form_icons;   // 1 = there, and never touched again
static void form_table(const std::vector<face_files::Entry> &entries) {
    using namespace face_files;
    for(const std::uint32_t name_table:{0xfea5f28cu,0xd23d4956u}) {   // as group_board_panel.h: 1..14, 15
    const Entry *table=nullptr,*g1t=nullptr;
    for(const Entry &e:entries)if(e.body && e.type==kTypeSprite && e.ktid==name_table) {table=&e;break;}
    if(table)for(const Entry &e:entries)if(e.body && e.type==kTypeG1T && e.bank==table->bank && e.sub==table->sub && table->offset>=e.offset+e.size && table->offset-(e.offset+e.size)<16) {g1t=&e;break;}
    std::vector<std::uint8_t> raw,plain;
    if(!g1t || !read(bank(table->bank,table->sub),table->offset,table->size,raw) || !decompress_entry(raw.data(),raw.size(),plain) || !read(bank(g1t->bank,g1t->sub),g1t->offset,g1t->size,raw))continue;
    for(unsigned n=1;n<sedit::FormPlaces;++n) {
        const unsigned icon=sedit::form_icon_number(n);if((icon==15)!=(name_table==0xd23d4956u))continue;
        Cell c;art::Image &o=form_icon[n];const std::string name="000_cmn_icon_jin_"+std::to_string(icon);
        if(!sprite_cell(plain.data(),plain.size(),name.c_str(),c) || !cell_from_g1t_entry(raw.data(),raw.size(),c,o.px,o.w,o.h) || !o.w || !o.h || o.px.size()!=static_cast<size_t>(o.w)*o.h*4)o=art::Image{};
    }
    }
    InterlockedExchange(&form_icons,1);
}
// ---- edit frame
struct Head {std::vector<std::uint8_t> px;unsigned used=0;bool asked=false,none=false;ULONGLONG at=0;};
static ULONGLONG RetryMs=2000;static std::unordered_map<unsigned,Head> heads;static unsigned serial,arrived;   // arrived: goes into the keys of what shows faces
static bool shelf_bytes(unsigned picture,std::vector<std::uint8_t> &z) {return picture>=ArtShelf && share::board_bytes(picture-ArtShelf,z);}
static void begin() {shared_path=&share::reader_path;shared_bytes=&shelf_bytes;other_page=&tactic_page;more_index=&tactic_index;more_tables=&form_table;start();}
static const std::uint8_t *get(unsigned face) {   // RGBA: 96 x 96, then 48 x 48; nullptr = not here (yet)
    begin();
    if(!face || face==sedit::FaceNone)return nullptr;
    Head &h=heads[face];h.used=++serial;
    if(h.none && own_face(face) && GetTickCount64()-h.at>RetryMs)h.asked=false;   // audit1226-8: the player may put the file in while this page is open
    if(!h.asked) {h.asked=true;h.at=GetTickCount64();AcquireSRWLockExclusive(&guard);wanted.push_back(face);ReleaseSRWLockExclusive(&guard);
#ifndef SEDIT_HARNESS
        if(wake)SetEvent(wake);
#endif
    }
    return h.px.empty()?nullptr:h.px.data();
}
static bool wide(unsigned face) {const auto h=heads.find(face);return h!=heads.end() && h->second.px.size()>face_files::kPixelBytes;}
static void collect() {   // once a frame
#ifdef SEDIT_HARNESS
    if(InterlockedCompareExchange(&state,0,0)==2)serve();
#endif
    {static LONG seen;const LONG now=InterlockedCompareExchange(&share::art_changes,0,0);   // audit1226-8: a number asked before its file was there; what is shown stays until the answer
     if(now!=seen) {seen=now;for(auto &h:heads)if(own_face(h.first))h.second.asked=false;}}
    {static bool seen;if(!seen && InterlockedCompareExchange(&form_icons,0,0)) {seen=true;++arrived;}}
    std::vector<std::pair<unsigned,std::vector<std::uint8_t>>> got;
    AcquireSRWLockExclusive(&guard);got.swap(done);ReleaseSRWLockExclusive(&guard);
    for(auto &g:got) {Head &h=heads[g.first];h.none=g.second.size()<face_files::kPixelBytes;if(h.none)h.px.clear();else h.px=std::move(g.second);++arrived;}
    while(heads.size()>400) {   // about 18 MB
        auto old=heads.begin();for(auto it=heads.begin();it!=heads.end();++it)if(it->second.used<old->second.used)old=it;
        heads.erase(old);
    }
    static bool told;const LONG s=InterlockedCompareExchange(&state,0,0);
    if(!told && s>=2) {told=true;editor_log("scenario_editor_faces_index",static_cast<unsigned>(index.size()),static_cast<unsigned>(s));}
}
}
static unsigned face_of(uint8_t *p) {return sedit::field<uint16_t>(p,0xA6);}
// A picture (R G B A, sw x sh) over a place of the panel: the mean of what falls on a pixel when it gets smaller, smooth between the pixels when it gets larger.
static void blit(const std::uint8_t *px,int sw,int sh,double x,double y,double w,double h) {
    using namespace gfx;
    const int nx=X(w),ny=X(h),x0=XP(x),y0=Y(y);if(nx<1 || ny<1)return;
    const bool larger=nx>sw && ny>sh;
    for(int j=0;j<ny;++j)for(int i=0;i<nx;++i) {
        const int tx=x0+i,ty=y0+j;if(tx<0 || ty<0 || tx>=width || ty>=height)continue;
        unsigned r=0,g=0,b=0,a=0;
        if(larger) {
            const int u=std::max(0,(2*i+1)*sw*128/nx-128),v=std::max(0,(2*j+1)*sh*128/ny-128),u0=std::min(sw-1,u>>8),v0=std::min(sh-1,v>>8),u1=std::min(sw-1,u0+1),v1=std::min(sh-1,v0+1);const unsigned fu=static_cast<unsigned>(u&255),fv=static_cast<unsigned>(v&255);
            unsigned long long sr=0,sg=0,sb=0,sa=0;
            const auto add=[&](int cu,int cv,unsigned share) {const std::uint8_t *c=px+(static_cast<size_t>(cv)*static_cast<size_t>(sw)+static_cast<size_t>(cu))*4;const unsigned long long k=static_cast<unsigned long long>(share)*c[3];sr+=k*c[0];sg+=k*c[1];sb+=k*c[2];sa+=k;};
            add(u0,v0,(256-fu)*(256-fv));add(u1,v0,fu*(256-fv));add(u0,v1,(256-fu)*fv);add(u1,v1,fu*fv);
            if(!sa)continue;
            r=static_cast<unsigned>(sr/sa);g=static_cast<unsigned>(sg/sa);b=static_cast<unsigned>(sb/sa);a=static_cast<unsigned>(sa>>16);
        } else {
            const int u0=i*sw/nx,v0=j*sh/ny,u1=std::min(sw,std::max(u0+1,(i+1)*sw/nx)),v1=std::min(sh,std::max(v0+1,(j+1)*sh/ny));unsigned k=0;
            for(int v=v0;v<v1;++v)for(int u=u0;u<u1;++u) {const std::uint8_t *c=px+(static_cast<size_t>(v)*static_cast<size_t>(sw)+static_cast<size_t>(u))*4;r+=c[0];g+=c[1];b+=c[2];a+=c[3];++k;}
            if(!k)continue;
            r/=k;g/=k;b/=k;a/=k;
        }
        uint32_t &to=bits[static_cast<size_t>(ty)*static_cast<size_t>(width)+static_cast<size_t>(tx)];
        to=mix(to&0xFFFFFFu,rgb24(static_cast<uint8_t>(r),static_cast<uint8_t>(g),static_cast<uint8_t>(b)),a);
    }
}
// The officer's head in a square; the first letter of the name stands there until it is read (or when the files have none).
static void draw_picture(unsigned id,const std::wstring &word,double x,double y,double size,uint32_t edge) {
    using namespace gfx;
    constexpr int Large=static_cast<int>(face_files::kLarge),Small=static_cast<int>(face_files::kSmall);
    fill(x,y,size,size,tone::Field);
    const std::uint8_t *px=faces_read::get(id);
    if(!px)text(x,y,size,size,word.empty()?std::wstring():word.substr(0,1),size>=44?FHead:FSmall,tone::Muted,DT_CENTER);
    else if(faces_read::wide(id))blit(px,Large*2,Large/2,x,y+size*3/8,size,size/4);
    else if(X(size)<=Small)blit(px+Large*Large*4,Small,Small,x,y,size,size);
    else blit(px,Large,Large,x,y,size,size);
    frame(x,y,size,size,edge,edge==tone::GoldDim?1:2);
}
// map1225-8: the writing of a tactic in a box four times as wide as high; any other picture stands in the middle of it.
static void draw_wide(unsigned id,const std::wstring &word,double x,double y,double w,double h,uint32_t edge) {
    using namespace gfx;
    constexpr int Large=static_cast<int>(face_files::kLarge);
    fill(x,y,w,h,tone::Field);
    const std::uint8_t *px=faces_read::get(id);
    if(!px)text(x,y,w,h,word,h>=80?FHead:FSmall,tone::Muted,DT_CENTER);
    else if(faces_read::wide(id))blit(px,Large*2,Large/2,x+(w-std::min(w,h*4))/2,y+(h-std::min(h,w/4))/2,std::min(w,h*4),std::min(h,w/4));
    else blit(px,Large,Large,x+(w-h)/2,y,h,h);
    frame(x,y,w,h,edge,edge==tone::GoldDim?1:2);
}
static void draw_face(uint8_t *p,double x,double y,double size,uint32_t edge) {draw_picture(face_of(p),person_name_of(p),x,y,size,edge);}
// baseid-85 「명품은 이미지도 무장초상화처럼 띄워주고」: the picture number of a treasure (+0x51, the second half when +0x4F bit 4 is set; 201.. = the player's own).
static unsigned item_face(uint8_t *t) {return faces_read::ItemFace+sedit::field<uint8_t>(t,sedit::off::TreasurePicture)+((sedit::field<uint8_t>(t,0x4F)&0x10)?0xC9u:0u);}
static void draw_item(uint8_t *t,double x,double y,double size,uint32_t edge) {draw_picture(item_face(t),treasure_kind_name(sedit::treasure_kind(t)),x,y,size,edge);}
