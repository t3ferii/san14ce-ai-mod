// map1223-62 (user 2026-12-23 「시나리오 시작할때 그 군주고르는 화면이나 작은 중국지도? 그것도 프리셋 지도에 맞게 수정되어야해」): the small map of the
// force, city and save windows (CCmnMapS, layout cmn_map_s) is a painted picture inside the common UI atlas (0x301526D7, texture 2: 2048x2048 BC3,
// pixels 1544..1771 x 0..255). Its 57x64 blocks are taken when the game creates the atlas, kept as they were, and written again from the ground
// as it is drawn now: a pixel over changed ground shows the heights and the water of the drawn map in the picture's own colours, every other block
// keeps its original bytes. No file of the game is changed and nothing is read back from the GPU.
// Included by native_terrain_render.inl inside namespace terrain_render (everything here runs under ctrl_lock).
namespace small_map {
static constexpr unsigned Atlas=2048,Pitch=Atlas/4*16,Left=1544,Wide=228,High=256,Across=Wide/4,Down=High/4,RowBytes=Across*16,Bytes=RowBytes*Down;
// The cells 0 and 48399 stand at these picture pixels (189A90 and the table at 141A69EC0 the original places its marks with).
static constexpr int MapLeft=5,MapTop=3,MapRight=221,MapBottom=252;
static constexpr int FrameLeft=3,FrameTop=2,FrameRight=222,FrameBottom=252;   // the first and last pixels inside the drawn frame
static unsigned long long known=9665851562978722503ull;   // FNV-1a of the shipped blocks: another mod's picture there is left alone
static ID3D11Texture2D *texture;static ID3D11Device *owner_device;
static std::vector<unsigned char> original,now,shown;   // as shipped; of this world; a save's own picture while its window asks for it
static bool upload,foreign;   // due: declared with the forward names in native_terrain_render.inl
static unsigned own_blocks;
static bool wants() {return texture && (upload || (due && !dirty_count && base_ready && !shadow_height.empty()));}
static void drop() {if(texture)texture->Release();texture=nullptr;owner_device=nullptr;}
#ifndef NO_RUNTIME_LOG
// A page of the UI atlas' size and format that is not taken: why (1 described but other bytes, 2 its shape, 3 the renderer was not on yet).
static void missed(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial,unsigned why) {
    static volatile LONG said;if(!d || d->Width!=Atlas || d->Height!=Atlas || d->Format<DXGI_FORMAT_BC3_TYPELESS || d->Format>DXGI_FORMAT_BC3_UNORM_SRGB || InterlockedIncrement(&said)>40)return;
    log_event("small_map_missed",why,(static_cast<unsigned>(d->Format)&0xFF)|((d->MipLevels&0xFFu)<<8)|((d->ArraySize&0xFFu)<<16)|((initial && initial[0].pSysMem?1u:0u)<<24),
        (d->BindFlags&0xFFFFu)|(static_cast<unsigned>(d->Usage)<<16)|((d->CPUAccessFlags?1u:0u)<<20)|((d->MiscFlags?1u:0u)<<21));
}
#endif
static bool described(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==Atlas && d->Height==Atlas && d->Format>=DXGI_FORMAT_BC3_TYPELESS && d->Format<=DXGI_FORMAT_BC3_UNORM_SRGB &&
        d->MipLevels==1 && d->ArraySize==1 && d->BindFlags==D3D11_BIND_SHADER_RESOURCE && !d->CPUAccessFlags && !d->MiscFlags &&
        d->SampleDesc.Count==1 && initial && initial[0].pSysMem && initial[0].SysMemPitch>=Pitch;
}
static unsigned long long stamp(const std::vector<unsigned char> &b) {
    unsigned long long h=1469598103934665603ull;for(unsigned char c:b)h=(h^c)*1099511628211ull;return h;
}
static bool take(const D3D11_SUBRESOURCE_DATA *initial,std::vector<unsigned char> &bytes) {
    bytes.resize(Bytes);
    for(unsigned z=0;z<Down;++z)
        memcpy(bytes.data()+static_cast<size_t>(z)*RowBytes,static_cast<const unsigned char *>(initial[0].pSysMem)+static_cast<size_t>(z)*initial[0].SysMemPitch+Left/4*16,RowBytes);
    return stamp(bytes)==known;
}
static void created(ID3D11Texture2D *made,ID3D11Device *dev,std::vector<unsigned char> &bytes) {
    drop();made->AddRef();texture=made;owner_device=dev;
    if(original.empty()) {original.swap(bytes);now=original;own_blocks=0;due=true;}
    upload=own_blocks || foreign;   // the atlas came again: what stood on it before
}
struct Colour {float r,g,b;};
static Colour unpack565(unsigned short c) {return {(c>>11)*255/31.0f,((c>>5)&63)*255/63.0f,(c&31)*255/31.0f};}
static unsigned short pack565(const Colour &c) {
    auto q=[](float v,int top) {const int n=static_cast<int>(v*static_cast<float>(top)/255.0f+0.5f);return n<0?0:n>top?top:n;};
    return static_cast<unsigned short>(q(c.r,31)<<11|q(c.g,63)<<5|q(c.b,31));
}
static Colour mix(const Colour &a,const Colour &b,float t) {return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};}
static void steps(const unsigned char *colour,Colour (&c)[4]) {   // the colour half of a BC3 block
    unsigned short e[2];memcpy(e,colour,4);c[0]=unpack565(e[0]);c[1]=unpack565(e[1]);c[2]=mix(c[0],c[1],1/3.0f);c[3]=mix(c[0],c[1],2/3.0f);
}
static float light(const Colour &c) {return c.r*0.3f+c.g*0.59f+c.b*0.11f;}
static void pack(const Colour (&p)[16],unsigned char *colour) {
    unsigned hi=0,lo=0;for(unsigned i=1;i<16;++i) {if(light(p[i])>light(p[hi]))hi=i;if(light(p[i])<light(p[lo]))lo=i;}
    const unsigned short e[2]={pack565(p[hi]),pack565(p[lo])};memcpy(colour,e,4);
    Colour c[4];steps(colour,c);unsigned bits=0;
    for(unsigned i=0;i<16;++i) {
        unsigned best=0;float nearest=0;
        for(unsigned k=0;k<4;++k) {const float d=(p[i].r-c[k].r)*(p[i].r-c[k].r)+(p[i].g-c[k].g)*(p[i].g-c[k].g)+(p[i].b-c[k].b)*(p[i].b-c[k].b);if(!k || d<nearest) {nearest=d;best=k;}}
        bits|=best<<(2*i);
    }
    memcpy(colour+4,&bits,4);
}
static constexpr float kWaterLevel=450.0f;
// The middle of a picture pixel in heightmap pixels.
static float map_x(float x) {static const float a=static_cast<float>(center(0).x/100),b=static_cast<float>(center(HexCount-1).x/100);return a+(x+0.5f-MapLeft)*(b-a)/(MapRight-MapLeft);}
static float map_z(float z) {static const float a=static_cast<float>(center(0).z/100),b=static_cast<float>(center(HexCount-1).z/100);return a+(z+0.5f-MapTop)*(b-a)/(MapBottom-MapTop);}
static float height_at(float x,float z) {
    const int px=(std::min)(static_cast<int>(CtrlSize)-1,(std::max)(0,static_cast<int>(x+0.5f))),pz=(std::min)(static_cast<int>(CtrlSize)-1,(std::max)(0,static_cast<int>(z+0.5f)));
    return shadow_height[static_cast<size_t>(pz)*CtrlSize+static_cast<size_t>(px)];
}
// The ground under the pixel is not the shipped one: its height moved, or it went under or came out of the water.
// Only on and beside a cell of the edits: ice and floods (marks with local=false) move heights too and belong to the season, not to the map.
static std::vector<unsigned char> beside;
static bool ground_changed(float x,float z) {
    const unsigned owner=pixel_owner(map_x(x),map_z(z));if(owner>=HexCount || !beside[owner])return false;
    for(int k=0;k<5;++k) {
        const float px=map_x(x+(k==1?-0.4f:k==2?0.4f:0.0f)),pz=map_z(z+(k==3?-0.4f:k==4?0.4f:0.0f));
        const int cx=(std::min)(static_cast<int>(CtrlSize)-1,(std::max)(0,static_cast<int>(px+0.5f))),cz=(std::min)(static_cast<int>(CtrlSize)-1,(std::max)(0,static_cast<int>(pz+0.5f)));
        const size_t at=static_cast<size_t>(cz)*CtrlSize+static_cast<size_t>(cx);const float a=shadow_height[at],b=original_height[at];
        if(std::fabs(a-b)>60.0f || (a<kWaterLevel)!=(b<kWaterLevel))return true;
    }
    return false;
}
static constexpr int GridWide=static_cast<int>(Wide)+4,GridHigh=static_cast<int>(High)+4;
struct Ground {std::vector<float> height,water;};
static void survey(Ground &g) {   // every picture pixel (two more around): the mean height, and the share under water of a 5x5 sample
    g.height.assign(static_cast<size_t>(GridWide)*GridHigh,0.0f);g.water=g.height;
    for(int z=0;z<GridHigh;++z)for(int x=0;x<GridWide;++x) {
        float sum=0,wet=0;
        for(int b=-2;b<=2;++b)for(int a=-2;a<=2;++a) {
            float h=height_at(map_x(static_cast<float>(x-2)+static_cast<float>(a)*0.3f),map_z(static_cast<float>(z-2)+static_cast<float>(b)*0.3f));
            if(ice_count) {const unsigned o=pixel_owner(map_x(static_cast<float>(x-2)),map_z(static_cast<float>(z-2)));if(o<HexCount && ice_flag[o]>0)h=0;}   // frozen water is still water here, whatever height its ice has (a plain edited cell's lies as high as the land it was)
            sum+=(std::max)(h,kWaterLevel);wet+=h<kWaterLevel?1.0f:0.0f;
        }
        const size_t at=static_cast<size_t>(z)*GridWide+static_cast<size_t>(x);g.height[at]=sum/25;g.water[at]=wet/25;
    }
}
static Colour paint(const Ground &g,unsigned x,unsigned z) {
    auto h=[&](int dx,int dz) {return g.height[static_cast<size_t>(static_cast<int>(z)+2+dz)*GridWide+static_cast<size_t>(static_cast<int>(x)+2+dx)];};
    // lit from the upper left like the painted one: the height gained towards the light, large and small shapes
    const float slope=(h(1,1)-h(-1,-1))*0.6f+(h(1,0)-h(-1,0))*0.25f+(h(0,1)-h(0,-1))*0.25f+(h(2,2)-h(-2,-2))*0.15f;
    float shade=1.0f+slope*0.00017f;shade=(std::min)(1.15f,(std::max)(0.82f,shade));
    const Colour land={109*shade,108*shade,102*shade},sea={38,48,57};
    return mix(land,sea,(std::min)(1.0f,g.water[static_cast<size_t>(z+2)*GridWide+x+2]*1.25f));
}
static void draw() {
    due=false;const std::vector<unsigned char> before=now;now=original;own_blocks=0;
    beside.assign(HexCount,0);
    for(unsigned hex=0;hex<HexCount;++hex)if(mark_local[hex]) {
        const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
        for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k)if(r>=0 && r<220 && k>=0 && k<220)beside[static_cast<size_t>(r*220+k)]=1;
    }
    std::vector<unsigned char> changed(static_cast<size_t>(Wide)*High,0);unsigned count=0;
    for(int z=FrameTop;z<=FrameBottom;++z)for(int x=FrameLeft;x<=FrameRight;++x)
        if(ground_changed(static_cast<float>(x),static_cast<float>(z))) {changed[static_cast<size_t>(z)*Wide+static_cast<size_t>(x)]=1;++count;}
    if(count>static_cast<unsigned>((FrameRight-FrameLeft+1)*(FrameBottom-FrameTop+1)/2))   // another map: nothing of the painted coasts and rivers stays
        for(int z=FrameTop;z<=FrameBottom;++z)for(int x=FrameLeft;x<=FrameRight;++x)changed[static_cast<size_t>(z)*Wide+static_cast<size_t>(x)]=1;
    Ground g;if(count)survey(g);
    if(count)for(unsigned bz=0;bz<Down;++bz)for(unsigned bx=0;bx<Across;++bx) {
        unsigned char *block=now.data()+static_cast<size_t>(bz)*RowBytes+bx*16u;Colour old[4],p[16];bool own=false;
        for(unsigned i=0;i<16;++i)own=own || changed[static_cast<size_t>(bz*4+i/4)*Wide+bx*4+(i&3u)];
        if(!own)continue;
        steps(block+8,old);unsigned bits;memcpy(&bits,block+12,4);
        for(unsigned i=0;i<16;++i) {const unsigned x=bx*4+(i&3u),z=bz*4+i/4;p[i]=changed[static_cast<size_t>(z)*Wide+x]?paint(g,x,z):old[(bits>>(2*i))&3u];}
        pack(p,block+8);++own_blocks;
    }
    if(now!=before && !foreign)upload=true;
