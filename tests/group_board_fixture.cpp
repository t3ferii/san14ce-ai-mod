// 부대 배치판: the places and pictures of the list and the round portraits, the relay plan.
#include "../src/group_board_panel.h"
#include "../src/group_board_route.h"
#include <cstdio>
#include <cstdlib>
static int failed,checks;
static void expect(bool ok,const char *what) {++checks;if(!ok) {++failed;std::printf("FAIL %s\n",what);}}
namespace p=group_board_panel;namespace r=group_board_route;
constexpr int W=40,H=20;
static int neighbour(int c,int k) {   // the odd columns half a cell lower
    const int x=c%W,y=c/W,odd=x&1;static const int dx[6]={0,1,1,0,-1,-1},even[6]={-1,-1,0,1,0,-1},low[6]={-1,0,1,1,1,0};
    const int nx=x+dx[k],ny=y+(odd?low[k]:even[k]);return nx<0 || ny<0 || nx>=W || ny>=H?-1:ny*W+nx;
}
static int at(int x,int y) {return y*W+x;}
struct Files {   // the game folder, only read: a look at the real pictures (second argument), not part of the check
    std::string at;std::vector<face_files::Entry> layout,other;
    static std::vector<std::uint8_t> load(const std::string &path,std::uint64_t from,std::uint64_t n) {
        std::vector<std::uint8_t> v;FILE *f=nullptr;if(fopen_s(&f,path.c_str(),"rb") || !f)return v;
        if(!n) {_fseeki64(f,0,SEEK_END);n=static_cast<std::uint64_t>(_ftelli64(f));}
        v.resize(static_cast<size_t>(n));_fseeki64(f,static_cast<long long>(from),SEEK_SET);if(fread(v.data(),1,v.size(),f)!=v.size())v.clear();
        fclose(f);return v;
    }
    static std::string bank(const char *name,const face_files::Entry &e) {const std::wstring w=face_files::bank_file(std::wstring(name,name+std::strlen(name)),e.bank,e.sub);std::string s;for(const wchar_t c:w)s+=static_cast<char>(c);return s;}
    explicit Files(const std::string &folder):at(folder+"\\0002\\") {
        auto v=load(at+"ScreenLayout.rdb",0,0);face_files::parse_index(v.data(),v.size(),layout);v=load(at+"RRPreview.rdb",0,0);face_files::parse_index(v.data(),v.size(),other);
    }
};
static void bmp(const std::string &path,const p::Picture &q,unsigned back) {
    FILE *o=nullptr;if(fopen_s(&o,path.c_str(),"wb") || !o)return;
    std::vector<unsigned> px(q.px);for(unsigned &v:px) {const unsigned a=v>>24;unsigned r=0xFF000000u;for(int s=0;s<24;s+=8)r|=(std::min)(255u,(v>>s&255)+(back>>s&255)*(255-a)/255)<<s;v=r;}
    BITMAPFILEHEADER h={};BITMAPINFOHEADER i={};i.biSize=sizeof(i);i.biWidth=q.w;i.biHeight=-q.h;i.biPlanes=1;i.biBitCount=32;h.bfType=0x4D42;h.bfOffBits=sizeof(h)+sizeof(i);
    h.bfSize=h.bfOffBits+static_cast<DWORD>(px.size()*4);fwrite(&h,sizeof(h),1,o);fwrite(&i,sizeof(i),1,o);fwrite(px.data(),4,px.size(),o);fclose(o);
}
static void window(const char *folder,const char *game) {
    p::Model m;static const wchar_t *const names[]={L"장료",L"공손도해",L"하후돈",L"전위",L"조인",L"악진",L"서황",L"우금",L"이전",L"만총",L"정욱",L"순유"};
    for(int i=0;i<12;++i){p::Row q;q.name=names[i];q.command=p::row_word(i%3!=0,i==1?8:i%4?1:0x10,L"투석대",i%6);q.id=100u+static_cast<unsigned>(i);q.mark=p::mark_picture(i+1);q.days=i%3?i+3:-1;q.set=i%3!=0;m.rows.push_back(q);}
    m.current=2;m.note=L"초상화를 칸으로 끌어 놓으세요";
    expect(p::max_scroll(m)==5 && p::seen(m)==7,"scroll range");
    expect(p::hit(m,20,p::kHeadH+1.0f)==p::RowAt,"first row");m.scroll=5;expect(p::hit(m,20,static_cast<float>(p::kHeadH+p::kRow*p::kRows-1))==p::RowAt+11,"last row");
    expect(p::hit(m,p::kBarX+2.0f,p::kHeadH+5.0f)==p::Bar && p::hit(m,-1,200)==p::Inside && p::hit(m,-p::kPad-1.0f,5)==p::None && p::hit(m,5,5)==p::Inside && p::hit(m,5,static_cast<float>(p::height(m)))==p::None,"bar, outside, title, under it");
    expect(p::scroll_at(m,p::kHeadH)==0 && p::scroll_at(m,static_cast<float>(p::kHeadH+p::kRow*p::kRows))==5,"grip ends");
    {p::Model few;few.rows.assign(m.rows.begin(),m.rows.begin()+2);const float foot=p::kHeadH+2.0f*p::kRow,mid=foot+p::kKeep/2;const auto h=[&](float x,float y) {return p::hit(few,x,y);};
        expect(p::height(few)==p::kHeadH+2*p::kRow+p::kKeep+p::kBaseH && h(p::kBarX+2.0f,p::kHeadH+5.0f)==p::Inside && h(5,mid)==p::KeepAt && h(p::kBtnW-1.0f,mid)==p::KeepAt && h(p::kBtnW+1.0f,mid)==p::Inside && h(p::kAll-1.0f,mid)==p::UndoAt &&
               h(5,foot+1)==p::Inside && h(5,p::height(few)-5.0f)==p::Inside && h(5,static_cast<float>(p::height(few)))==p::None && h(p::kAll+p::kPad+1.0f,mid)==p::None,"the list is as long as the selection");
        expect(p::kBtnW>=190 && p::kBtnH>=90 && p::kBtnH>p::kRow,"the two buttons are big (「버튼도 너무 작고」)");}
    expect(p::kY>=74 && p::kY+p::height(m)<=912 && p::kX-p::kPad>=0 && p::kX+p::kAll+p::kPad<1530,"between the title and the bottom bar");
    {   // the round portraits: in the middle, inside the screen, right of the title, never over each other
        bool inside=true,apart=true,few=true,near_=true;
        for(int n=1;n<=60;++n)for(int kinds=1;kinds<=9;++kinds) {
            std::vector<int> marks;for(int i=0;i<n;++i)marks.push_back(1+i%kinds);
            const auto at=p::bubble_places(marks,960);float low=0;std::vector<std::array<float,3>> row;
            for(int i=0;i<n;++i) {
                const auto &o=at[static_cast<size_t>(i)];low=(std::max)(low,o[1]);row.push_back({o[1],o[0],static_cast<float>(marks[static_cast<size_t>(i)])});inside=inside && o[0]>=375 && o[0]+p::kBubble<=1545;
                for(int j=0;j<i;++j)apart=apart && (std::fabs(o[0]-at[static_cast<size_t>(j)][0])>=p::kBubble || std::fabs(o[1]-at[static_cast<size_t>(j)][1])>=p::kCellH);
            }
            std::sort(row.begin(),row.end());int blocks=1;for(size_t i=1;i<row.size();++i)blocks+=row[i][2]!=row[i-1][2]?1:0;
            few=few && static_cast<int>((low-p::kTop)/p::kStepY+1.5f)<=(n+p::kLine-1)/p::kLine+1;near_=near_ && blocks==(std::min)(n,kinds);
        }
        expect(inside,"inside the screen, right of the title");expect(apart,"never over each other");expect(few,"one line over the least at most");expect(near_,"armies of one formation side by side");
        {const auto o=p::bubble_places({2,3,2,3,2,2,3,2,3},960);bool one=true;for(const auto &q:o)one=one && q[1]==p::kTop;expect(one && o[2][0]-o[0][0]==p::kStepX && o[1][0]-o[7][0]==p::kStepX+p::kGap,"nine armies of two formations: one line, a gap between them");}
        {const auto o=p::bubble_places({2,2,2,2,2,2,2,3,3,3,3,3,3,3},960);expect(o[6][1]==p::kTop && o[7][1]==p::kTop+p::kStepY && o[13][1]==o[7][1],"seven and seven: a line each");}
        const auto alone=p::bubble_places({2},960);const float x=alone[0][0],y=alone[0][1];expect(std::fabs(x+p::kBubble/2-960)<0.1f && p::on_bubble(960,y+40,x,y,p::kBubble) && !p::on_bubble(x+2,y+2,x,y,p::kBubble) && !p::on_bubble(960,y+p::kBubble+8,x,y,p::kBubble),"only the round part takes the mouse");
    }
    static const int marks[21]={1,1,2,3,4,6,7,5,8,9,10,11,12,13,15,1,1,14,14,14,14};bool same=true;for(int i=0;i<21;++i)same=same && p::mark_picture(i)==marks[i];expect(same,"formation number -> picture number");
    {bool all=true;for(int i=15;i<=18;++i)all=all && p::mark_picture(0x100|i)==i+1;p::Assets a;p::load_ship_marks(a);for(int i=16;i<20;++i) {const p::Icon &q=a.marks[static_cast<size_t>(i)];unsigned on=0;for(size_t k=3;k<q.px.size();k+=4)on+=q.px[k]>128;all=all && q.w==48 && on>300 && on<2000;}expect(all,"the editor's ships: a picture of their own (ships1226)");}
    expect(p::row_word(false,1,L"",2)==L"중계 2" && p::row_word(false,1,L"",0)==L"명령 없음" && p::row_word(true,8,L"진",1)==L"중계 1 진 건설" && p::row_word(true,11,L"",0)==L"퇴각","row words");
    expect(p::next_open({true,false,true,false},1)==3 && p::next_open({true,false,true,false},3)==1 && p::next_open({true,true},0)==-1,"next officer");
    p::Assets a;expect(p::load_art(a),"the art unpacks");
    {p::Picture q;p::Assets none;bool ok=true;for(const p::Tile &t:p::tiles(m,{},L""))ok=ok && !p::paint(t,{},none,1,q) && p::paint(t,{},a,1,q);expect(ok,"no font, no marks, no portraits: still a list");}
    p::Faces faces;const auto f=std::make_shared<p::Face>();f->head.assign(face_files::kPixelBytes,200);f->strip.assign(static_cast<size_t>(p::kStripW)*p::kStripH*4,160);faces[0]=f;
    if(game) {
        Files g(game);const auto from=[&](const char *name) {return [&g,name](const face_files::Entry &e,std::vector<std::uint8_t> &raw) {raw=Files::load(g.at+Files::bank(name,e),e.offset,e.size);return !raw.empty();};};
        p::load_marks(a,g.layout,from("ScreenLayout"));p::load_font(a,g.other,from("RRPreview"));std::printf("game files: %u\n",a.got);expect(a.got==31,"marks, font, buttons and scroll bar of the game");
    }
    {   // what a change paints again
        const auto changed=[&](const p::Model &x,const p::Model &y) {
            size_t n=0;const auto u=p::tiles(x,faces,L"1|"),v=p::tiles(y,faces,L"1|");
            for(const p::Tile &t:v)n+=std::none_of(u.begin(),u.end(),[&](const p::Tile &q) {return q.kind==t.kind && q.id==t.id && q.key==t.key;})?1u:0u;
            return n;
        };
        p::Model s;s.rows.assign(m.rows.begin(),m.rows.begin()+4);p::Model one=s;one.rows.push_back(m.rows[4]);
        expect(changed(s,one)==4,"one more officer: its row, its portrait, the count and the bar, nothing else");
        p::Model on=s;on.current=1;expect(changed(s,on)==2,"another choice: that officer only");
        p::Model over=s;over.hover=p::RowAt;expect(changed(s,over)==0,"the mouse over it: nothing");
        p::Model keep=s;keep.keep=true;expect(!s.keep && changed(s,keep)==2,"지금 대열 그대로: off at first, only its button is painted again (also as under the mouse)");
        p::Model back=s;std::swap(back.rows[0],back.rows[1]);expect(changed(s,back)==0,"another place: nothing");
        p::Model away=s;away.rows[0].away=true;expect(changed(s,away)==2,"put on the map: 모두 명령 취소 can be pressed");
        {   // a button never looks the same in two states (「눌렀다는 느낌도 없어」), with the game's pictures or without
            const auto middle=[&](int kind,bool on) {p::Tile t;t.kind=kind;t.on=on;p::Picture o;p::paint(t,faces,a,1,o);return o.px[static_cast<size_t>(o.w)*20+20]&0xFFFFFFu;};
            const unsigned plain=middle(p::Keep,false),lit=middle(p::KeepLit,false),down=middle(p::KeepDown,false),off=middle(p::Undo,false);
            expect(plain!=lit && plain!=down && lit!=down && off!=plain && off!=down && middle(p::Keep,true)==down && middle(p::KeepLit,true)==down && middle(p::UndoLit,false)==off && middle(p::UndoLit,true)==lit && middle(p::Undo,true)==plain,"plain, under the mouse, pressed or on, not to be pressed");
        }
        p::Glide g{0,0,0};for(int q=0;q<30;++q)p::glide(g,100,50,p::glide_part(16.7f));expect(g.x==100 && g.y==50 && g.a==1,"a portrait is in its place within half a second");
        p::Glide h{0,0,0};p::glide(h,100,0,p::glide_part(16.7f));expect(h.x>10 && h.x<40 && h.a>0 && h.a<0.4f,"and it glides");
    }
    for(const float k:{0.6667f,1.0f,1.3333f,1.4815f,2.0f}) {
        m.scroll=k==1.0f?0:5;m.keep=k!=1.0f;const int W1=static_cast<int>(p::kFrame*k+0.5f),H1=static_cast<int>(p::height(m)*k+0.5f);p::Picture q,h;q.w=W1;q.h=H1;q.px.assign(static_cast<size_t>(W1)*static_cast<size_t>(H1),0);
        h.w=static_cast<int>(12*p::kBubble*k);h.h=static_cast<int>(p::kCellH*k+1);h.px.assign(static_cast<size_t>(h.w)*static_cast<size_t>(h.h),0);
        const auto put=[&](p::Picture &to,const p::Picture &o,float x,float y,int high=0) {   // over what is there; high: a strip pulled to so many pixels
            const int x0=static_cast<int>(std::floor(x*k+0.5f)),y0=static_cast<int>(std::floor(y*k+0.5f));
            for(int j=0;j<(high?high:o.h);++j)for(int i=0;i<o.w;++i)if(x0+i>=0 && x0+i<to.w && y0+j<to.h && y0+j>=0) {
                const unsigned v=o.px[static_cast<size_t>(high?j*o.h/high:j)*static_cast<size_t>(o.w)+static_cast<size_t>(i)];unsigned &d=to.px[static_cast<size_t>(y0+j)*static_cast<size_t>(to.w)+static_cast<size_t>(x0+i)];
                unsigned w=0;for(int c=0;c<32;c+=8)w|=(std::min)(255u,(v>>c&255)+(d>>c&255)*(255-(v>>24))/255)<<c;
                d=w;}};
        std::map<int,p::Picture> parts;
        // its own time on a processor, in steps of 15.6 ms: beside other checks the clock on the wall counts their work too (edui1228-33)
        LARGE_INTEGER hz,t0,t1;QueryPerformanceFrequency(&hz);const auto us=[&] {return static_cast<int>((t1.QuadPart-t0.QuadPart)*1000000/hz.QuadPart);};
        const auto own=[] {FILETIME a,e,s,u;GetThreadTimes(GetCurrentThread(),&a,&e,&s,&u);return static_cast<int>((s.dwLowDateTime+u.dwLowDateTime)/10);};int longest=0;
        size_t bad=0,n=0;int most=0,sum=0;bool ok=true,sized=true;
        for(int turn=0;turn<2;++turn) {
            most=sum=0;n=0;
            for(const p::Tile &t:p::tiles(m,faces,L"")) {
                p::Picture o;const int was=own();QueryPerformanceCounter(&t0);ok=p::paint(t,faces,a,k,o) && ok;QueryPerformanceCounter(&t1);longest=(std::max)(longest,own()-was);++n;sum+=us();most=(std::max)(most,us());
                float w,high;p::size_of(t,w,high);sized=sized && o.w==static_cast<int>(w*k+0.5f) && o.h==static_cast<int>(high*k+0.5f) && o.px.size()==static_cast<size_t>(o.w)*static_cast<size_t>(o.h);
                for(const unsigned v:o.px)bad+=(v>>16&255)>(v>>24) || (v>>8&255)>(v>>24) || (v&255)>(v>>24);
                int at=-1;for(size_t i=0;i<m.rows.size();++i)if(m.rows[i].id==t.id)at=static_cast<int>(i);
                if(t.kind==p::Head)put(h,o,static_cast<float>(at*p::kBubble),0);
                else parts[t.kind==p::Line?1000+at:t.kind]=o;
            }
            std::printf("scale %.2f %s: %zu pictures, %d us, the longest %d us\n",k,turn?"again":"first",n,sum,most);
        }
        {   // laid out as native_group_board.inl does
            const float x=static_cast<float>(p::kPad),foot=static_cast<float>(p::kHeadH+p::seen(m)*p::kRow);const bool press=k>1.9f;
            put(q,parts[p::Body],0,static_cast<float>(p::kTitleH),static_cast<int>((foot+p::kKeep-p::kTitleH)*k+0.5f));put(q,parts[p::Title],0,0);put(q,parts[p::Base],0,foot+p::kKeep);put(q,parts[p::Foot],x,static_cast<float>(p::kTitleH));
            for(int i=0;i<p::seen(m);++i)put(q,parts[1000+m.scroll+i],x,static_cast<float>(p::kHeadH+i*p::kRow));
            put(q,parts[p::Track],x+p::kBarX,p::kHeadH);put(q,parts[p::Grip],x+p::kBarX,p::kHeadH+p::grip_top(m));put(q,parts[p::Keep],x,foot+4);put(q,parts[press?p::UndoDown:p::Undo],x+p::kAll-p::kBtnW,foot+4);
        }
        expect(ok && sized,"painted, each at its size");expect(!bad,"colours within the alpha");expect(longest<40000,"one picture is quick");
        if(folder && (k==1.0f || k>1.9f)) {const std::string to=std::string(folder)+(k==1.0f?"\\group_board":"\\group_board2");bmp(to+".bmp",q,0x606040);bmp(to+"_heads.bmp",h,0x606040);}
    }
}
static void routes() {
    const auto never=[] {return false;};
    r::Map flat{W*H,[](int) {return 100;},&neighbour};
    {   // one army: nothing to change
        const auto q=r::plan({{at(2,5),at(20,5),50}},flat,never);expect(q.relays[0].empty() && q.sum_before==q.sum_after,"alone");
    }
    {   // a corridor one cell wide, the slow army in front: they change places once
        r::Map lane{W*H,[](int c) {const int x=c%W,y=c/W;return y==5 || (x>24 && y>2 && y<9)?100:0;},[](int c,int k) {static const int d[6]={1,-1,W,-W,0,0};const int n=c+d[k];return k>3 || n<0 || n>=W*H || (k<2 && n/W!=c/W)?-1:n;}};
        const std::vector<r::Man> men={{at(3,5),at(28,4),20},{at(2,5),at(30,6),60}};
        const auto q=r::plan(men,lane,never);
        expect(q.swaps==1 && q.relays[0]==std::vector<int>({at(2,5)}) && q.relays[1]==std::vector<int>({at(3,5)}),"change places");
        expect(q.sum_after<q.sum_before && q.last_after<=q.last_before+r::kDay,"sooner on the whole, the last a day later at most");
        auto hand=men;hand[0].hand={at(10,5)};expect(r::plan(hand,lane,never).swaps==0,"relays by hand stay");
        auto level=men;level[1].points=20;expect(r::plan(level,lane,never).swaps==0,"the same speed: nothing");
    }
    {   // a cheap road and dearer ground beside it, eight armies: some leave the road, never later
        r::Map road{W*H,[](int c) {return c/W==10?60:70;},&neighbour};
        std::vector<r::Man> men;for(int i=0;i<8;++i)men.push_back({at(9-i,10),at(34,6+i),20+i*8});
        const auto q=r::plan(men,road,never);
        expect(q.sum_after<q.sum_before && q.last_after<=q.last_before+r::kDay && q.ways+q.swaps>0,"a crowded road: sooner");
        for(const auto &v:q.relays) {expect(v.size()<=5,"five relays at most");for(const int c:v)expect(c>=0 && c<W*H,"relay on the map");}
        std::printf("road: ways %d swaps %d sum %lld -> %lld last %d -> %d\n",q.ways,q.swaps,q.sum_before,q.sum_after,q.last_before,q.last_after);
    }
    {   // the relays hold the way they were made for
        r::Map road{W*H,[](int c) {return c/W==10?50:100;},&neighbour};r::Search s(road);
        std::vector<int> use(W*H,0);for(int x=0;x<W;++x)use[static_cast<size_t>(at(x,10))]=6;
        const r::Path way=s.way(at(2,10),at(30,10),&use);std::vector<int> hold;expect(!way.empty() && r::pins(s,way,0,5,hold) && !hold.empty(),"held");
        r::Path again(1,way[0]);hold.push_back(way.back());for(const int c:hold) {const auto q=s.way(again.back(),c);again.insert(again.end(),q.begin()+1,q.end());}
        expect(again==way,"the plain search through the relays is that way");
    }
    {   // closed in: no way, no relay, no crash
        r::Map shut{W*H,[](int c) {return c%W<5?100:0;},&neighbour};const auto q=r::plan({{at(2,5),at(20,5),50},{at(1,5),at(3,5),50}},shut,never);expect(q.relays[0].empty(),"no way");
    }
    {   // in ranks (march1227-2): the foremost army's way moved to every place, five cells of it
        static constexpr int S=encircle_outline::kSide;const auto c=[](int x,int y) {return y*S+x;};const auto step=[](int q,int k) {return encircle_outline::across(q,k,true);};
        std::vector<bool> none(static_cast<size_t>(S)*S,false);r::Map field{S*S,[](int) {return 100;},step};
        const int go=c(50,38);const std::vector<r::Man> men={{c(50,52),c(50,40),40},{c(50,50),go,20},{c(50,51),c(50,39),90}};   // the slow one in front, given second
        auto q=r::march(men,field,c(50,50),go,true,none);bool same=true;
        for(size_t i=0;i<3;++i) {same=same && q[i].size()==5;int at=men[i].start;for(const int k:q[i]) {int beside=0;for(int d=0;d<6;++d)beside+=step(at,d)==k;same=same && beside==1;at=k;}}
        expect(same,"five cells one after the other");
        for(size_t k=0;same && k<5;++k)same=r::carried(q[1][k],men[1].start,men[0].start,true)==q[0][k] && r::carried(q[1][k],men[1].start,men[2].start,true)==q[2][k];
        expect(same,"all on the same way, each from its own place");
        auto brief=men;brief[0].goal=c(50,49);brief[1].goal=c(50,47);brief[2].goal=c(50,48);q=r::march(brief,field,c(50,50),c(50,47),true,none);expect(q[1].size()==2 && q[0].size()==2 && q[2].size()==2,"a short march: the goal of one that comes behind does not cut the relays");
        auto hand=men;hand[2].hand={c(50,45)};q=r::march(hand,field,c(50,50),go,true,none);expect(q[2].empty() && q[0].size()==5,"relays by hand stay");
        auto close=men;close[0].goal=c(50,50);q=r::march(close,field,c(50,50),go,true,none);expect(q[0].size()==1 && q[0][0]==c(50,51),"the relays end before the goal");
        auto stand=none;stand[static_cast<size_t>(c(50,49))]=true;q=r::march(men,field,c(50,50),go,true,stand);expect(q[1].empty() && q[0].size()==2,"and before a cell where one stands for good");
        r::Map wall{S*S,[&](int k) {return k==c(50,50)?0:100;},step};const std::vector<r::Man> two={{c(50,53),c(50,43),40},{c(47,50),c(47,40),20}};
        q=r::march(two,wall,c(47,50),c(47,40),true,none);expect(q[0].size()==5 && std::find(q[0].begin(),q[0].end(),c(50,50))==q[0].end(),"a shut cell on the moved way: its own way");
        expect(r::march({men[0]},field,c(50,50),go,true,none)[0].empty() && r::march(men,field,go,go,true,none)[0].empty(),"one army, or no way to go: nothing");
        r::Map shut{S*S,[](int) {return 0;},step};auto closed=men;q=r::march(closed,shut,c(50,50),go,true,none);expect(q[0].empty() && q[1].empty(),"no way for the first: nothing");
    }
    {   // late at once: nothing is changed
        r::Map road{W*H,[](int c) {return c/W==10?60:90;},&neighbour};const auto q=r::plan({{at(2,10),at(30,10),20},{at(1,10),at(31,10),60}},road,[] {return true;});expect(!q.ways && !q.swaps,"out of time");
    }
}
// audit1226-1: the four kinds of a 512 x 512 portrait page. The long picture took the game's own kind only, so the seventy added faces of a scenario showed none in the list.
static void portraits() {
    namespace f=face_files;const auto page=[](unsigned char kind,bool one,unsigned more) {   // a G1T of one page: the colour of a block says where it stands
        std::vector<std::uint8_t> g(0x24+4+8+more,0);const auto put=[&](size_t at,std::uint32_t v) {std::memcpy(&g[at],&v,4);};
        std::memcpy(g.data(),"GT1G",4);put(0xC,0x24);put(0x10,1);put(0x24,4);g[0x28]=0x10;g[0x29]=kind;g[0x2A]=0x99;if(more)put(0x30,more);
        for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x) {
            const unsigned c=(x>>2)<<11|(y>>1&63)<<5|(x^y)>>2;if(!one) {const std::uint8_t a[8]={255,255};g.insert(g.end(),a,a+8);}
            const std::uint8_t b[8]={static_cast<std::uint8_t>(c),static_cast<std::uint8_t>(c>>8),static_cast<std::uint8_t>(c),static_cast<std::uint8_t>(c>>8),0,0,0,0};g.insert(g.end(),b,b+8);
        }
        return g;
    };
    const auto own=page(0x5B,false,0);std::vector<std::uint8_t> head,strip,a,b;
    expect(f::head_from_g1t(own.data(),own.size(),0,head) && head.size()==f::kPixelBytes && p::strip_from_g1t(own.data(),own.size(),0,strip) && strip.size()==static_cast<size_t>(p::kStripW)*p::kStripH*4,"a portrait of the game: the round and the long picture");
    for(const auto &k:{std::array<unsigned,2>{0x06,1},std::array<unsigned,2>{0x59,1},std::array<unsigned,2>{0x08,0}}) {
        const auto g=page(static_cast<unsigned char>(k[0]),k[1]!=0,12);
        expect(f::head_from_g1t(g.data(),g.size(),0,a) && a==head && p::strip_from_g1t(g.data(),g.size(),0,b) && b==strip,"an added portrait of each kind: the same two pictures");
        expect(!f::head_from_g1t(g.data(),g.size()-1,0,a) && !p::strip_from_g1t(g.data(),g.size()-1,0,b),"a file that is too short is refused by both");
    }
    auto odd=own;odd[0x29]=0x01;expect(!f::head_from_g1t(odd.data(),odd.size(),0,a) && !p::strip_from_g1t(odd.data(),odd.size(),0,b),"another kind is refused by both");
    odd=own;odd[0x2A]=0x88;expect(!f::head_from_g1t(odd.data(),odd.size(),0,a) && !p::strip_from_g1t(odd.data(),odd.size(),0,b),"another size is refused by both");
}
int main(int argc,char **argv) {
    window(argc>1?argv[1]:nullptr,argc>2?argv[2]:nullptr);portraits();routes();
    std::printf("group board: %d checks, %d failed\n",checks,failed);return failed?1:0;
}
