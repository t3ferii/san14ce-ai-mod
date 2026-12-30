// ships1226: the formation pictures of the new ships (user 2026-12-26 「추가그림을 원작이 호출하는곳에 연결해서 새로만든 수상진형을 맞물리게 호출시켜야하는데」).
// Inside namespace ships (scenario_editor_ship_hooks.inl). 8AB6B0(-, formation) = the number of the 48 x 48 picture (부대 정보, lists), 8AB5E0 = of the 24 x 24 one
// with a rim (flags); all their callers go through 931B20, whose call 931BE4 of 8AAFC0(manager, screen, number, name of now, again) puts the picture under a name
// into the table of that screen and gives its record (+0 = what is there, +8 = the piece). For our numbers (7000h, 7010h) the record gets a piece of our own:
// four corners on a texture made here once, in the likeness of the one 누선's piece lies on. Anything missing = 누선's picture.
}
#include <d3d11.h>
#include "ship_marks_data.inl"
#include "scenario_form_art.h"
namespace ships {
using MarkFn=unsigned(__fastcall *)(Obj,unsigned);using PictureFn=Obj(__fastcall *)(Obj,Obj,unsigned,const char *,int);
static MarkFn next_mark,next_edge;static PictureFn next_picture;static bool pictures();
constexpr unsigned NusenMark=0x1A6,NusenEdge=0x1B4;
// What a record says of a piece: AD51B0 marks the piece at +9 (AF3D00) and AF3DA0 writes 2 for it; 0 = another kind of picture, -1 = nothing yet. Waiting for 1 here
// kept 누선's picture on every flag and window (user 2026-12-26 「왜 부대깃발에는 이 표시가 안뜨지」). tests/ship_original_emulate.py asks the original for it.
constexpr unsigned PieceKind=2;
alignas(16) static uint8_t mark_texture[0x40];alignas(16) static uint8_t mark_pieces[2][sedit::NewShips][0x60];static char mark_names[2][sedit::NewShips][40];
static volatile LONG mark_state,mark_shown,mark_waits;   // 0 not yet, 1 there, 2 cannot be made
// ---- edui1228-6: a formation of the player's with a picture of its own (a troop shape, a picture out of a file). Every content gets a piece of its own on a texture of its own, once in the life of
// the process: a record of the game may hold the piece as long as it likes. The coverage is made when the edit is applied or a game is loaded (marks_follow), never while something is drawn.
#pragma warning(suppress:4324)   // the room the alignment leaves
struct FormPiece {uint64_t key;form_art::Cover cover;volatile LONG state;alignas(16) uint8_t texture[0x40],piece[2][0x60];char name[2][40];};
static FormPiece *form_pieces[sedit::FormMarks];static volatile LONG form_piece_count;static uint16_t piece_of[sedit::LastForm+1];   // formation -> its piece + 1
static unsigned form_stand_in[2];   // the number of the picture of the original for the one asked last: shown until ours can be made
static unsigned piece_for(uint64_t key,unsigned mark) {   // + 1; 0 = it cannot be drawn: the picture of the original it was made from
    const LONG n=form_piece_count;for(LONG i=0;i<n;++i)if(form_pieces[i]->key==key)return static_cast<unsigned>(i)+1;
    if(n>=static_cast<LONG>(sedit::FormMarks)) {editor_log("scenario_editor_form_mark_full",mark,static_cast<unsigned>(n));return 0;}
    auto *p=new FormPiece{};p->key=key;if(!form_cover(mark,p->cover)) {delete p;editor_log("scenario_editor_form_mark_empty",mark,0);return 0;}
    form_pieces[n]=p;InterlockedIncrement(&form_piece_count);return static_cast<unsigned>(n)+1;
}
static void marks_follow(unsigned only=0) {   // the table of the formations changed: one of them, or all
    const sedit::FormRules &r=sedit::form_rules();
    for(unsigned id=only?only:sedit::FirstOwnForm;id<=(only?only:sedit::LastForm);++id) {
        const unsigned mark=sedit::own_form(id)?r.defs[id].mark:0u;const uint64_t key=mark>sedit::MarkOfShape?form_key(mark):0;
        if(sedit::own_form(id))piece_of[id]=static_cast<uint16_t>(key?piece_for(key,mark):0u);
    }
}
static uint32_t drawn_as(unsigned id) {   // what a flag shows: the formation, and its picture when it is one of the player's
    if(!sedit::own_form(id))return id;
    const unsigned k=piece_of[id];return id|(k?1u<<16|k|(form_pieces[k-1]->state==1?1u<<15:0u):sedit::form_mark(sedit::form_rules(),id))<<8;
}
static unsigned number_of(MarkFn next,Obj self,unsigned formation,bool edge) {   // of what stands there for whom it is drawn now (Drawing)
    const unsigned id=on() && drawing.place==formation?drawing.id:formation;
    if(sedit::new_ship(id) && id!=formation)return pictures()?sedit::ship_mark(id,edge):next(self,13);
    if(!sedit::own_form(id))return next(self,id);
    const sedit::FormDef &d=sedit::form_rules().defs[id];const unsigned k=piece_of[id];
    if(k && form_pieces[k-1]->state!=2 && pictures()) {form_stand_in[edge]=next(self,d.base);return (edge?sedit::FormEdgeFirst:sedit::FormMarkFirst)+k-1;}
    if(sedit::new_ship(d.mark))return pictures()?sedit::ship_mark(d.mark,edge):next(self,13);
    return next(self,d.mark && d.mark<sedit::FirstNewShip?d.mark:d.base);
}
static unsigned __fastcall hook_mark(Obj self,unsigned formation) {return number_of(next_mark,self,formation,false);}
static unsigned __fastcall hook_edge(Obj self,unsigned formation) {return number_of(next_edge,self,formation,true);}
static bool srgb(DXGI_FORMAT f) {return f==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || f==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || f==DXGI_FORMAT_BC1_UNORM_SRGB || f==DXGI_FORMAT_BC2_UNORM_SRGB || f==DXGI_FORMAT_BC3_UNORM_SRGB || f==DXGI_FORMAT_BC7_UNORM_SRGB;}
static bool make_texture(Obj like,const std::vector<uint8_t> &grey,unsigned wide,unsigned high,uint8_t *to) {   // like = the texture object under a piece of the original: +0 the texture, +8 and +10h its two views, +30h / +32h its size
    ID3D11Texture2D *theirs=reinterpret_cast<ID3D11Texture2D *>(pointer(like,0));if(!theirs || grey.size()!=static_cast<size_t>(wide)*high*2)return false;
    std::vector<uint8_t> px(grey.size()*2);for(size_t i=0;i<grey.size()/2;++i) {px[i*4]=px[i*4+1]=px[i*4+2]=grey[i*2];px[i*4+3]=grey[i*2+1];}
    ID3D11Device *device=nullptr;theirs->GetDevice(&device);if(!device)return false;
    D3D11_TEXTURE2D_DESC td{};td.Width=wide;td.Height=high;td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;td.Format=DXGI_FORMAT_R8G8B8A8_TYPELESS;
    const D3D11_SUBRESOURCE_DATA data{px.data(),wide*4,0};ID3D11Texture2D *ours=nullptr;ID3D11ShaderResourceView *views[2]={};
    bool ok=SUCCEEDED(device->CreateTexture2D(&td,&data,&ours)) && ours;
    for(unsigned k=0;k<2 && ok;++k)if(auto *v=reinterpret_cast<ID3D11ShaderResourceView *>(pointer(like,8+k*8))) {
        D3D11_SHADER_RESOURCE_VIEW_DESC d{};v->GetDesc(&d);
        D3D11_SHADER_RESOURCE_VIEW_DESC n{};n.Format=srgb(d.Format)?DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:DXGI_FORMAT_R8G8B8A8_UNORM;n.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;n.Texture2D.MipLevels=1;
        ok=SUCCEEDED(device->CreateShaderResourceView(ours,&n,&views[k])) && views[k];
    }
    device->Release();
    if(!ok) {for(auto *v:views)if(v)v->Release();if(ours)ours->Release();return false;}
    memcpy(to,like,0x40);   // the texture stays for the life of the process
    memcpy(to,&ours,8);memcpy(to+8,views,16);
    const uint16_t size[2]={static_cast<uint16_t>(wide),static_cast<uint16_t>(high)};memcpy(to+0x30,size,4);
    return true;
}
static void make_piece(uint8_t *p,const char *&name,uint8_t *texture,float x0,float y0,float x1,float y1) {
    fn<Obj(__fastcall *)(Obj,Obj)>(GA_AC54F0)(p,nullptr);
    dword(p,8)=0x40000000;memcpy(p+0x10,&name,8);
    const float uv[8]={x0,y0,x1,y0,x0,y1,x1,y1};memcpy(p+0x18,uv,sizeof(uv));memcpy(p+0x38,&texture,8);p[0x50]=1;
}
static bool make_form_piece(FormPiece &f,unsigned k,Obj like) {   // 72 x 48: the white one on the left, the rimmed one right of it
    if(!like[0x50] || !pointer(like,0x38))return false;
    std::vector<uint8_t> grey(72*48*2,0);
    for(size_t y=0;y<48;++y)for(size_t x=0;x<48;++x) {uint8_t *q=&grey[(y*72+x)*2];q[0]=255;q[1]=f.cover.big[y*48+x];}
    for(size_t y=0;y<24;++y)memcpy(&grey[(y*72+48)*2],&f.cover.small_[y*24*2],48);
    if(!make_texture(pointer(like,0x38),grey,72,48,f.texture))return false;
    for(unsigned edge=0;edge<2;++edge) {
        sprintf_s(f.name[edge],40,"000_cmn_icon_jin_%sform%u",edge?"fuchi_":"",k);const char *name=f.name[edge];
        make_piece(f.piece[edge],name,f.texture,edge?48/72.0f:0.0f,0.0f,edge?1.0f:48/72.0f,edge?0.5f:1.0f);
    }
    return true;
}
static bool make_pieces(Obj like) {   // like = 누선's piece
    std::vector<uint8_t> grey;
    if(!like[0x50] || !pointer(like,0x38) || !face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(ship_marks::kData),ship_marks::kPacked,grey,ship_marks::kBytes) || !make_texture(pointer(like,0x38),grey,ship_marks::kW,ship_marks::kH,mark_texture))return false;
    for(unsigned small=0;small<2;++small)for(unsigned k=0;k<sedit::NewShips;++k) {
        sprintf_s(mark_names[small][k],40,"000_cmn_icon_jin_%sship%u",small?"fuchi_":"",k);const char *name=mark_names[small][k];
        const float x0=k*48.0f/ship_marks::kW,x1=(k*48.0f+(small?24.0f:48.0f))/ship_marks::kW,y0=small?48.0f/ship_marks::kH:0.0f,y1=small?1.0f:48.0f/ship_marks::kH;
        make_piece(mark_pieces[small][k],name,mark_texture,x0,y0,x1,y1);
    }
    return true;
}
static Obj __fastcall hook_picture(Obj manager,Obj screen,unsigned number,const char *name,int again) {   // UI thread
    unsigned k=0;bool edge=false;const char *own_name=nullptr;Obj piece=nullptr;
    if(sedit::form_mark_number(number,k,edge) && static_cast<LONG>(k)<form_piece_count) {
        FormPiece &f=*form_pieces[k];
        if(f.state!=1) {
            Obj r=next_picture(manager,screen,form_stand_in[edge],name,again);if(f.state==2 || !r || dword(r,0)!=PieceKind || !pointer(r,8))return r;   // not loaded yet, as below
            const bool made=make_form_piece(f,k,pointer(r,8));InterlockedExchange(&f.state,made?1:2);editor_log("scenario_editor_form_mark",made?1u:0u,number);
            if(!made)return r;
        }
        own_name=f.name[edge];piece=f.piece[edge];
    }
    else if(!sedit::mark_number(number,k,edge))return next_picture(manager,screen,number,name,again);
    else {
    if(InterlockedCompareExchange(&mark_state,0,0)!=1) {
        Obj r=next_picture(manager,screen,edge?NusenEdge:NusenMark,name,again);
        if(mark_state==2)return r;
        if(!r || dword(r,0)!=PieceKind || !pointer(r,8)) {   // not loaded yet: 누선 now, ours the next time it is asked for
            const LONG n=InterlockedIncrement(&mark_waits);if(n<=4)editor_log("scenario_editor_ship_mark_wait",r?dword(r,0):0xFFu,number);
            return r;
        }
        const bool made=make_pieces(pointer(r,8));InterlockedExchange(&mark_state,made?1:2);editor_log("scenario_editor_ship_marks",made?1u:0u,number);
        if(!made)return r;
    }
    own_name=mark_names[edge][k];piece=mark_pieces[edge][k];
    }
    Obj table=screen && pointer(screen,0x20)?pointer(pointer(screen,0x20),0x10):nullptr;if(!table)return nullptr;
    const char *const use=name?name:own_name;
    if(!again)if(Obj r=fn<Obj(__fastcall *)(Obj,const char *)>(GA_AD4610)(table,use))if(static_cast<int>(dword(r,0))!=-1)return r;
    const LONG n=InterlockedIncrement(&mark_shown);if(n<=8)editor_log("scenario_editor_ship_mark",number,static_cast<unsigned>(n));
    return fn<Obj(__fastcall *)(Obj,const char *,Obj,int)>(GA_AD51B0)(table,use,piece,1);
}
