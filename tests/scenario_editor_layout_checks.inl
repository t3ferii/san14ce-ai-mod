// edui1227-30 (user 2026-12-27 「버튼도 조금 정렬해줘 삐뚤빼뚤한건 싫다」): every page of the press test drawn once at 1920x1080. No two things to press lie on each other, and what
// stands in one row has one height, one top, a gap of 8 (4 inside a strip) and the edges of the panel (24, 456). h.exe <fonts> <png> layout <share> <shares> <part of a name or ->.
// Included in namespace presses of scenario_editor_panel_harness.cpp after scenario_editor_press_checks.inl.
static bool layout_on;static std::wstring layout_dir;
struct Box {int x0,y0,x1,y1;unsigned id,arg;};
static bool loose_id(unsigned id) {return id==HScroll || id==HBar || id==HList || id==HHover || id==HKey || id==HSlide || id==HPhoto || id==HPenta || id==HYear || id==HWall;}   // areas, not buttons
static bool row_id(unsigned id) {return id==HRow || id==HCycle || id==HCell || id==HNumCell || id==HFace || id==HFaceCell || id==HTSort || id==HSort || id==HChip || id==HForm;}   // HSort, HTSort: the heads of a list stand over its columns
static bool comb(const Box &b) {return b.id==HAct && (b.arg&0xFFFFFFu)>=ActFaceCell0 && (b.arg&0xFFFFFFu)<=ActFaceCellLast;}   // facing1228: the cells around a troop stand half a cell up and down by nature; that none lies on another is still looked at
static std::set<std::string> layout_said;static unsigned layout_overlaps,layout_rows;
static void layout_say(const Page &p,const char *what,const Box &a,const Box &b,int where) {
    char key[160];snprintf(key,160,"%s %d %d,%d,%d,%d(%u:%X) %d,%d,%d,%d(%u:%X)",what,where,a.x0,a.y0,a.x1-a.x0,a.y1-a.y0,a.id,a.arg,b.x0,b.y0,b.x1-b.x0,b.y1-b.y0,b.id,b.arg);
    if(layout_said.insert(key).second) {++total_misses;printf("LAYOUT %s %s\n",p.name,key);}
}
static void layout_of(const Page &p,const std::vector<HotRect> &from,int where) {
    std::vector<Box> lists;for(const HotRect &r:from)if(r.id==HList)lists.push_back({r.x0,r.y0,r.x1,r.y1,r.id,r.arg});   // what stands in the frame of a list keeps 8 from it on both sides
    std::vector<Box> all,row;for(const HotRect &r:from)if(!loose_id(r.id) && r.x1-r.x0>2 && r.y1-r.y0>2)all.push_back({r.x0,r.y0,r.x1,r.y1,r.id,r.arg});
    for(size_t i=0;i<all.size();++i)for(size_t j=i+1;j<all.size();++j) {
        const Box &a=all[i],&b=all[j];const int ix=std::min(a.x1,b.x1)-std::max(a.x0,b.x0),iy=std::min(a.y1,b.y1)-std::max(a.y0,b.y0);if(ix<3 || iy<3)continue;
        const auto holds=[](const Box &o,const Box &n) {return o.x0<=n.x0 && o.x1>=n.x1 && o.y0<=n.y0 && o.y1>=n.y1;};
        if((row_id(a.id) && holds(a,b)) || (row_id(b.id) && holds(b,a)) || (a.id==b.id && a.arg==b.arg))continue;   // a small button in a row of a list
        ++layout_overlaps;layout_say(p,"OVER",a,b,where);
    }
    for(const Box &b:all)if(!row_id(b.id) && !comb(b) && b.y1-b.y0>=22 && b.y1-b.y0<=48 && b.x1-b.x0>=20)row.push_back(b);
    std::sort(row.begin(),row.end(),[](const Box &a,const Box &b) {return a.y0!=b.y0?a.y0<b.y0:a.x0<b.x0;});
    std::vector<uint8_t> used(row.size(),0);
    for(size_t i=0;i<row.size();++i)if(!used[i]) {
        std::vector<Box> line;for(size_t j=i;j<row.size();++j)if(!used[j]) {const int iy=std::min(row[i].y1,row[j].y1)-std::max(row[i].y0,row[j].y0);if(iy*2>=std::min(row[i].y1-row[i].y0,row[j].y1-row[j].y0)) {line.push_back(row[j]);used[j]=1;}}
        std::sort(line.begin(),line.end(),[](const Box &a,const Box &b) {return a.x0<b.x0;});++layout_rows;
        for(size_t k=1;k<line.size();++k) {
            const Box &a=line[k-1],&b=line[k];const int g=b.x0-a.x1;
            if(where!=2+SurfFitPic && (std::abs(a.y0-b.y0)>1 || std::abs(a.y1-b.y1)>1))layout_say(p,"HIGH",a,b,where);
            if(g>=0 && g<20 && std::abs(g-8)>1 && std::abs(g-4)>1)layout_say(p,"GAP",a,b,where);
        }
        if(where==0) {const Box &a=line.front(),&b=line.back();int in=0;for(const Box &l:lists)if(l.x0<=a.x0 && l.x1>=b.x1 && l.y0<=a.y0 && l.y1>=a.y1)in=8;if(a.x0>10 && a.x0<36 && std::abs(a.x0-24-in)>1)layout_say(p,"LEFT",a,a,where);if(b.x1>436 && b.x1<480 && std::abs(b.x1-456+in)>1)layout_say(p,"RIGHT",b,b,where);}
    }
}
static void layout(const Page &p) {
    now_page=&p;start(true);
    if(have_raster && !panel_off)layout_of(p,hots,0);if(menu_rev)layout_of(p,menu_hots,1);
    for(unsigned k=0;k<SurfCount;++k)if(surfaces[k].rev)layout_of(p,surfaces[k].hots,static_cast<int>(2+k));
    std::wstring name=L"p_";for(const char *c=p.name;*c;++c)name+=static_cast<wchar_t>(*c);shot(layout_dir,name.c_str());
}
