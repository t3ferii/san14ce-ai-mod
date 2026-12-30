"""The places of the 「진형 규칙」 window (formrules1228; approved design development/proposals/form_rules_title/explorer/make.py): one list for the screen data
(tools/build_native_panels.py) and for the program (src/form_window_layout.h, written by this file and compared by check_panel_pins).
  python -X utf8 tools/form_window_layout.py --apply"""
import math,sys
from pathlib import Path
P=Path(__file__).resolve().parents[1]
KTID,NAME=0x511B0BDC,'11_01_07_00_sekisho0_en'
ASK_KTID,ASK_NAME=0xF32E7032,'11_01_03_00_info_city0_en'
W,H,X,Y=1840,1032,40,24
AW,AH,AX,AY=960,250,480,400
GOLD=(255,223,112);PALE=(240,233,183)   # the game's text colours 5 and 18, as in the design
R=47;HEX_W,HEX_H=round(R*11.4),round(R*12.4)
CELL_W,CELL_H,LEFT_W=106,46,110;TABLE_W,TABLE_H=LEFT_W+CELL_W*14,CELL_H*15
MX,MW=364,790;HEX_X,HEX_Y=MX+(MW-HEX_W)//2,196
RX=1184;RW=W-34-RX
TABLE_X,TABLE_Y=(W-TABLE_W)//2,136
FOOT=H-66
STD,FIRST,MID,LAST=(3,0),(0x12,1),(0x13,1),(0x14,1)
MAIN,TABLE,BOTH=1,2,3
texts,buttons=[],[]   # texts (name,page,x,y,w,h,size,colour,align); buttons (name,page,x,y,w,h,(style,kind),cells)
def text(name,page,x,y,w,h,size,colour,align=0):texts.append((name,page,x,y,w,h,size,colour,align))
def button(name,page,x,y,w,look=STD,cells=0,h=48):buttons.append((name,page,x,y,w,h,look,cells))
def segments(name,page,x,y,w,n):
    for i in range(n):button('%s%d'%(name,i),page,x+i*w,y,w,FIRST if i==0 else LAST if i==n-1 else MID)
text('title',BOTH,34,22,260,36,32,GOLD);text('note',BOTH,300,24,1130,32,24,PALE)
y=92
for i in range(14):
    if i in (0,8,11):text('group%d'%(0,8,11).index(i),MAIN,38,y,200,30,22,GOLD);y+=32
    button('form%d'%i,MAIN,34,y,316,MID,1,52);y+=54
