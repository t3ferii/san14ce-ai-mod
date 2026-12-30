// 지도 위 그림 of the redesigned scenario editor (user 2026-12-18 「포위점령 도우미처럼 지금 편집하는 지역을 주황색 경계로 보여주고 넓히면 실시간으로」,
// 2026-12-19 「금 군량 병력은 성이나 관문 이름 우측에 바로 떠서」; docs/SCENARIO_EDITOR_REDESIGN.md 4, 7). Included by scenario_editor_ui.inl inside
// namespace panel. The edit frame (game UI thread) gives world positions: cells to fill, border lines, one tile of numbers per
// base. Present (render thread) reads the camera and puts them on the picture, so they stay on the ground while the map moves. No original object
// is made and nothing is written to the game; when a D3D object cannot be made only these drawings are missing (map_draw::retry).
namespace map_draw {
#ifdef SEDIT_HARNESS   // a flat ground seen from above and behind (tests/scenario_editor_panel_harness.cpp)
static float harness_camera[16];static bool harness_camera_on;
static bool cell_world(unsigned cell,float out[3]) {
    if(cell>=sedit::HexCount)return false;
    out[0]=(cell%sedit::MapSide)*173.0f;out[1]=0;out[2]=((cell/sedit::MapSide)+(cell%sedit::MapSide%2?0.0f:0.5f))*200.0f;return true;
}
static bool read_camera(float mat[16]) {if(harness_camera_on)memcpy(mat,harness_camera,sizeof(harness_camera));return harness_camera_on;}
#else
static bool cell_world(unsigned cell,float out[3]) {   // 189A40: the cell's centre on the ground (the game's own callers: map marks)
    Obj cache=scene();if(!cache || cell>=sedit::HexCount)return false;
    alignas(16) float p[4]={};
    fn<void(__fastcall *)(Obj,unsigned,float *)>(GA_189A40)(cache,cell,p);
    if(!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2]))return false;
    out[0]=p[0];out[1]=p[1];out[2]=p[2];return true;
}
static bool read_camera(float mat[16]) {   // the scene camera's view-projection (as native_encircle.inl / native_route_display.inl)
    Obj root=pointer(image,GA(GA_27D4258)),p=root?pointer(root,0x78):nullptr,cam=p?pointer(p,0x20):nullptr;
    if(!cam || static_cast<unsigned>(pointer(cam,0)-image)!=GA(GA_16B62E0))return false;
    float c[80];memcpy(c,cam+0x1340,sizeof(c));
    if(!(c[44]>0 && c[49]>0 && std::fabs(std::fabs(c[55])-1)<1e-3f && c[59]==0))return false;
    memcpy(mat,c+60,sizeof(float)*16);return true;
}
#endif
struct Grid {float x0=0,dx=0,z0=0,dz=0;bool even_down=true,ok=false;};   // centre: x0 + col * dx, z0 + (2 row + shift) * dz / 2
static const Grid &grid() {
    static Grid g;
    if(g.ok)return g;
    float a[3],b[3],c[3],d[3];
    if(!cell_world(0,a) || !cell_world(1,b) || !cell_world(2,c) || !cell_world(sedit::MapSide,d))return g;
    g.x0=a[0];g.dx=b[0]-a[0];g.dz=d[2]-a[2];
    const float half=g.dz!=0?(a[2]-b[2])/g.dz:0;
    g.even_down=half>0;g.z0=g.even_down?b[2]:a[2];
    g.ok=g.dx!=0 && std::fabs(c[0]-a[0]-2*g.dx)<std::fabs(g.dx)*0.01f && std::fabs(std::fabs(half)-0.5f)<0.01f;
    static bool once;if(!g.ok && !once) {once=true;editor_log("scenario_editor_grid_rejected",static_cast<unsigned>(static_cast<int>(half*1000)),0);}
    return g;
}
struct P3 {float x,y,z;};
struct Line {std::vector<P3> p;uint32_t colour=0;float half=2,alpha=1;};   // closed; half = half width in pixels of a 1080-line screen
struct Fill {P3 corner[6];uint32_t colour=0;float alpha=0;};
struct Mark {P3 at;unsigned pin=0;};   // te1222-46: a picture (editor_pins) standing on the ground, its tip at the place
struct Scene {std::vector<Line> lines;std::vector<Fill> fills;std::vector<Mark> marks;};
// A small opaque picture at (dx, dy) pixels from where a place stands on the screen: the numbers beside a name, the bar of the walls, a mark (edui1227).
// hots = the spots in it, in its own pixels. near_px: a picture that is not `strong` stands there from so many pixels a cell on (of a 1080-line screen).
struct Chip {unsigned key=0;P3 at{};float dx=0,dy=0,near_px=0;int w=0,h=0;unsigned rev=0,layer=0;bool strong=false,edge=false;std::shared_ptr<const std::vector<HotRect>> hots;std::shared_ptr<std::vector<uint32_t>> px;};
struct ChipRect {unsigned key;int x,y,w,h;std::shared_ptr<const std::vector<HotRect>> hots;bool edge=false;};   // edge: its place is not to be seen, it waits at the side the place lies on
static Scene shared_scene;static unsigned scene_rev;      // the edit frame writes, Present copies (lock)
static std::vector<Chip> chips;static unsigned chips_rev; // (lock)
static std::vector<ChipRect> chip_rects;                  // Present writes: what is on the screen now, the window procedure hits it (lock)
static std::vector<unsigned> chips_wanted;                // Present writes: keys of what stands on the screen and has no picture yet (lock)
static int free_box[4];                                    // left, top, right, bottom: what no window of ours covers; a picture with `edge` never leaves it (lock)
static float cell_px;                                     // Present writes: pixels from one cell to the next in the middle of the screen
static BuildRetry retry{"editor.device"};   // report1220-11: was "failed", off until the game was closed
static bool shown_size(float px,int screen_h,float least=22) {return px*1080.0f>=least*static_cast<float>(screen_h);}   // the map is near enough
// ---- edit frame: cells -> borders and fills
class Heights {
    std::unordered_map<int,float> known;
public:
    float at(int c) {
        const auto it=known.find(c);if(it!=known.end())return it->second;
        float v[3]={};cell_world(static_cast<unsigned>(c),v);known.emplace(c,v[1]);return v[1];
    }
};
static P3 corner_at(Heights &h,float gx,float gz,const int cell[3]) {
    const Grid &g=grid();float y=0;int n=0;for(int k=0;k<3;++k)if(cell[k]>=0) {y+=h.at(cell[k]);++n;}
    return P3{g.x0+gx/3.0f*g.dx,n?y/n:0.0f,g.z0+gz*0.5f*g.dz};
}
template<class In> static void outline(Scene &s,Heights &h,const std::vector<int> &cells,In in,uint32_t colour,float half,float alpha) {
    if(cells.empty() || !grid().ok)return;
    for(const auto &l:encircle_outline::loops(cells,grid().even_down,in,[](int){return false;})) {
        Line o;o.colour=colour;o.half=half;o.alpha=alpha;o.p.reserve(l.size());
        for(const auto &p:l)o.p.push_back(corner_at(h,p.x,p.z,p.cell));
        s.lines.push_back(std::move(o));
    }
}
static void fill(Scene &s,Heights &h,int c,uint32_t colour,float alpha) {
    if(!grid().ok || c<0 || c>=static_cast<int>(sedit::HexCount))return;
    static const int cx[6]={-1,1,2,1,-1,-2},cz[6]={1,1,0,-1,-1,0};
    const bool down=grid().even_down;const int side=encircle_outline::kSide,x=(c%side)*3,z=(c/side)*2+encircle_outline::shift(c%side,down);
    Fill f;f.colour=colour;f.alpha=alpha;
    for(int k=0;k<6;++k) {
        const int meet[3]={c,encircle_outline::across(c,k,down),encircle_outline::across(c,(k+5)%6,down)};
        f.corner[k]=corner_at(h,static_cast<float>(x+cx[k]),static_cast<float>(z+cz[k]),meet);
    }
    s.fills.push_back(f);
}
static void publish(Scene &&s) {AcquireSRWLockExclusive(&lock);shared_scene=std::move(s);++scene_rev;ReleaseSRWLockExclusive(&lock);}
static void clear() {
    AcquireSRWLockExclusive(&lock);
    shared_scene=Scene();++scene_rev;chips.clear();++chips_rev;chip_rects.clear();chips_wanted.clear();
    ReleaseSRWLockExclusive(&lock);
}
// ---- Present
struct P2 {float x,y;bool ok;};
static P2 project(const float mat[16],const P3 &p,float w,float h) {
    const float cx=p.x*mat[0]+p.y*mat[4]+p.z*mat[8]+mat[12],cy=p.x*mat[1]+p.y*mat[5]+p.z*mat[9]+mat[13],cw=p.x*mat[3]+p.y*mat[7]+p.z*mat[11]+mat[15];
    if(!(cw>1e-3f))return P2{0,0,false};
    return P2{(cx/cw*0.5f+0.5f)*w,(0.5f-cy/cw*0.5f)*h,true};
}
struct V {float x,y,z,w,r,g,b,a,u,v;};
constexpr size_t MaxVerts=180000;
template<class T> static void drop(T *&p) {if(p) {p->Release();p=nullptr;}}
static ID3D11Device *device;
static ID3D11VertexShader *vs;static ID3D11PixelShader *ps;static ID3D11InputLayout *layout_in;static ID3D11Buffer *vb;
static ID3D11BlendState *blend;static ID3D11RasterizerState *raster_state;static ID3D11DepthStencilState *depth_state;
struct Tile {ID3D11Texture2D *t=nullptr;unsigned w=0,h=0,rev=0;DXGI_FORMAT f=DXGI_FORMAT_UNKNOWN;};
static std::unordered_map<unsigned,Tile> tiles;static ID3D11Device *tiles_device;
static Scene drawn;static unsigned drawn_rev;
static std::vector<Chip> placed;static unsigned placed_rev;
static std::vector<V> verts;
static ID3D11ShaderResourceView *pin_view;static ID3D11SamplerState *pin_sampler;static int pin_side;static bool pin_srgb;   // the four pictures side by side at the size of this screen
static bool srgb;
static void release_all() {
    drop(vb);drop(layout_in);drop(vs);drop(ps);drop(blend);drop(raster_state);drop(depth_state);drop(pin_view);drop(pin_sampler);pin_side=0;
    device=nullptr;
}
static bool build_device(ID3D11Device *d) {
    retry.begin();
    if(FAILED(retry.keep(d->CreateVertexShader(route_display_vs,sizeof(route_display_vs),nullptr,&vs))) || FAILED(retry.keep(d->CreatePixelShader(encircle_ps,sizeof(encircle_ps),nullptr,&ps))))return false;
    const D3D11_INPUT_ELEMENT_DESC el[3]={{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0}};
    if(FAILED(retry.keep(d->CreateInputLayout(el,3,route_display_vs,sizeof(route_display_vs),&layout_in))))return false;
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=static_cast<UINT>(MaxVerts*sizeof(V));bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    if(FAILED(retry.keep(d->CreateBuffer(&bd,nullptr,&vb))))return false;
    D3D11_BLEND_DESC bl{};D3D11_RENDER_TARGET_BLEND_DESC &rt=bl.RenderTarget[0];
    rt.BlendEnable=TRUE;rt.SrcBlend=rt.SrcBlendAlpha=D3D11_BLEND_ONE;rt.DestBlend=rt.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;   // the pixel shader multiplies by alpha
    rt.BlendOp=rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    D3D11_DEPTH_STENCIL_DESC dd{};dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;dd.DepthFunc=D3D11_COMPARISON_ALWAYS;
    if(FAILED(retry.keep(d->CreateBlendState(&bl,&blend))) || FAILED(retry.keep(d->CreateRasterizerState(&rd,&raster_state))) || FAILED(retry.keep(d->CreateDepthStencilState(&dd,&depth_state))))return false;
    device=d;return true;
}
// The pictures at `side` pixels, each pixel the mean of what it covers. A failure leaves the marks out; the roads are drawn all the same.
static bool make_pins(ID3D11Device *d,int side) {
    if(pin_view && pin_side==side && pin_srgb==srgb)return true;
    if(pin_side==side && pin_srgb==srgb)return false;   // refused at this size before
    drop(pin_view);pin_side=side;pin_srgb=srgb;
    constexpr int From=editor_pins::Side,Kinds=editor_pins::Count;std::vector<uint32_t> px(static_cast<size_t>(side)*side*Kinds);const float step=static_cast<float>(From)/side;
    for(int k=0;k<Kinds;++k)for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
        float sum[4]={},all=0;const float x0=x*step,x1=x0+step,y0=y*step,y1=y0+step;
        for(int v=static_cast<int>(y0);v<From && v<y1;++v)for(int u=static_cast<int>(x0);u<From && u<x1;++u) {
            const float part=(std::min(x1,u+1.0f)-std::max(x0,static_cast<float>(u)))*(std::min(y1,v+1.0f)-std::max(y0,static_cast<float>(v)));if(part<=0)continue;
            const unsigned p=editor_pins::px[k][v*From+u];all+=part;for(int c=0;c<4;++c)sum[c]+=part*static_cast<float>((p>>(c*8))&255u);
        }
        uint32_t out=0;for(int c=0;c<4;++c)out|=static_cast<uint32_t>(sum[c]/(all>0?all:1)+0.5f)<<(c*8);
        px[static_cast<size_t>(y)*side*Kinds+static_cast<size_t>(k)*side+x]=out;
    }
    D3D11_TEXTURE2D_DESC td{};td.Width=static_cast<UINT>(side*Kinds);td.Height=static_cast<UINT>(side);td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    td.Format=srgb?DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:DXGI_FORMAT_B8G8R8A8_UNORM;
    const D3D11_SUBRESOURCE_DATA data{px.data(),static_cast<UINT>(side*Kinds*4),0};ID3D11Texture2D *t=nullptr;
    if(FAILED(d->CreateTexture2D(&td,&data,&t)))return false;
    if(FAILED(d->CreateShaderResourceView(t,nullptr,&pin_view)))pin_view=nullptr;
    t->Release();
    if(pin_view && !pin_sampler) {
        D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.ComparisonFunc=D3D11_COMPARISON_NEVER;sd.MaxLOD=D3D11_FLOAT32_MAX;
        if(FAILED(d->CreateSamplerState(&sd,&pin_sampler))) {pin_sampler=nullptr;drop(pin_view);}
    }
    return pin_view!=nullptr;
}
struct Saved {   // the pipeline state the draw changes, put back after it
    ID3D11RenderTargetView *rt[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]={};ID3D11DepthStencilView *dsv=nullptr;
    ID3D11BlendState *bs=nullptr;FLOAT factor[4]={};UINT mask=0;ID3D11DepthStencilState *ds=nullptr;UINT ref=0;ID3D11RasterizerState *rs=nullptr;
    D3D11_VIEWPORT vp[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]={};UINT vps=D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_PRIMITIVE_TOPOLOGY topology=D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;ID3D11InputLayout *il=nullptr;ID3D11Buffer *buffer=nullptr;UINT stride=0,offset=0;
    ID3D11VertexShader *v=nullptr;ID3D11PixelShader *p=nullptr;ID3D11GeometryShader *g=nullptr;ID3D11HullShader *h=nullptr;ID3D11DomainShader *dm=nullptr;
    ID3D11ShaderResourceView *picture=nullptr;ID3D11SamplerState *sampler=nullptr;
    explicit Saved(ID3D11DeviceContext *c) {
        c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,rt,&dsv);c->OMGetBlendState(&bs,factor,&mask);c->OMGetDepthStencilState(&ds,&ref);
        c->RSGetState(&rs);c->RSGetViewports(&vps,vp);c->IAGetPrimitiveTopology(&topology);c->IAGetInputLayout(&il);c->IAGetVertexBuffers(0,1,&buffer,&stride,&offset);
        c->VSGetShader(&v,nullptr,nullptr);c->PSGetShader(&p,nullptr,nullptr);c->GSGetShader(&g,nullptr,nullptr);c->HSGetShader(&h,nullptr,nullptr);c->DSGetShader(&dm,nullptr,nullptr);
        c->PSGetShaderResources(0,1,&picture);c->PSGetSamplers(0,1,&sampler);
    }
    void put(ID3D11DeviceContext *c) {
        c->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,rt,dsv);c->OMSetBlendState(bs,factor,mask);c->OMSetDepthStencilState(ds,ref);
        c->RSSetState(rs);c->RSSetViewports(vps,vp);c->IASetPrimitiveTopology(topology);c->IASetInputLayout(il);c->IASetVertexBuffers(0,1,&buffer,&stride,&offset);
        c->VSSetShader(v,nullptr,0);c->PSSetShader(p,nullptr,0);c->GSSetShader(g,nullptr,0);c->HSSetShader(h,nullptr,0);c->DSSetShader(dm,nullptr,0);
        c->PSSetShaderResources(0,1,&picture);c->PSSetSamplers(0,1,&sampler);drop(picture);drop(sampler);
        for(ID3D11RenderTargetView *&x:rt)drop(x);
        drop(dsv);drop(bs);drop(ds);drop(rs);drop(il);drop(buffer);drop(v);drop(p);drop(g);drop(h);drop(dm);
    }
};
static float lin(unsigned v) {const float f=v/255.0f;return srgb?std::pow(f,2.2f):f;}
static void corner(float x,float y,const float c[3],float a,float W,float H) {
    if(verts.size()<MaxVerts)verts.push_back({x/W*2-1,1-y/H*2,0,1,c[0],c[1],c[2],a,-1,0});
}
static bool off_screen(const P2 &a,const P2 &e,float margin,float W,float H) {
    return !a.ok || !e.ok || (a.x<-margin && e.x<-margin) || (a.y<-margin && e.y<-margin) || (a.x>W+margin && e.x>W+margin) || (a.y>H+margin && e.y>H+margin);
}
// A closed line with soft rims (about one pixel), its corners mitred.
static void ribbon(const std::vector<P2> &p,float half,const float c[3],float alpha,float W,float H) {
    const size_t n=p.size();if(n<3)return;
    static std::vector<P2> side;side.assign(n,P2{0,0,true});
    for(size_t i=0;i<n;++i) {
        const P2 &a=p[(i+n-1)%n],&q=p[i],&e=p[(i+1)%n];
        float ax=q.x-a.x,ay=q.y-a.y,bx=e.x-q.x,by=e.y-q.y;const float la=std::hypot(ax,ay)+1e-6f,lb=std::hypot(bx,by)+1e-6f;
        ax/=la;ay/=la;bx/=lb;by/=lb;
        float mx=-(ay+by),my=ax+bx;const float lm=std::hypot(mx,my);
        if(lm<1e-3f) {mx=-ay;my=ax;} else {mx/=lm;my/=lm;}
        const float s=1/(std::max)(0.6f,my*ax-mx*ay);side[i]={mx*s,my*s,true};
    }
    const float rail[4]={-half-0.6f,-(std::max)(0.0f,half-0.6f),(std::max)(0.0f,half-0.6f),half+0.6f},shade[4]={0,alpha,alpha,0};
    for(size_t i=0;i<n && verts.size()+18<=MaxVerts;++i) {
        const size_t j=(i+1)%n;const P2 &a=p[i],&e=p[j];if(off_screen(a,e,50,W,H))continue;
        const auto at=[&](const P2 &o,const P2 &s,int t) {corner(o.x+s.x*rail[t],o.y+s.y*rail[t],c,shade[t],W,H);};
        for(int q=0;q<3;++q) {at(a,side[i],q);at(e,side[j],q);at(e,side[j],q+1);at(a,side[i],q);at(e,side[j],q+1);at(a,side[i],q+1);}
    }
}
static void build_verts(const float mat[16],float W,float H) {
    verts.clear();const float k=H/1080.0f;
    for(const Fill &f:drawn.fills) {
        P2 p[6];bool ok=true;for(int i=0;i<6;++i) {p[i]=project(mat,f.corner[i],W,H);ok=ok && p[i].ok;}
        if(!ok || off_screen(p[0],p[3],200*k,W,H) || verts.size()+12>MaxVerts)continue;
        const float c[3]={lin((f.colour>>16)&255),lin((f.colour>>8)&255),lin(f.colour&255)};
        for(int i=1;i<5;++i) {corner(p[0].x,p[0].y,c,f.alpha,W,H);corner(p[i].x,p[i].y,c,f.alpha,W,H);corner(p[i+1].x,p[i+1].y,c,f.alpha,W,H);}
    }
    static std::vector<P2> flat;
    for(const Line &l:drawn.lines) {
        flat.clear();
        for(const P3 &q:l.p) {
            const P2 s=project(mat,q,W,H);
            if(!flat.empty() && flat.back().ok && s.ok && std::hypot(s.x-flat.back().x,s.y-flat.back().y)<1.5f*k)continue;   // denser than the screen needs
            flat.push_back(s);
        }
        const float c[3]={lin((l.colour>>16)&255),lin((l.colour>>8)&255),lin(l.colour&255)};
        ribbon(flat,l.half*k,c,l.alpha,W,H);
    }
    if(!pin_view || drawn.marks.empty())return;
    std::vector<std::pair<P2,unsigned>> seen;for(const Mark &q:drawn.marks) {const P2 p=project(mat,q.at,W,H);if(p.ok && q.pin<editor_pins::Count)seen.push_back({p,q.pin});}
    std::sort(seen.begin(),seen.end(),[](const auto &a,const auto &b) {return a.first.y<b.first.y;});   // the nearer one over the farther
    for(const auto &q:seen) {
        const float side=static_cast<float>(pin_side),x0=std::floor(q.first.x-side/2+0.5f),y0=std::floor(q.first.y-side+0.5f);
        if(x0>W || y0>H || x0+side<0 || y0+side<0 || verts.size()+6>MaxVerts)continue;
        const auto at=[&](int i,int j) {verts.push_back({(x0+i*side)/W*2-1,1-(y0+j*side)/H*2,0,1,1,1,1,1,static_cast<float>(q.second+i)/editor_pins::Count,static_cast<float>(j)});};
        at(0,0);at(1,0);at(1,1);at(0,0);at(1,1);at(0,1);
    }
}
static void draw_verts(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,float W,float H) {
    D3D11_MAPPED_SUBRESOURCE map{};
    if(verts.empty() || FAILED(c->Map(vb,0,D3D11_MAP_WRITE_DISCARD,0,&map)))return;
    memcpy(map.pData,verts.data(),verts.size()*sizeof(V));c->Unmap(vb,0);
    ID3D11RenderTargetView *target=nullptr;if(FAILED(d->CreateRenderTargetView(back,nullptr,&target)))return;
    Saved saved(c);
    const D3D11_VIEWPORT vp{0,0,W,H,0,1};const UINT stride=sizeof(V),offset=0;
    c->RSSetState(raster_state);c->RSSetViewports(1,&vp);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->IASetInputLayout(layout_in);
    c->IASetVertexBuffers(0,1,&vb,&stride,&offset);c->GSSetShader(nullptr,nullptr,0);c->HSSetShader(nullptr,nullptr,0);c->DSSetShader(nullptr,nullptr,0);
    c->VSSetShader(vs,nullptr,0);c->PSSetShader(ps,nullptr,0);c->OMSetBlendState(blend,nullptr,~0u);c->OMSetDepthStencilState(depth_state,0);
    c->PSSetShaderResources(0,1,&pin_view);c->PSSetSamplers(0,1,&pin_sampler);
    c->OMSetRenderTargets(1,&target,nullptr);c->Draw(static_cast<UINT>(verts.size()),0);
    saved.put(c);target->Release();
}
// A face (edui1227): it is always to be seen. A place out of sight has it at the nearest side of the free part of the screen; two never lie on each other.
static void edge_chip(const float mat[16],const Chip &c,float W,float H,std::vector<ChipRect> &out) {
    if(!c.rev)return;
    int box[4];AcquireSRWLockShared(&lock);memcpy(box,free_box,sizeof(box));ReleaseSRWLockShared(&lock);
    if(box[2]-box[0]<c.w || box[3]-box[1]<c.h)return;
    const float cx=c.at.x*mat[0]+c.at.y*mat[4]+c.at.z*mat[8]+mat[12],cy=c.at.x*mat[1]+c.at.y*mat[5]+c.at.z*mat[9]+mat[13],cw=c.at.x*mat[3]+c.at.y*mat[7]+c.at.z*mat[11]+mat[15];
    const float by=std::max(1e-3f,std::fabs(cw));float px=(cx/by*0.5f+0.5f)*W,py=(0.5f-cy/by*0.5f)*H;if(cw<=1e-3f)py=H*4;   // behind the eye: below
    px=std::max(-4*W,std::min(5*W,px+c.dx));py=std::max(-4*H,std::min(5*H,py+c.dy));
    const int wx=static_cast<int>(std::floor(px+0.5f)),wy=static_cast<int>(std::floor(py+0.5f)),x=std::max(box[0],std::min(box[2]-c.w,wx)),y=std::max(box[1],std::min(box[3]-c.h,wy));
    const bool away=std::abs(x-wx)>c.w || std::abs(y-wy)>c.h;
    for(int k=0;k<24;++k) {   // there, above, below, further above ..
        const int ty=y+((k&1)?-1:1)*((k+1)/2)*(c.h+4);if(ty<box[1] || ty+c.h>box[3])continue;
        bool clear_of=true;for(const ChipRect &o:out)if(x<o.x+o.w && o.x<x+c.w && ty<o.y+o.h && o.y<ty+c.h) {clear_of=false;break;}
        if(clear_of) {out.push_back(ChipRect{c.key,x,ty,c.w,c.h,c.hots,away});return;}
    }
}
// Where the pictures go, in the order of the list (the open place first); one that would lie over another stays away.
static void place_chips(const float mat[16],float W,float H,std::vector<ChipRect> &out,std::vector<unsigned> &wanted) {
    for(const Chip &c:placed) {
        if(!c.strong && !shown_size(cell_px,static_cast<int>(H),c.near_px))continue;
        const P2 p=project(mat,c.at,W,H);
        if(c.edge) {edge_chip(mat,c,W,H,out);continue;}
        if(!p.ok || p.x<0 || p.y<0 || p.x>W || p.y>H)continue;
        if(!c.rev) {wanted.push_back(c.key);continue;}
        const int x=static_cast<int>(std::floor(p.x+c.dx+0.5f)),y=static_cast<int>(std::floor(p.y+c.dy+0.5f));
        bool clear_of=true;for(const ChipRect &o:out)if(x<o.x+o.w && o.x<x+c.w && y<o.y+o.h && o.y<y+c.h) {clear_of=false;break;}
        if(clear_of)out.push_back(ChipRect{c.key,x,y,c.w,c.h,c.hots});
    }
}
static void draw(ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &bd,bool rgba) {
    using namespace present_side;
    const float W=static_cast<float>(bd.Width),H=static_cast<float>(bd.Height);
    float mat[16];const bool seen=read_camera(mat);
    std::vector<ChipRect> rects;std::vector<unsigned> wanted;
    if(seen) {
        AcquireSRWLockShared(&lock);
        if(drawn_rev!=scene_rev) {drawn=shared_scene;drawn_rev=scene_rev;}
        if(placed_rev!=chips_rev) {placed=chips;placed_rev=chips_rev;}
        ReleaseSRWLockShared(&lock);
        srgb=bd.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || bd.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || bd.Format==DXGI_FORMAT_B8G8R8X8_UNORM_SRGB;
        if((!drawn.lines.empty() || !drawn.fills.empty() || !drawn.marks.empty()) && !retry.waiting()) {
            if(map_draw::device!=present_side::device) {
                release_all();
                if(!build_device(present_side::device)) {release_all();const unsigned n=retry.failed_on(present_side::device);editor_log("scenario_editor_outline_failed",n,0);(void)n;}
                else retry.made();
            }
            if(map_draw::device) {if(!drawn.marks.empty())make_pins(present_side::device,std::max(24,static_cast<int>(H*104/1080)));build_verts(mat,W,H);draw_verts(present_side::device,context,back,W,H);}
        }
        if(!placed.empty()) {
            const P3 &o=placed.front().at;const P2 a=project(mat,o,W,H),b=project(mat,P3{o.x+grid().dx,o.y,o.z},W,H);
            if(a.ok && b.ok)cell_px=std::hypot(b.x-a.x,b.y-a.y);
            place_chips(mat,W,H,rects,wanted);
        }
        static std::vector<uint32_t> tmp;
        if(tiles_device!=present_side::device) {for(auto &t:tiles)drop(t.second.t);tiles.clear();tiles_device=present_side::device;}
        for(const ChipRect &r:rects)for(const Chip &c:placed)if(c.key==r.key) {
            Tile &t=tiles[c.key];
            if(!t.t || t.rev!=c.rev || t.f!=bd.Format) {tmp=*c.px;if(upload_texture(t.t,t.w,t.h,t.f,c.w,c.h,bd.Format,tmp,rgba))t.rev=c.rev;}
            if(t.t && t.rev==c.rev)blit(back,bd,t.t,t.w,t.h,r.x,r.y);
            break;
        }
    }
    AcquireSRWLockExclusive(&lock);chip_rects.swap(rects);chips_wanted.swap(wanted);ReleaseSRWLockExclusive(&lock);
}
}
static bool chip_at(int bx,int by,HotRect &spot,unsigned &key) {
    for(size_t i=map_draw::chip_rects.size();i-->0;) {
        const map_draw::ChipRect &r=map_draw::chip_rects[i];
        if(bx<r.x || by<r.y || bx>=r.x+r.w || by>=r.y+r.h)continue;
        key=r.key;if(r.hots)for(size_t k=r.hots->size();k-->0;) {const HotRect &h=(*r.hots)[k];if(bx-r.x>=h.x0 && bx-r.x<h.x1 && by-r.y>=h.y0 && by-r.y<h.y1) {spot=h;break;}}
        return true;
    }
    return false;
}