#ifndef NO_RUNTIME_LOG
    log_event("small_map_drawn",own_blocks,upload?1u:0u,foreign?1u:0u);
#endif
}
static void frame(ID3D11DeviceContext *context) {
    if(!wants())return;
    if(due && !dirty_count && base_ready && !shadow_height.empty())draw();
    if(!upload)return;
    upload=false;const D3D11_BOX box={Left,0,0,Left+Wide,High,1};
    profile_upload(context,texture,0,&box,(foreign?shown:now).data(),RowBytes,0);
}
// how 0: copy this world's picture out (1 = it has changed blocks, 0 = it is the shipped one or not known); 1: show these blocks (a save's own
// map in the save window); 2: show the shipped picture; 3: this world's again. UI thread, under ctrl_lock.
static unsigned call(void *bytes,unsigned size,unsigned how) {
    if(how>3 || (how<2 && (!bytes || size!=Bytes)))return 0;
    if(how==0) {
        if(due && !dirty_count && base_ready && !shadow_height.empty() && !original.empty())draw();
        if(!own_blocks)return 0;
        memcpy(bytes,now.data(),Bytes);return 1;
    }
    if(original.empty())return 0;
    if(how==1)shown.assign(static_cast<unsigned char *>(bytes),static_cast<unsigned char *>(bytes)+Bytes);
    else if(how==2)shown=original;
    foreign=how!=3;upload=true;return 1;
}
}
