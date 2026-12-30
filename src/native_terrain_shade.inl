// te1222-7 (user 2026-12-22 「장강의 이 급류타일들은 왜 평지로 바꿔도 저 깊은물 표시가 남을까?」, 「원작의 격류칸을 다른걸로 수정하면 지우고 우리
// 격류칸이 생기면 거기에도 생기게」): the dark band over the original 격류 (24) cells is no ground, height or depth layer. It is a picture the
// season / weather settings put over a light of the map (0002 RRPreview de92a1a0: 2048x2048 BC1, one pixel = 100 world units, white =
// lit, dark = the 410 격류 cells of the shipped map blurred with sigma 4). The picture is taken when the game creates it, kept as it was,
// and the 32x32 tiles near a cell that became or stopped being 격류 are drawn again: the original dark keeps the share that still comes
// from 격류 cells, and new 격류 cells add their own blurred shape. Tiles with nothing changed carry the original bytes.
// Included by native_terrain_render.inl inside namespace terrain_render (everything here runs under ctrl_lock).
namespace rapid_shade {
static constexpr unsigned Size=2048,Blocks=Size/4,Pitch=Blocks*8,Tile=32,Tiles=Size/Tile,TileCount=Tiles*Tiles,Frame=8;
static constexpr int Reach=14;
static ID3D11Texture2D *texture;static ID3D11Device *owner_device;
static std::vector<unsigned char> original,gray;        // the BC1 bytes as created; the light value of each pixel
static uint8_t cell_set[HexCount];                      // the editor's say on a cell: 0 none, 1 not 격류, 2 격류
static uint8_t cell_drawn[HexCount];                    // bit 0 격류 on the shipped map, bit 1 격류 now, as the picture shows it
static bool tile_dirty[TileCount];static unsigned tiles_left;
static bool fresh,checked;   // compare: declared with the forward names in native_terrain_render.inl
static bool wants() {return texture && ((compare && base_ready) || tiles_left);}
static void drop() {
    if(texture)texture->Release();
    texture=nullptr;owner_device=nullptr;std::vector<unsigned char>().swap(original);std::vector<unsigned char>().swap(gray);
    memset(tile_dirty,0,sizeof(tile_dirty));tiles_left=0;fresh=checked=compare=false;
}
static bool described(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==Size && d->Height==Size && d->Format>=DXGI_FORMAT_BC1_TYPELESS && d->Format<=DXGI_FORMAT_BC1_UNORM_SRGB &&
        d->MipLevels==1 && d->ArraySize==1 && d->BindFlags==D3D11_BIND_SHADER_RESOURCE && !d->CPUAccessFlags && !d->MiscFlags &&
        d->SampleDesc.Count==1 && initial && initial[0].pSysMem && initial[0].SysMemPitch>=Pitch;
}
static void unpack(const unsigned char *block,unsigned char *out) {   // 16 light values (the green channel)
    unsigned short c[2];unsigned bits;memcpy(c,block,4);memcpy(&bits,block+4,4);
    const int a=((c[0]>>5)&63)*255/63,b=((c[1]>>5)&63)*255/63;
    const int v[4]={a,b,c[0]>c[1]?(2*a+b)/3:(a+b)/2,c[0]>c[1]?(a+2*b)/3:0};
    for(unsigned i=0;i<16;++i)out[i]=static_cast<unsigned char>(v[(bits>>(2*i))&3u]);
}
static unsigned short shade(int v) {const int g=(v*31+127)/255;return static_cast<unsigned short>(g<<11|(g<<1|g>>4)<<5|g);}
static void pack(const unsigned char *v,unsigned char *block) {
    int hi=0,lo=255;for(unsigned i=0;i<16;++i) {hi=(std::max)(hi,static_cast<int>(v[i]));lo=(std::min)(lo,static_cast<int>(v[i]));}
    const unsigned short c[2]={shade(hi),shade(lo)};unsigned bits=0;
    if(c[0]>c[1]) {
        unsigned char ends[8]={},level[16];memcpy(ends,c,4);const unsigned order=0xE4u;memcpy(ends+4,&order,4);unpack(ends,level);
        for(unsigned i=0;i<16;++i) {
            unsigned best=0;for(unsigned k=1;k<4;++k)if(std::abs(v[i]-level[k])<std::abs(v[i]-level[best]))best=k;
            bits|=best<<(2*i);
        }
    }
    memcpy(block,c,4);memcpy(block+4,&bits,4);
}
// Another 2048 BC1 picture is not ours: this one is nearly all white with a little black.
static bool take(const D3D11_SUBRESOURCE_DATA *initial,std::vector<unsigned char> &bytes,std::vector<unsigned char> &light) {
    bytes.resize(static_cast<size_t>(Pitch)*Blocks);light.resize(static_cast<size_t>(Size)*Size);
    size_t white=0,black=0;
    for(unsigned z=0;z<Blocks;++z) {
        memcpy(bytes.data()+static_cast<size_t>(z)*Pitch,static_cast<const unsigned char *>(initial[0].pSysMem)+static_cast<size_t>(z)*initial[0].SysMemPitch,Pitch);
        for(unsigned x=0;x<Blocks;++x) {
            unsigned char v[16];unpack(bytes.data()+static_cast<size_t>(z)*Pitch+x*8u,v);
            for(unsigned i=0;i<16;++i) {white+=v[i]>=250;black+=v[i]<=60;light[(static_cast<size_t>(z)*4+i/4)*Size+x*4u+(i&3u)]=v[i];}
        }
        if(z==Blocks/8 && white<static_cast<size_t>(z+1)*Pitch)return false;   // most other pictures stop here
    }
    const size_t all=light.size();
    return white>all/100*95 && white<all && black>all/5000 && black<all/50;
}
static void created(ID3D11Texture2D *made,ID3D11Device *dev,std::vector<unsigned char> &bytes,std::vector<unsigned char> &light) {
    drop();made->AddRef();texture=made;owner_device=dev;original.swap(bytes);gray.swap(light);fresh=compare=true;
}
static bool rapid_now(unsigned hex) {return cell_set[hex]?cell_set[hex]==2:base_terrain[hex]==24;}
static void say(unsigned hex,unsigned terrain,unsigned original_terrain) {   // an editor's mark; ice painted over 격류 keeps its band
    cell_set[hex]=terrain==24 || (terrain==25 && original_terrain==24)?2:1;compare=true;
}
static void forget() {memset(cell_set,0,sizeof(cell_set));compare=true;}
static void touch(unsigned hex) {
    const Center c=center(hex);const int px=static_cast<int>(c.x/100),pz=static_cast<int>(c.z/100),far_=Reach+7;
    for(int z=(std::max)(0,pz-far_)/static_cast<int>(Tile);z<=(std::min)(static_cast<int>(Size)-1,pz+far_)/static_cast<int>(Tile);++z)
        for(int x=(std::max)(0,px-far_)/static_cast<int>(Tile);x<=(std::min)(static_cast<int>(Size)-1,px+far_)/static_cast<int>(Tile);++x) {
            bool &d=tile_dirty[z*static_cast<int>(Tiles)+x];if(!d) {d=true;++tiles_left;}
        }
}
static float kernel(int at) {
    static float table[Reach+1];static bool ready;
    if(!ready) {
        float sum=0;for(int i=0;i<=Reach;++i) {table[i]=std::exp(-static_cast<float>(i*i)/32.0f);sum+=i?2*table[i]:table[i];}
        for(float &v:table)v/=sum;
        ready=true;
    }
    return table[at<0?-at:at];
}
static void draw(unsigned tile,unsigned char *out) {   // the tile's 8x8 blocks
    constexpr int Wide=static_cast<int>(Tile)+2*Reach;
    static float in[3][Wide*Wide],mid[3][Wide*Tile];   // 0 격류 on the shipped map, 1 still 격류, 2 new
    const int left=static_cast<int>(tile%Tiles*Tile),top=static_cast<int>(tile/Tiles*Tile);bool changed=false;
    for(int z=0;z<Wide;++z)for(int x=0;x<Wide;++x) {
        const int gx=left+x-Reach,gz=top+z-Reach;
        const unsigned hex=gx<0 || gz<0 || gx>=static_cast<int>(Size) || gz>=static_cast<int>(Size)?HexCount:pixel_owner(gx,gz);
        const unsigned s=hex<HexCount?cell_drawn[hex]:0u;const int at=z*Wide+x;
        in[0][at]=s&1u?1.0f:0.0f;in[1][at]=s==3u?1.0f:0.0f;in[2][at]=s==2u?1.0f:0.0f;changed=changed || s==1u || s==2u;
    }
    if(changed)for(unsigned k=0;k<3;++k)for(int z=0;z<Wide;++z)for(int x=0;x<static_cast<int>(Tile);++x) {
        float sum=0;for(int i=-Reach;i<=Reach;++i)sum+=kernel(i)*in[k][z*Wide+x+Reach+i];
        mid[k][z*static_cast<int>(Tile)+x]=sum;
    }
    for(unsigned bz=0;bz<Tile/4;++bz)for(unsigned bx=0;bx<Tile/4;++bx) {
        const unsigned char *kept=original.data()+(static_cast<size_t>(top)/4+bz)*Pitch+(static_cast<size_t>(left)/4+bx)*8;
        unsigned char v[16];bool own=false;
        if(changed)for(unsigned i=0;i<16;++i) {
            const int x=static_cast<int>(bx*4+(i&3u)),z=static_cast<int>(bz*4+i/4);float b[3]={};
            for(unsigned k=0;k<3;++k)for(int q=-Reach;q<=Reach;++q)b[k]+=kernel(q)*mid[k][(z+Reach+q)*static_cast<int>(Tile)+x];
            const int light=gray[static_cast<size_t>(top+z)*Size+static_cast<size_t>(left+x)];
            const float dark=(255.0f-light)*(b[1]+0.002f)/(b[0]+0.002f)+255.0f*b[2];
            const int now=255-static_cast<int>((std::min)(255.0f,dark)+0.5f);
            v[i]=static_cast<unsigned char>(now);own=own || std::abs(now-light)>1;
        }
        unsigned char *to=out+(bz*(Tile/4)+bx)*8;
        if(own)pack(v,to);else memcpy(to,kept,8);
    }
}
static void frame(ID3D11DeviceContext *context) {
    if(!texture)return;
    if(compare && base_ready) {
        compare=false;
        if(!checked) {   // the shipped map's 격류 cells must be the dark ones, else this is another picture (or another map)
            checked=true;unsigned all=0,dark=0;
            for(unsigned hex=0;hex<HexCount;++hex)if(base_terrain[hex]==24) {
                const Center c=center(hex);const unsigned x=(std::min)(Size-1,center_pixel(c.x)),z=(std::min)(Size-1,center_pixel(c.z));
                ++all;dark+=gray[static_cast<size_t>(z)*Size+x]<180;
            }
            const bool ours=all && dark*10>=all*8;
#ifndef NO_RUNTIME_LOG
            log_event("rapid_shade_check",all,dark,ours?1u:0u);
#endif
            if(!ours) {drop();return;}
        }
        unsigned changed=0;
        for(unsigned hex=0;hex<HexCount;++hex) {
            const uint8_t base=base_terrain[hex]==24?1:0;if(fresh)cell_drawn[hex]=base?3:0;
            const uint8_t now=static_cast<uint8_t>(base|(rapid_now(hex)?2:0));
            if(now!=cell_drawn[hex]) {cell_drawn[hex]=now;touch(hex);++changed;}
        }
        fresh=false;
#ifndef NO_RUNTIME_LOG
        if(changed)log_event("rapid_shade_cells",changed,tiles_left,0);
#else
        (void)changed;
#endif
    }
    unsigned done=0;static unsigned next;
    for(unsigned n=0;tiles_left && done<Frame && n<TileCount;++n) {
        const unsigned tile=next;next=(next+1)%TileCount;
        if(!tile_dirty[tile])continue;
        tile_dirty[tile]=false;--tiles_left;++done;
        unsigned char blocks[(Tile/4)*(Tile/4)*8];draw(tile,blocks);
        const UINT x=tile%Tiles*Tile,z=tile/Tiles*Tile;const D3D11_BOX box={x,z,0,x+Tile,z+Tile,1};
        profile_upload(context,texture,0,&box,blocks,Tile/4*8,0);
    }
#ifndef NO_RUNTIME_LOG
    if(done && !tiles_left)log_event("rapid_shade_drawn",done,0,0);
#endif
}
}