text('front',MAIN,MX,92,300,34,26,GOLD)
button('front_table',MAIN,MX+MW-350,84,170);button('front_plain',MAIN,MX+MW-170,84,170)
segments('tool',MAIN,MX,140,130,4);button('both',MAIN,MX+MW-230,140,230)
text('up',MAIN,MX,198,120,30,22,PALE)
y=HEX_Y+HEX_H+8;half=(MW-16)//2
button('share0',MAIN,MX,y,half,MID,1);button('share1',MAIN,MX+half+16,y,half,MID,1);y+=60
text('stats',MAIN,MX,y+4,240,34,26,GOLD);text('stats_first',MAIN,MX+250,y+6,360,30,22,PALE);button('stats_plain',MAIN,MX+MW-170,y-4,170);y+=50
for k in range(5):button('stat%d'%k,MAIN,MX+k*159,y,154,MID,1)
text('match',MAIN,RX,92,300,34,26,GOLD);button('table_open',MAIN,W-34-170,84,170)
segments('side',MAIN,RX,140,RW//2,2)
for i in range(14):button('foe%d'%i,MAIN,RX+i//7*(RW//2+3),196+i%7*50,RW//2-3,MID,1)
y=562;text('pair',MAIN,RX,y,RW,32,24,GOLD);y+=38
for k in range(3):button('pair%d'%k,MAIN,RX,y,RW,MID,1);y+=52
text('example',MAIN,RX,y+4,RW,30,22,PALE);y+=42;button('pair_plain',MAIN,W-34-304,y+4,304)
text('table_note',TABLE,34,88,1500,32,24,PALE);button('table_close',TABLE,W-34-170,80,170)
y=TABLE_Y+TABLE_H+10;text('table_pair',TABLE,34,y+8,240,32,26,GOLD)
for k in range(3):button('table%d'%k,TABLE,280+k*440,y,430,MID,1)
button('table_plain',TABLE,W-34-170,y,170)
text('foot',BOTH,34,FOOT+8,880,32,24,PALE)
button('undo',BOTH,W-34-2*192-264-192,FOOT,180);button('all_plain',BOTH,W-34-2*192-264,FOOT,252);button('save',BOTH,W-34-2*192,FOOT,180);button('close',BOTH,W-34-192+12,FOOT,180)
ask_texts=[('ask_text',1,40,50,880,34,28,GOLD,1)]
ask_buttons=[('ask_save',1,30,160,270,48,STD,0),('ask_drop',1,312,160,336,48,STD,0),('ask_stay',1,660,160,270,48,STD,0)]
def presets(kind,w,h,t,b):   # the frame twice more under everything (its own drawing is see-through), then the words, then the buttons
    return [(b'Preset_zzmod_%s_back%d'%(kind,i),0,0,w,h) for i in range(2)]+[(b'Preset_zzmod_%s_%s'%(kind,q[0].encode()),q[2],-q[3],q[4],q[5]) for q in t+b]
PRESETS=presets(b'frw',W,H,texts,buttons);ASK_PRESETS=presets(b'fra',AW,AH,ask_texts,ask_buttons)
SPECS={b'Preset_zzmod_%s_%s'%(k,q[0].encode()):q for k,t in ((b'frw',texts),(b'fra',ask_texts)) for q in t}
def cells(w,h):   # the two texts of a row: the word from the left, the value to the right
    k=round(w*(.6 if w<200 else .3 if w<330 else .5));return (18,(h-26)//2,k-18,26,24,3,k,(h-24)//2,w-k-18,24,22,5)
def header():
    o=['#pragma once','// Written by tools/form_window_layout.py (--apply): the places of the 「진형 규칙」 window. Not edited by hand; build_native_panels.py puts the same list into the screen data.','#include <stdint.h>','namespace form_window_layout {',
       'constexpr char kName[]="%s",kAskName[]="%s";'%(NAME,ASK_NAME),
       'constexpr int kX=%d,kY=%d,kW=%d,kH=%d,kAskX=%d,kAskY=%d,kAskW=%d,kAskH=%d;'%(X,Y,W,H,AX,AY,AW,AH),
       'constexpr int kHexX=%d,kHexY=%d,kHexW=%d,kHexH=%d,kHexR=%d,kTableX=%d,kTableY=%d,kTableW=%d,kTableH=%d,kLeftW=%d,kCellW=%d,kCellH=%d;'%(HEX_X,HEX_Y,HEX_W,HEX_H,R,TABLE_X,TABLE_Y,TABLE_W,TABLE_H,LEFT_W,CELL_W,CELL_H),
       'constexpr uint8_t PMain=%d,PTable=%d;'%(MAIN,TABLE),'struct Text {const char *name;int node;uint8_t page;};','struct Button {const char *name;int node;uint8_t page,style,kind,cells;int cell[12];};']
    camel=lambda n:''.join(p.capitalize() for p in n.split('_'))
    for tag,t,b in (('',texts,buttons),('Ask',ask_texts,ask_buttons)):
        first=39;o.append('enum %sTexts:int {%s,%sTextCount};'%(tag,','.join('T'+camel(q[0]) for q in t),tag))
        o.append('enum %sButtons:int {%s,%sButtonCount};'%(tag,','.join('B'+camel(q[0]) for q in b),tag))
        o.append('constexpr int k%sNodes=%d;'%(tag,first+len(t)+len(b)))
        o.append('constexpr Text k%sTexts[]={%s};'%(tag,','.join('{"%s",%d,%d}'%(q[0],first+i,q[1]) for i,q in enumerate(t))))
        o.append('constexpr Button k%sButtons[]={'%tag)
        for i,q in enumerate(b):o.append('    {"%s",%d,%d,0x%X,%d,%d,{%s}},'%(q[0],first+len(t)+i,q[1],q[6][0],q[6][1],2 if q[7] else 0,','.join(map(str,cells(q[4],q[5]))) if q[7] else '0'))
        o.append('};')
    return '\n'.join(o+['}',''])
def check():
    for t,b,w,h in ((texts,buttons,W,H),(ask_texts,ask_buttons,AW,AH)):
        every=[q[:6] for q in t+b];assert len({q[0] for q in every})==len(every)
        for q in every:assert 0<=q[2] and q[2]+q[4]<=w and 0<=q[3] and q[3]+q[5]<=h,('inside the window',q)
        for q in b:assert q[4]>=108 and q[5]>=48,('a button is 48 tall and 108 wide or more',q)
        for i,p in enumerate(every):
            for q in every[i+1:]:
                if p[1]&q[1]:assert p[2]+p[4]<=q[2] or q[2]+q[4]<=p[2] or p[3]+p[5]<=q[3] or q[3]+q[5]<=p[3],('two things on one place',p,q)
        for area,page in (((HEX_X,HEX_Y,HEX_W,HEX_H),MAIN),((TABLE_X,TABLE_Y,TABLE_W,TABLE_H),TABLE)) if w==W else ():
            for q in every:assert not q[1]&page or q[2]+q[4]<=area[0] or area[0]+area[2]<=q[2] or q[3]+q[5]<=area[1] or area[1]+area[3]<=q[3],('under our drawing',q)
check()
if __name__=='__main__':
    f=P/'src/form_window_layout.h'
    if '--apply' in sys.argv:f.write_text(header(),encoding='utf-8',newline='\n')
    print(dict(nodes=39+len(texts)+len(buttons),ask=39+len(ask_texts)+len(ask_buttons),same=f.exists() and f.read_text(encoding='utf-8')==header()))
