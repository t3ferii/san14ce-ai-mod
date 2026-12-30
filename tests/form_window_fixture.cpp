// 「진형 규칙」 window (formrules1228) without the game: presses, keys and words of form_window_model.h, the hexes of the picture against facing_rules.h, the two pictures. An argument = a folder:
// the pictures are written there as BMP files.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <string>
#include "../src/form_window_model.h"
#include "../src/form_window_picture.h"
using namespace form_window_model;
static unsigned checks,failures;
static void check(bool ok,const char *what) {++checks;if(!ok) {++failures;std::printf("FAIL %s\n",what);}}
static void type(State &s,const char *keys) {for(;*keys;++keys)key(s,*keys);}
static bool write(const std::wstring &at,const form_window_picture::Picture &p) {
    BITMAPFILEHEADER f{};BITMAPINFOHEADER i{};i.biSize=sizeof i;i.biWidth=p.w;i.biHeight=-p.h;i.biPlanes=1;i.biBitCount=32;f.bfType=0x4D42;f.bfOffBits=sizeof f+sizeof i;f.bfSize=f.bfOffBits+static_cast<DWORD>(p.px.size()*4);
    FILE *o=nullptr;if(_wfopen_s(&o,at.c_str(),L"wb") || !o)return false;
    fwrite(&f,sizeof f,1,o);fwrite(&i,sizeof i,1,o);fwrite(p.px.data(),4,p.px.size(),o);fclose(o);return true;
}
int wmain(int argc,wchar_t **argv) {
    {   // nothing said
        State s;check(!changed(s) && leave(s)==Close,"nothing changed: closes at once");
        check(words_of(s,BForm0).left==L"어린" && words_of(s,BForm7).left==L"사이" && words_of(s,BForm13).left==L"누선","the order of the list");
        check(words_of(s,BForm0).right==L"원작" && words_of(s,BShare0).right==L"100%" && words_of(s,BPair0).right==L"100%" && words_of(s,BPair1).right==L"0명","the original's values");
        for(int b=0;b<ButtonCount;++b) {const Words w=words_of(s,b);check(!w.left.empty() && (kButtons[b].cells!=0)==!w.right.empty(),"every button has its words, a row both");}
        for(int t=0;t<TextCount;++t)check(!text_of(s,t).empty(),"every text has its words");
        check(!enabled(s,BSave) && !enabled(s,BUndo) && !enabled(s,BAllPlain) && !enabled(s,BPairPlain) && enabled(s,BClose),"nothing to save, nothing to take back");
        for(int b=0;b<ButtonCount;++b)check(press(s,b)!=Save,"no press saves nothing");
    }
    {   // the cell straight ahead stays (formrules1228-9)
        State s;press(s,BForm0);s.both=false;pick_cell(s,0);check(!changed(s) && s.note.find(L"끌 수 없습니다")!=std::wstring::npos,"it cannot be switched off, and the window says so");
        pick_cell(s,3);check(changed(s) && s.note.empty(),"another one can");pick_cell(s,3);check(!changed(s),"and on again");
        press(s,BTool3);pick_cell(s,0);facing::Own o;const facing::Rule *r=sedit::common_front(s.value,1,o);check(r->zone[0]=='r' && r->attack[0]=='1',"its side can be another one");
    }
    {   // numbers
        State s;press(s,BForm2);press(s,BStat1);check(s.edit==BStat1 && words_of(s,BStat1).on && words_of(s,BStat1).right==L"30","a pressed number shows itself until something is typed");
        type(s,"36");check(words_of(s,BStat1).right==L"36" && !changed(s),"typed, not taken yet");key(s,KeyEnter);
        check(sedit::common_stat(s.value,3,1)==36 && s.edit<0 && words_of(s,BForm2).right==L"능력" && enabled(s,BSave),"Enter takes it");
        press(s,BStat1);type(s,"999");key(s,KeyEnter);check(sedit::common_stat(s.value,3,1)==200 && !s.note.empty(),"over the range: the most there is, and it says so");
        press(s,BStat1);type(s,"0");key(s,KeyEnter);check(sedit::common_stat(s.value,3,1)==1,"under the range: the least");
        press(s,BStat1);type(s,"30");key(s,KeyEnter);check(!changed(s) && words_of(s,BForm2).right==L"원작","the original's number again = nothing said");
        press(s,BStat0);type(s,"77");check(key(s,KeyEscape)==Nothing && !changed(s) && s.edit<0,"Esc leaves the number and not the window");
        press(s,BStat0);type(s,"1234");check(s.typed==L"123","three digits");key(s,KeyBack);check(s.typed==L"12","back");key(s,KeyDelete);check(s.typed==L"0","Delete");type(s,"7");check(s.typed==L"7","no zero in front");key(s,KeyEscape);
        press(s,BStat0);key(s,KeyBack);check(s.typed==L"1","back takes a digit of what stands there (12)");key(s,KeyBack);key(s,KeyBack);check(s.typed.size()==1,"back at the end");key(s,KeyEscape);
        press(s,BStat4);type(s,"50");key(s,KeyTab);check(sedit::common_stat(s.value,3,4)==50 && s.edit==BShare0,"Tab: the next one");type(s,"130");press(s,BForm0);check(s.value.face[3][sedit::FrontSide]==130 && s.form==0,"a press elsewhere takes the number of the formation it was for");
        s.cap[2]=70;press(s,BStat2);type(s,"150");key(s,KeyEnter);check(sedit::common_stat(s.value,1,2)==70,"the lower limit when another mod holds the caps");
        press(s,BStat3);press(s,BStat3);check(s.edit==BStat3,"a second press keeps it open");type(s,"9");press(s,BStat3);check(s.edit<0 && sedit::common_stat(s.value,1,3)==9,"and never loses what was typed");
    }
    {   // 상성
        State s;press(s,BForm2);press(s,BFoe3);press(s,BPair0);type(s,"80");key(s,KeyEnter);check(s.value.match[3][4][0]==80 && words_of(s,BFoe3).right==L"80%" && words_of(s,BForm2).right==L"상성 1","as the attacker");
        press(s,BSide1);check(words_of(s,BFoe3).right==L"원작" && text_of(s,TPair)==L"방원이 안행을 공격할 때","as the one attacked");
        press(s,BPair1);type(s,"30");key(s,KeyEnter);check(s.value.match[4][3][1]==30 && words_of(s,BFoe3).right==L"+30","the other way round");
        press(s,BTableOpen);check(s.table && attacker(s)==4 && defender(s)==3 && text_of(s,TTablePair)==L"방원 → 안행","the table stands on the pair that was looked at");
        check(press(s,BForm5)==Nothing && s.form==3,"the buttons of the other page do nothing");
        pick_pair(s,0,13);check(attacker(s)==1 && defender(s)==13,"a cell of the table");pick_pair(s,-1,2);check(attacker(s)==1 && defender(s)==3,"a head changes one side");
        press(s,BTable2);type(s,"20");press(s,BTableClose);check(s.value.match[1][3][2]==20 && !s.table && words_of(s,BPair2).right==L"20명","typed in the table");
        check(text_of(s,TExample)==L"예: 원작 피해 300명 → 앞 280명, 옆 280명, 뒤 280명","the example");
        press(s,BPairPlain);check(sedit::common_match_plain(s.value,1,3),"this pair as the original");
        for(int form=0;form<Places;++form)for(int foe=0;foe<Places;++foe)for(int side=0;side<2;++side) {State q=s;q.form=form;q.foe=foe;q.side=side;const unsigned a=attacker(q),d=defender(q);press(q,BTableOpen);check(attacker(q)==a && defender(q)==d,"the table keeps every pair");}
    }
    {   // 방향
        State s;press(s,BForm0);press(s,BFrontTable);check(words_of(s,BForm0).right==L"방향" && words_of(s,BShare1).right==L"120%","추천값");
        press(s,BFrontPlain);check(!changed(s),"back to the original");
        for(int form=0;form<Places;++form) {State q;q.form=form;q.both=false;const unsigned f=chosen(q);for(int i=0;i<facing::CellsAround;++i)pick_cell(q,i);
            facing::Own o;const facing::Rule *r=sedit::common_front(q.value,f,o);check(r && facing::reach(*r)>0,"some cell is always attacked");
            for(int i=0;i<facing::CellsAround;++i)pick_cell(q,i);
            check(sedit::common_attacks(q.value,f),"and twice");}
        State one;one.form=0;one.both=false;for(int i=0;i<6;++i)pick_cell(one,i);{facing::Own o;const facing::Rule *r=sedit::common_front(one.value,1,o);check(r->attack[0]=='1' && r->attack[1]=='0' && r->attack[5]=='0',"only the one ahead is left");}check(one.note.empty(),"the cells of the first ring: the one ahead stays and the last press is quiet");
        press(s,BTool2);pick_cell(s,0);check(s.value.face[1][sedit::FrontCell]!=0,"a cell becomes the side");s.asking=true;const auto was=s.value;pick_cell(s,1);press(s,BAllPlain);check(s.value==was,"nothing happens behind the question");
    }
    {   // leaving
        State s;press(s,BStat0);type(s,"44");check(leave(s)==Nothing && s.asking,"a value that is not saved: the question");
        check(answer(s,BAskStay)==Nothing && !s.asking && changed(s),"going on");press(s,BClose);check(s.asking && key(s,KeyEscape)==Nothing && !s.asking,"Esc at the question goes on");
        press(s,BClose);check(answer(s,BAskSave)==SaveClose,"save and close");press(s,BClose);check(answer(s,BAskDrop)==Close,"close");
        check(answer(s,BAskSave)==Nothing,"no question, no answer");check(press(s,BSave)==Save,"save");
        press(s,BStat0);type(s,"45");check(press(s,BSave)==Save && sedit::common_stat(s.value,1,0)==45,"save takes what is being typed");
        s.saved=s.value;press(s,BAllPlain);check(sedit::common_plain(s.value) && changed(s),"모두 원작으로");press(s,BUndo);check(!changed(s) && sedit::common_stat(s.value,1,0)==45,"되돌리기");
        press(s,BStat0);type(s,"999");check(leave(s)==Nothing && !s.asking && !s.note.empty(),"a corrected number is shown before the window goes");
    }
    {   // the hexes: every one is found where it is drawn, and lies as facing::angle_of says
        for(int i=0;i<facing::CellsAround;++i) {
            const Spot p=spot_of(i);check(cell_at(p.x,p.y)==i,"the middle of a hex");for(int k=0;k<6;++k)check(cell_at(p.x+30*std::cos(k*1.0471975512),p.y+30*std::sin(k*1.0471975512))==i,"inside a hex");
            check(p.x-kHexR>=0 && p.x+kHexR<=kHexW && p.y-kHexR>=0 && p.y+kHexR<=kHexH,"inside the picture");
            facing::Place at;at.ring=facing::ring_of(i);at.index=i-facing::slot(at.ring,0);double a=std::atan2(p.x-kHexW/2.0,kHexH/2.0-p.y)*1800/3.14159265358979;if(a<-0.5)a+=3600;check(std::abs(a-facing::angle_of(at))<1.5,"its direction");
            const Spot m=spot_of(sedit::common_mirror(i));check(std::abs(m.x+p.x-kHexW)<0.01 && std::abs(m.y-p.y)<0.01,"its mirror");
        }
        check(cell_at(kHexW/2.0,kHexH/2.0)<0 && cell_at(2,2)<0,"the troop itself and the corners are no cell");
        int a=0,d=0;check(!pair_at(3,3,&a,&d) && !pair_at(-1,60,&a,&d) && !pair_at(kTableW,60,&a,&d) && pair_at(kLeftW,kCellH,&a,&d) && a==0 && d==0 && pair_at(kTableW-1,kTableH-1,&a,&d) && a==13 && d==13 && pair_at(5,kCellH*3,&a,&d) && a==2 && d==-1,"the table");
    }
    {   // the pictures
        State s;s.form=2;s.foe=3;sedit::recommend_common(s.value,3);sedit::put_common_match(s.value,2,3,0,120);sedit::put_common_match(s.value,3,4,0,80);sedit::put_common_match(s.value,1,2,0,110);sedit::put_common_match(s.value,1,2,2,20);
        sedit::put_common_match(s.value,6,3,1,30);sedit::put_common_match(s.value,14,13,0,400);sedit::put_common_match(s.value,14,13,1,999);sedit::put_common_match(s.value,14,13,2,999);
        for(const double scale:{0.5,0.6667,1.0,1.3333,2.0}) {
            form_window_picture::Picture h,t;form_window_picture::draw_hexes(s,scale,h);form_window_picture::draw_table(s,scale,t);
            check(h.w==static_cast<int>(kHexW*scale+0.5) && h.h==static_cast<int>(kHexH*scale+0.5) && t.w==static_cast<int>(kTableW*scale+0.5) && t.h==static_cast<int>(kTableH*scale+0.5),"their sizes");
            bool whole=true;for(int y=0;y<t.h;++y)whole=whole && t.left[y]==0 && t.right[y]==t.w;check(whole,"the table is a full box");
            bool bare=true;for(int y=0;y<h.h;++y)bare=bare && (h.left[y]>=h.right[y] || (h.left[y]>0 && h.right[y]<h.w));check(bare && h.left[h.h/2]<h.w/6,"around the hexes the screen stays");
            for(const unsigned v:h.px)if(!(v>>24)) {check(false,"every dot is opaque");break;}
            if(argc>1 && scale==1.0) {const std::wstring at=argv[1];check(write(at+L"\\hexes.bmp",h) && write(at+L"\\table.bmp",t),"written");}
        }
    }
    std::printf("{\"form_window\":{\"checks\":%u,\"failures\":%u}}\n",checks,failures);return failures?1:0;
}
