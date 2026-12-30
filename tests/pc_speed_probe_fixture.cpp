// pc_speed_probe.h (s62d): the ring is one cycle, two snapshots give each program's and each game thread's share, nothing is invented
// for a program that started in between, and a reading logs its four kinds of line. The numbers of this PC are not judged.
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../src/pc_speed_probe.h"
using namespace pc_speed_probe;
static unsigned checks;
static void check(bool v,const char *what) {++checks;if(!v) {printf("{\"status\":\"pc_speed_probe_fixture_failed\",\"check\":%u,\"what\":\"%s\"}\n",checks,what);exit(1);}}
static std::vector<std::string> lines;static unsigned last_a,last_b,last_h;
static void log_line(const char *n,unsigned a,unsigned b,unsigned h) {lines.push_back(n);last_a=a;last_b=b;last_h=h;}
struct Made {uint32_t id;const wchar_t *name;uint64_t created,kernel,user;std::vector<Thread> threads;};
static Thread thread_of(uint32_t id,uint64_t created,uint64_t used,ULONG switches) {
    Thread t={};t.thread=reinterpret_cast<HANDLE>(static_cast<uintptr_t>(id));t.created.QuadPart=static_cast<LONGLONG>(created);
    t.user.QuadPart=static_cast<LONGLONG>(used);t.switches=switches;return t;
}
static std::vector<uint8_t> snapshot(const std::vector<Made> &list) {
    std::vector<uint8_t> out;
    for(size_t i=0;i<list.size();++i) {
        const Made &m=list[i];const size_t at=out.size(),size=offsetof(Process,thread)+(m.threads.size()+1)*sizeof(Thread);
        out.resize(at+size);
        Process &p=*reinterpret_cast<Process *>(out.data()+at);
        p.next=i+1<list.size()?static_cast<ULONG>(size):0;p.threads=static_cast<ULONG>(m.threads.size());
        p.id=reinterpret_cast<HANDLE>(static_cast<uintptr_t>(m.id));p.created.QuadPart=static_cast<LONGLONG>(m.created);
        p.kernel.QuadPart=static_cast<LONGLONG>(m.kernel);p.user.QuadPart=static_cast<LONGLONG>(m.user);
        p.name=m.name;p.name_bytes=static_cast<USHORT>(wcslen(m.name)*sizeof(wchar_t));
        for(size_t t=0;t<m.threads.size();++t)p.thread[t]=m.threads[t];
    }
    return out;
}
int main() {
    {   // one closed ring: every line once, then the start again
        constexpr unsigned lines_in=4096;static uint8_t block[lines_in*kStep];make_ring(block,lines_in);
        std::vector<bool> seen(lines_in);unsigned at=0,n=0;
        for(;!seen[at];at=walk(block,at,1)) {seen[at]=true;++n;}
        check(n==lines_in && at==0 && walk(block,0,lines_in)==0,"the ring goes through every line once");
    }
    constexpr uint64_t ms=10000;   // 100 ns units
    static Book book;Report r;
    const uint32_t self=77;
    auto a=snapshot({{0,L"",0,900*ms,0,{}},{self,L"game.exe",5,100*ms,50*ms,{thread_of(1,5,40*ms,10),thread_of(2,6,60*ms,20)}},
                     {10,L"samsunginternet.exe",7,200*ms,0,{}},{11,L"svc",8,0,30*ms,{}}});
    check(!compare(book,a.data(),self,r) && book.processes==3 && book.threads==2,"the first snapshot has nothing to compare with; the idle entry is left out");
    auto b=snapshot({{0,L"",0,5900*ms,0,{}},{self,L"game.exe",5,400*ms,150*ms,{thread_of(1,5,340*ms,90),thread_of(2,6,160*ms,30),thread_of(3,9,70*ms,5)}},
                     {10,L"samsunginternet.exe",7,900*ms,0,{}},{11,L"svc",8,0,35*ms,{}},{12,L"new.exe",40,60*ms,0,{}},{10,L"x",41,20*ms,0,{}}});
    check(compare(book,b.data(),self,r),"the second snapshot is compared");
    check(r.game==400*ms && r.others==(700+5+60+20)*ms,"the game's time and the other programs' time, idle not counted");
    check(r.process[0].id==10 && r.process[0].ms==700 && r.process[0].extra==0x73616D73 && r.process[1].id==12 && r.process[1].ms==60 && r.process[2].ms==20,
          "the busiest programs in order, the name's first letters readable, a program that started in between counts from 0");
    check(r.thread[0].id==1 && r.thread[0].ms==300 && r.thread[0].extra==90 && r.thread[1].id==2 && r.thread[1].ms==100 && r.thread[2].id==3 && r.thread[2].ms==70 && !r.thread[3].ms,
          "the game's threads in order");
    check(compare(book,b.data(),self,r) && !r.game && !r.others && !r.process[0].ms,"the same snapshot again: nobody worked");
    // the real thing once: the list lines come with the first reading from the second list on, and the numbers are possible
    check(prepare(&log_line),"the blocks and the system call are there");
    lines.clear();reading();
    check(lines.size()==1 && lines[0]=="pc_speed" && last_a>0 && last_b>0 && last_h>0,"first reading: the speeds only");
    for(unsigned i=0;i<kListEvery-1;++i)reading();
    check(lines.size()==kListEvery,"the list is read every third time");
    // 120 ms of our own work, by this thread's CPU time: on a PC busy with other checks 120 ms of the clock gave it less than 50 (map1223-66)
    const auto used=[] {FILETIME c,e,k,u;GetThreadTimes(GetCurrentThread(),&c,&e,&k,&u);
        return ((static_cast<uint64_t>(k.dwHighDateTime)<<32|k.dwLowDateTime)+(static_cast<uint64_t>(u.dwHighDateTime)<<32|u.dwLowDateTime))/10000;};
    const uint64_t before=used();const LONGLONG until=now();
    while(used()-before<120 && static_cast<double>(now()-until)*probe.tick_ns<10e9)sink=register_work(1000);
    reading();
    unsigned loads=0,threads=0;for(const auto &l:lines) {loads+=l=="pc_load";threads+=l=="pc_thread";}
    check(loads==1 && threads>=1 && last_b>=50,"the second list gives the shares and names this busy thread");
    printf("{\"status\":\"pc_speed_probe_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
