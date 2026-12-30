// map1223-73 (user 2026-12-23 「저 네모 부분만 대체되고 우상단에 한반도 쪼그맣게 고정그림인가봐 저거도 지워야겠다」): around the 3D map of the screens before a game
// (force, officers, settings) lies one painted picture, ScreenLayout F7AE138D: 4000x3000 pixels of a 4096x4096 BC3 texture with the plateau, Korea,
// Taiwan and Indochina, clear in the shape of the shipped China where the 3D map shows through. On another map (more than half of the cells changed)
// the same picture is shown as plain paper: its own large light and shade and its own grain, no coast, no relief, clear over the cells. The shipped
// bytes come back with the shipped map. The blocks are kept when the game creates the texture; no file is changed, nothing is read back from the GPU.
// A preset brings the land around it (user 2026-12-23 「프리셋 시나리오는 우리가 준비한 지도로 대체해야하는거아냐?」): the scenario's `around` line, 500x375 cells
// of 8x8 pixels (0 not known, 1 water, 2..15 land by its height), drawn on that paper as shores, rivers and mountains.
// Or its own painted picture (map1223-82, the `picture` line, start_picture.h): that is shown as it is, its cover runs along its mountains and shores.
// Included by native_terrain_render.inl inside namespace terrain_render (all of it runs under ctrl_lock but Job::run, which has only its own bytes).
namespace backdrop {
static constexpr unsigned Size=4096,Pitch=Size/4*16,Wide=4000,High=3000,Across=Wide/4,Down=High/4,RowBytes=Across*16,Bytes=RowBytes*Down;
// The cells' rectangle in the picture: its painted rivers and coasts laid over the shipped height map's water (0.552 and 0.562 pixels a step).
static constexpr int MapLeft=1634,MapTop=962,MapRight=2489,MapBottom=1962,Soft=36;
static constexpr unsigned OpenLeft=1496,OpenTop=928,OpenRight=2512,OpenBottom=1962;   // what the shipped picture leaves open: a flag of a city at the rim stands over the cells' edge
static constexpr unsigned GrainLeft=2900,GrainTop=2048,GrainWide=900,GrainHigh=800;   // open sea with nothing drawn on it
static constexpr unsigned AroundStep=8,AroundWide=Wide/AroundStep,AroundHigh=High/AroundStep,AroundCells=AroundWide*AroundHigh;
static constexpr unsigned Coarse=40,CoarseWide=Wide/Coarse,CoarseHigh=High/Coarse;
static unsigned long long known=3306276051941747063ull;   // stamp() of the shipped picture: another mod's is left alone
struct Job {std::shared_ptr<const std::vector<unsigned char>> source,around;std::shared_ptr<const std::string> painted;bool painted_ok=false;std::vector<unsigned char> plain;std::atomic<int> state{0};};   // 1 done, 2 failed
static ID3D11Texture2D *texture;static ID3D11Device *owner_device;
static std::shared_ptr<const std::vector<unsigned char>> original,around;static std::shared_ptr<const std::string> painted;static std::shared_ptr<Job> job,shown;   // shown: null = the shipped picture
static bool other_map;   // due: declared with the forward names in native_terrain_render.inl
static unsigned long long stamp(const std::vector<unsigned char> &b) {
    unsigned long long h=1469598103934665603ull,v;for(size_t i=0;i+8<=b.size();i+=8) {memcpy(&v,b.data()+i,8);h=(h^v)*1099511628211ull;h^=h>>32;}return h;
}
static bool described(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==Size && d->Height==Size && d->Format>=DXGI_FORMAT_BC3_TYPELESS && d->Format<=DXGI_FORMAT_BC3_UNORM_SRGB && d->MipLevels==1 && d->ArraySize==1 &&
        d->BindFlags==D3D11_BIND_SHADER_RESOURCE && !d->CPUAccessFlags && !d->MiscFlags && d->SampleDesc.Count==1 && initial && initial[0].pSysMem && initial[0].SysMemPitch>=Pitch;
}
static bool take(const D3D11_SUBRESOURCE_DATA *initial,std::vector<unsigned char> &bytes) {
    bytes.resize(Bytes);
    for(unsigned z=0;z<Down;++z)memcpy(bytes.data()+static_cast<size_t>(z)*RowBytes,static_cast<const unsigned char *>(initial[0].pSysMem)+static_cast<size_t>(z)*initial[0].SysMemPitch,RowBytes);
    return stamp(bytes)==known;
}
static void drop() {if(texture)texture->Release();texture=nullptr;owner_device=nullptr;shown.reset();}
static void created(ID3D11Texture2D *made,ID3D11Device *dev,std::vector<unsigned char> &bytes) {
    drop();made->AddRef();texture=made;owner_device=dev;
    if(!original)original=std::make_shared<const std::vector<unsigned char>>(std::move(bytes));
}
// ---- the paper, on a pool thread: once a session without a land around, once a preset with one
using small_map::Colour;
static void block_pixels(const std::vector<unsigned char> &b,unsigned bx,unsigned bz,Colour (&p)[16]) {
    const unsigned char *k=b.data()+static_cast<size_t>(bz)*RowBytes+bx*16u;Colour c[4];small_map::steps(k+8,c);unsigned bits;memcpy(&bits,k+12,4);
    for(unsigned i=0;i<16;++i)p[i]=c[(bits>>(2*i))&3u];
}
static float ramp(float v) {v=(std::min)(1.0f,(std::max)(0.0f,v));return v*v*(3-2*v);}
static float cover(int x,int z) {   // 0 = the 3D map shows, 255 = the paper: outside the cells always the paper
    const int d=(std::min)((std::min)(x-MapLeft,MapRight-x),(std::min)(z-MapTop,MapBottom-z));return 255.0f*(1.0f-ramp(static_cast<float>(d)/Soft));
}
static void pack_alpha(const float (&a)[16],unsigned char *out) {
    float lo=a[0],hi=a[0];for(float v:a) {lo=(std::min)(lo,v);hi=(std::max)(hi,v);}
    const int h=static_cast<int>(hi+0.5f),l=static_cast<int>(lo+0.5f);memset(out,0,8);out[0]=static_cast<unsigned char>(h);out[1]=static_cast<unsigned char>(l);
    if(h<=l)return;   // one value: every index 0
    unsigned long long bits=0;
    for(unsigned i=0;i<16;++i) {
        const int step=static_cast<int>((static_cast<float>(h)-a[i])*7.0f/static_cast<float>(h-l)+0.5f),s=(std::min)(7,(std::max)(0,step));
        bits|=static_cast<unsigned long long>(s==0?0:s==7?1:s+1)<<(3*i);
    }
    memcpy(out+2,&bits,6);
}
static void pack_colour(const Colour (&p)[16],unsigned char *out) {   // the ends one step outside the colours, so dark even shades keep their steps between
    Colour lo=p[0],hi=p[0];
    for(const Colour &c:p) {lo={(std::min)(lo.r,c.r),(std::min)(lo.g,c.g),(std::min)(lo.b,c.b)};hi={(std::max)(hi.r,c.r),(std::max)(hi.g,c.g),(std::max)(hi.b,c.b)};}
    auto down=[](float v,int top) {return static_cast<unsigned>((std::min)(static_cast<float>(top),(std::max)(0.0f,std::floor(v*static_cast<float>(top)/255.0f))));};
    auto up=[](float v,int top) {return static_cast<unsigned>((std::min)(static_cast<float>(top),(std::max)(0.0f,std::ceil(v*static_cast<float>(top)/255.0f))));};
    const unsigned short e[2]={static_cast<unsigned short>(up(hi.r,31)<<11|up(hi.g,63)<<5|up(hi.b,31)),static_cast<unsigned short>(down(lo.r,31)<<11|down(lo.g,63)<<5|down(lo.b,31))};
    memcpy(out,e,4);Colour c[4];small_map::steps(out,c);unsigned bits=0;
    for(unsigned i=0;i<16;++i) {
        unsigned best=0;float nearest=0;const float want=small_map::light(p[i]);
        for(unsigned k=0;k<4;++k) {const float d=std::fabs(small_map::light(c[k])-want);if(!k || d<nearest) {nearest=d;best=k;}}
        bits|=best<<(2*i);
    }
    memcpy(out+4,&bits,4);
}
static void blur(std::vector<float> &v,unsigned wide,unsigned high,int reach,float width) {   // one channel, the edge repeated
    std::vector<float> k(static_cast<size_t>(reach)*2+1),t(v.size());float sum=0;
    for(int i=-reach;i<=reach;++i) {const float w=width>0?std::exp(-static_cast<float>(i*i)/(2*width*width)):1.0f;k[static_cast<size_t>(i+reach)]=w;sum+=w;}
    for(float &w:k)w/=sum;
    auto pass=[&](const std::vector<float> &from,std::vector<float> &to,int dx,int dz) {
        spread(high,[&](unsigned z) {for(unsigned x=0;x<wide;++x) {
            float s=0;
            for(int i=-reach;i<=reach;++i) {
                const int qx=std::clamp(static_cast<int>(x)+i*dx,0,static_cast<int>(wide)-1),qz=std::clamp(static_cast<int>(z)+i*dz,0,static_cast<int>(high)-1);
                s+=k[static_cast<size_t>(i+reach)]*from[static_cast<size_t>(qz)*wide+static_cast<size_t>(qx)];
            }
            to[static_cast<size_t>(z)*wide+x]=s;
        }});
    };
    pass(v,t,1,0);pass(t,v,0,1);
}
struct Land {   // the cells around as smooth fields
    std::vector<float> known,water,high;
    explicit Land(const std::vector<unsigned char> &cells) {
        known.resize(AroundCells);water=known;high=known;
        for(size_t i=0;i<AroundCells;++i) {known[i]=cells[i]?1.0f:0.0f;water[i]=cells[i]==1?1.0f:0.0f;high[i]=cells[i]>1?static_cast<float>(cells[i]-2)/13.0f:0.0f;}
        blur(known,AroundWide,AroundHigh,9,3.0f);blur(water,AroundWide,AroundHigh,3,0.8f);blur(high,AroundWide,AroundHigh,3,1.0f);
    }
    // what the paper's colour is multiplied with at a picture pixel
    void at(float x,float z,float (&m)[3]) const {
        const float fx=std::clamp((x+0.5f)/AroundStep-0.5f,0.0f,static_cast<float>(AroundWide-1)),fz=std::clamp((z+0.5f)/AroundStep-0.5f,0.0f,static_cast<float>(AroundHigh-1));
        const unsigned ix=(std::min)(static_cast<unsigned>(fx),AroundWide-2),iz=(std::min)(static_cast<unsigned>(fz),AroundHigh-2);const float tx=fx-static_cast<float>(ix),tz=fz-static_cast<float>(iz);
        const size_t p=static_cast<size_t>(iz)*AroundWide+ix;
        auto read=[&](const std::vector<float> &v) {const float a=v[p]+(v[p+1]-v[p])*tx,b=v[p+AroundWide]+(v[p+AroundWide+1]-v[p+AroundWide])*tx;return a+(b-a)*tz;};
        const float w=read(water),h=read(high),sea=ramp((w-0.38f)/0.24f),near_shore=(w-0.5f)/0.13f,shore=1.0f-0.35f*std::exp(-near_shore*near_shore),sure=ramp(read(known));
        // lit from the upper left, like the shipped picture
        const float gx=(high[p+1]-high[p])*(1-tz)+(high[p+AroundWide+1]-high[p+AroundWide])*tz,gz=(high[p+AroundWide]-high[p])*(1-tx)+(high[p+AroundWide+1]-high[p+1])*tx;
        const float light=std::clamp(1.0f-(gx+gz)*2.0f,0.7f,1.35f)*(1.0f+0.15f*h);
        static constexpr float land[3]={1.22f,1.17f,1.08f},wet[3]={0.60f,0.62f,0.70f};
        for(unsigned k=0;k<3;++k)m[k]=1.0f+((land[k]*light*(1-sea)+wet[k]*sea)*shore-1.0f)*sure;
    }
};
static void draw_plain(const std::vector<unsigned char> &from,const std::vector<unsigned char> *cells,std::vector<unsigned char> &to) {
    std::unique_ptr<Land> land;if(cells)land=std::make_unique<Land>(*cells);
    std::vector<float> large[3];for(auto &v:large)v.assign(static_cast<size_t>(CoarseWide)*CoarseHigh,0.0f);
    spread(CoarseHigh,[&](unsigned z) {for(unsigned x=0;x<CoarseWide;++x) {
        float r=0,g=0,b=0;Colour p[16];
        for(unsigned bz=0;bz<Coarse/4;++bz)for(unsigned bx=0;bx<Coarse/4;++bx) {block_pixels(from,x*(Coarse/4)+bx,z*(Coarse/4)+bz,p);for(const Colour &c:p) {r+=c.r;g+=c.g;b+=c.b;}}
        const size_t at=static_cast<size_t>(z)*CoarseWide+x;large[0][at]=r/(Coarse*Coarse);large[1][at]=g/(Coarse*Coarse);large[2][at]=b/(Coarse*Coarse);
    }});
    for(auto &v:large)blur(v,CoarseWide,CoarseHigh,21,7.0f);
    std::vector<float> grain(static_cast<size_t>(GrainWide)*GrainHigh);
    spread(GrainHigh/4,[&](unsigned bz) {Colour p[16];for(unsigned bx=0;bx<GrainWide/4;++bx) {
        block_pixels(from,GrainLeft/4+bx,GrainTop/4+bz,p);
        for(unsigned i=0;i<16;++i)grain[static_cast<size_t>(bz*4+i/4)*GrainWide+bx*4+(i&3u)]=small_map::light(p[i]);
    }});
    std::vector<float> even=grain;blur(even,GrainWide,GrainHigh,10,0.0f);
    for(size_t i=0;i<grain.size();++i)grain[i]=1.0f+(grain[i]/(std::max)(even[i],1.0f)-1.0f)*1.3f;
    auto folded=[](unsigned v,unsigned n) {const unsigned m=v%(2*n);return m<n?m:2*n-1-m;};   // the patch mirrored on and on: no seam
    to=from;
    spread(Down,[&](unsigned bz) {for(unsigned bx=0;bx<Across;++bx) {
        Colour p[16];float a[16];
        for(unsigned i=0;i<16;++i) {
            const unsigned x=bx*4+(i&3u),z=bz*4+i/4;
            const float fx=(static_cast<float>(x)+0.5f)/Coarse-0.5f,fz=(static_cast<float>(z)+0.5f)/Coarse-0.5f;
            const int ix=std::clamp(static_cast<int>(std::floor(fx)),0,static_cast<int>(CoarseWide)-2),iz=std::clamp(static_cast<int>(std::floor(fz)),0,static_cast<int>(CoarseHigh)-2);
            const float tx=ramp(fx-static_cast<float>(ix)),tz=ramp(fz-static_cast<float>(iz)),g=grain[static_cast<size_t>(folded(z,GrainHigh))*GrainWide+folded(x,GrainWide)];
            const size_t at=static_cast<size_t>(iz)*CoarseWide+static_cast<size_t>(ix);float v[3];
            for(unsigned k=0;k<3;++k) {
                const float *l=large[k].data()+at;const float top=l[0]+(l[1]-l[0])*tx,low=l[CoarseWide]+(l[CoarseWide+1]-l[CoarseWide])*tx;v[k]=(top+(low-top)*tz)*g;
            }
            if(land) {float m[3];land->at(static_cast<float>(x),static_cast<float>(z),m);for(unsigned k=0;k<3;++k)v[k]*=m[k];}
            p[i]={v[0],v[1],v[2]};a[i]=cover(static_cast<int>(x),static_cast<int>(z));
        }
        unsigned char *out=to.data()+static_cast<size_t>(bz)*RowBytes+bx*16u;pack_alpha(a,out);pack_colour(p,out+8);
    }});
}
static void draw_picture(const start_picture::Picture &p,std::vector<unsigned char> &to) {
    // between the four points around: a picture of wide x high points stretched over the whole picture
    auto place=[](unsigned at,unsigned step,unsigned size,unsigned &i,float &t) {const float f=std::clamp((static_cast<float>(at)+0.5f)/static_cast<float>(step)-0.5f,0.0f,static_cast<float>(size-1));i=(std::min)(static_cast<unsigned>(f),size-2);t=f-static_cast<float>(i);};
    static_assert(start_picture::Wide*2==Wide && start_picture::High*2==High && start_picture::CoverWide*4==Wide && start_picture::CoverHigh*4==High,"the picture's sizes");
    spread(Down,[&](unsigned bz) {for(unsigned bx=0;bx<Across;++bx) {
        Colour c[16];float a[16];
        for(unsigned i=0;i<16;++i) {
            const unsigned x=bx*4+(i&3u),z=bz*4+i/4;unsigned ix,iz;float tx,tz;
            place(x,2,start_picture::Wide,ix,tx);place(z,2,start_picture::High,iz,tz);
            const unsigned *q=p.colour.data()+static_cast<size_t>(iz)*start_picture::Wide+ix;float v[3];
            for(unsigned k=0;k<3;++k) {
                auto part=[&](unsigned w) {return static_cast<float>(w>>(16-8*k)&255u);};
                const float top=part(q[0])+(part(q[1])-part(q[0]))*tx,low=part(q[start_picture::Wide])+(part(q[start_picture::Wide+1])-part(q[start_picture::Wide]))*tx;v[k]=top+(low-top)*tz;
            }
            c[i]={v[0],v[1],v[2]};
            place(x,4,start_picture::CoverWide,ix,tx);place(z,4,start_picture::CoverHigh,iz,tz);
            const unsigned char *m=p.cover.data()+static_cast<size_t>(iz)*start_picture::CoverWide+ix;
            const float top=m[0]+(static_cast<float>(m[1])-m[0])*tx,low=m[start_picture::CoverWide]+(static_cast<float>(m[start_picture::CoverWide+1])-m[start_picture::CoverWide])*tx;
            a[i]=x<OpenLeft || x>OpenRight || z<OpenTop || z>OpenBottom?255.0f:top+(low-top)*tz;   // nothing lies under it there
        }
        unsigned char *out=to.data()+static_cast<size_t>(bz)*RowBytes+bx*16u;pack_alpha(a,out);pack_colour(c,out+8);
    }});
}
static void draw(Job &j) {
    if(j.painted) {start_picture::Picture p;if(start_picture::read(*j.painted,p)) {j.plain=*j.source;draw_picture(p,j.plain);j.painted_ok=true;return;}}
    draw_plain(*j.source,j.around.get(),j.plain);
}
static void start_locked() {
    if(job || !original || !texture)return;
    using Held=std::shared_ptr<Job>;Held *held=nullptr;
    try {job=std::make_shared<Job>();job->source=original;job->around=around;job->painted=painted;held=new Held(job);} catch(...) {job.reset();return;}
    if(!TrySubmitThreadpoolCallback([](PTP_CALLBACK_INSTANCE,void *p) {
        Held *h=static_cast<Held *>(p);int done=1;
        try {draw(**h);} catch(...) {done=2;}
        (*h)->state.store(done,std::memory_order_release);delete h;
    },held,nullptr)) {delete held;job->state.store(2);}
}
static bool look_locked() {   // another map: more than half of the cells are not the shipped ones, or a preset with its own land around
    unsigned n=0;for(unsigned h=0;h<HexCount;++h)if(shape_word[h] || (has_goal[h] && mark_local[h] && mark_terrain[h]!=mark_original[h]))++n;
    return n>(around || painted?0u:HexCount/2);
}
static void marked_locked() {if(!due)return;if(look_locked())start_locked();}   // on the loading thread, before the map is drawn: the paper is ready with it
static bool wants() {
    if(!texture)return false;
    return due || (other_map?!job || (job!=shown && job->state.load(std::memory_order_acquire)!=2):shown!=nullptr);
}
// The land around the world being loaded (null = none known). Game UI thread, before the world's marks, under ctrl_lock.
static void surround(const unsigned char *cells,unsigned wide,unsigned high) {
    const bool some=cells && wide==AroundWide && high==AroundHigh;
    if(some?around && !memcmp(around->data(),cells,AroundCells):!around)return;
    std::shared_ptr<const std::vector<unsigned char>> next;if(some)next=std::make_shared<const std::vector<unsigned char>>(cells,cells+AroundCells);
    around=next;job.reset();due=true;
}
static void paint(const char *text,unsigned size) {   // the same place in the load, before surround
    const bool some=text && size && size<(32u<<20);
    if(some?painted && painted->size()==size && !memcmp(painted->data(),text,size):!painted)return;
    std::shared_ptr<const std::string> next;if(some)next=std::make_shared<const std::string>(text,size);
    painted=next;job.reset();due=true;
}
static void frame(ID3D11DeviceContext *context) {
    if(!wants() || batching || dirty_count)return;
    if(due) {due=false;other_map=look_locked();}
    if(other_map) {start_locked();if(!job || job==shown || job->state.load(std::memory_order_acquire)!=1)return;}
    else if(!shown)return;
    const D3D11_BOX box={0,0,0,Wide,High,1};profile_upload(context,texture,0,&box,(other_map?job->plain:*original).data(),RowBytes,0);shown=other_map?job:nullptr;
#ifndef NO_RUNTIME_LOG
    log_event("start_backdrop",shown?1u:0u,shown && shown->painted_ok?2u:shown && shown->around?1u:0u,shown && shown->painted && !shown->painted_ok?1u:0u);
#endif
}
}
