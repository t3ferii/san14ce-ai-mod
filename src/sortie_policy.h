#pragma once
namespace sortie {
constexpr unsigned none=48400, size=7;
constexpr unsigned seats=9;   // a departure: the seven seats of the formation + two more support seats 7 and 8 (sortie1228-4)
// Slots are clockwise from north; slot 6 is the center.
inline unsigned neighbor(unsigned hex,unsigned direction) {
    static const int dx[6]={0,1,1,0,-1,-1};
    static const int dy[2][6]={{-1,0,1,1,1,0},{-1,-1,0,1,0,-1}};
    if(hex>=none || direction>=6)return none;
    int x=static_cast<int>(hex%220),y=static_cast<int>(hex/220);
    y+=dy[x&1][direction];x+=dx[direction];
    return x>=0 && x<220 && y>=0 && y<220?static_cast<unsigned>(y*220+x):none;
}
inline unsigned slot_hex(unsigned center,unsigned slot,unsigned facing) {
    return slot==6?center:neighbor(center,(slot+facing)%6);
}
inline bool siege(unsigned formation) {return formation>=8 && formation<=10;}
inline unsigned role(unsigned slot) {return slot==0 || slot==1 || slot==5?0:slot==3 || slot>=7?2:1;}
// support: a woman who only leaves in a support seat (응원, 악주, 경국). aid: the support traits of anyone, man or woman (sortie1228-4);
// a man with them is still a candidate for the main seats and takes a support seat only when no main seat took him.
constexpr unsigned aid_cheer=1,aid_music=2,aid_assist=4;   // 응원, 악주, 보좌
// led: the soldiers he can lead (capacity stays 1,000 for a woman of the support seats, so no main seat takes her).
struct Officer {unsigned id,mask,capacity,support;int score;bool gate=false;unsigned aid=0,led=0;};
inline bool accepts(const Officer &p,unsigned slot) {
    unsigned rear=(1u<<3)|(1u<<7)|(p.gate?(7u<<8):0u)|(slot==6?((1u<<1)|(1u<<4)):0u);
    return role(slot)==0?p.capacity>=3000 && (p.mask&((1u<<1)|(1u<<4)|(1u<<7)))!=0:
        role(slot)==1?p.capacity>=1500 && (p.mask&rear)!=0:(p.support || p.aid) && p.capacity>=1000 && (p.mask&0xfe)!=0;
}
// wedge: only officers who hold 안행 (formation 3) are tried for this seat.
inline bool match(unsigned slot,const Officer *people,unsigned count,int *owners,bool *seen,bool wedge=false) {
    for(unsigned i=0;i<count;++i)if(!seen[i] && accepts(people[i],slot) && (!wedge || (people[i].mask&(1u<<3)))) {
        seen[i]=true;
        if(owners[i]<0 || match(static_cast<unsigned>(owners[i]),people,count,owners,seen)) {
            owners[i]=static_cast<int>(slot);return true;
        }
    }
    return false;
}
// Main units (fronts and wedges, support seats apart) by the soldiers that leave (sortie1228-1, user 2026-12-28 「5만명 6만명 기준으로 늘려서」).
// unit_count_most = the table before it: the power roster adds units up to that number when the officers cannot lead every soldier.
inline unsigned unit_count(unsigned budget) {
    return budget>=60000?6u:budget>=50000?5u:budget>=30000?4u:budget>=15000?3u:budget>=4500?2u:0u;
}
inline unsigned unit_count_most(unsigned budget) {
    return budget>=32000?6u:budget>=24000?5u:budget>=16000?4u:budget>=9000?3u:budget>=4500?2u:0u;
}
// Support seats by the same table: one with two main units, two with three, three from four on.
inline unsigned support_count(unsigned budget) {const unsigned n=unit_count(budget);return n<2?0u:n>=4?3u:n-1;}
inline bool roster(const Officer *people,unsigned count,unsigned *selected,unsigned budget=0xFFFFFFFFu,unsigned limit=7) {
    if(count<2 || count>128)return false;
    int owners[128];for(unsigned i=0;i<count;++i)owners[i]=-1;
    // local101 (user 2026-11-13 "안행진을 최우선 기준으로 놓고 어린 방원 편성", chosen: 안행 먼저 뽑고 앞줄은 어린·방원):
    // the middle/rear seats 6, 2, 4 first take officers who hold 안행 and those seats stay theirs; then the fronts
    // 0, 1, 5 (어린/방원/추행), then what is left of the rear seats, then the support seat. If that leaves the two
    // required seats (front 0, center 6) empty or seats fewer officers than the earlier way (fronts first), the
    // earlier matching is used. Seats 2 and 4 are tried before the center, which also takes 어린/방원.
    for(unsigned i=0;i<7;++i)selected[i]=128;
    int plain[128];unsigned seated[2]={0,0};
    for(unsigned pass=0;pass<2;++pass) {   // pass 0 = the earlier matching, pass 1 = 안행 holders first
        for(unsigned i=0;i<count;++i)owners[i]=-1;
        bool kept[128]={};
        if(pass==1) {
            for(unsigned slot:{2u,4u,6u}) {bool seen[128]={};match(slot,people,count,owners,seen,true);}
            for(unsigned i=0;i<count;++i)kept[i]=owners[i]>=0;
        }
        const unsigned order[7]={0,6,1,5,2,4,3};
        for(unsigned slot:order) {
            bool taken=false;for(unsigned i=0;i<count;++i)if(owners[i]==static_cast<int>(slot))taken=true;
            if(taken)continue;
            bool seen[128]={};for(unsigned i=0;i<count;++i)seen[i]=kept[i];
            match(slot,people,count,owners,seen);
        }
        bool front=false,center=false;
        for(unsigned i=0;i<count;++i)if(owners[i]>=0) {++seated[pass];front|=owners[i]==0;center|=owners[i]==6;}
        if(pass==0)for(unsigned i=0;i<count;++i)plain[i]=owners[i];
        else if(!front || !center || seated[1]<seated[0])for(unsigned i=0;i<count;++i)owners[i]=plain[i];
    }
    for(unsigned i=0;i<count;++i)if(owners[i]>=0)selected[owners[i]]=i;
    if(selected[0]>=count || selected[6]>=count || limit<2)return false;
    unsigned minimum=3000+1500,number=2;
    if(budget<minimum)return false;
    // Seats added as the budget grows (unit_count): rear 2, front 1, rear 4, front 5, then support 3.
    const unsigned units=unit_count(budget);
    const unsigned priority[5]={2,1,4,5,3};
    for(unsigned slot:priority)if(selected[slot]<count) {
        bool wanted=slot==2?units>=3:slot==1?units>=4:slot==4?units>=5:slot==5?units>=6:true;
        unsigned base=slot==3?1000:role(slot)==0?3000:1500;
        if(!wanted || number>=limit || budget-minimum<base)selected[slot]=128;
        else {minimum+=base;++number;}
    }
    return true;
}
// The most soldiers a seat may take. sortie1228-11 (user 2026-12-28 「주유같은 장수는 지원자리에가도 병력 배분을 좀 더 받을 수 있게하자 1000명
// 고정하지말고 통솔 80이상 보좌 악주 응원 장수들」): 통솔 80 or more with one of those traits = what he can lead, every other support unit 1,000.
constexpr int kStrongAid=80;
inline unsigned seat_capacity(const Officer &p,int lead,unsigned slot) {
    if(role(slot)!=2)return p.capacity;
    return p.aid && lead>=kStrongAid && p.led>1000?p.led:1000u;
}
inline unsigned formation(const Officer &p,unsigned slot) {
    if(role(slot)==1 && p.gate)for(unsigned f=8;f<=10;++f)if(p.mask&(1u<<f))return f;
    if(role(slot)==1 && (p.mask&(1u<<3)))return 3;
    if(p.mask&(1u<<4))return 4;
    if(p.mask&(1u<<1))return 1;
    if(p.mask&(1u<<3))return 3;
    for(unsigned f=2;f<=7;++f)if(p.mask&(1u<<f))return f;
    return 0;
}
// capacity: seat_capacity of each seat, 0 = empty. A support seat starts from 1,000 and grows as slowly as a wedge does, so with room left
// in the main seats it never gets more than one of them.
inline bool allocate(const unsigned *capacity,unsigned available,unsigned *out,unsigned fronts=(1u<<0)|(1u<<1)|(1u<<5)) {
    unsigned total=0,minimum=0;
    for(unsigned i=0;i<seats;++i) {
        out[i]=0;if(!capacity[i])continue;
        unsigned base=role(i)==2?1000:(fronts&(1u<<i))?3000:1500;
        if(capacity[i]<base)return false;
        total+=capacity[i];out[i]=base;minimum+=base;
    }
    if(available<minimum)return false;
    unsigned remaining=(total<available?total:available)-minimum;
    while(remaining) {
        bool changed=false;
        for(unsigned i=0;i<seats && remaining;++i) {
            if(!capacity[i])continue;
            unsigned grant=role(i)!=2 && (fronts&(1u<<i))?250:100;
            if(grant>capacity[i]-out[i])grant=capacity[i]-out[i];
            if(grant>remaining)grant=remaining;
            out[i]+=grant;remaining-=grant;changed|=grant!=0;
        }
        if(!changed)return false;
    }
    return true;
}
// 2026-12-06 combat unification stage 2 (docs/COMBAT_REDESIGN.md 10.9; 11-30 proposal G, user heuristic 「통솔/100 × 진형 공격·방어
// 계수 × 진형강화 × 친애 + 전열 시너지」, 「안행진은 무조건 우선순위」, 「개성의 공/방 증가 … 계산에 넣어줘」): the siege roster is chosen
// by a simple power score instead of the fixed seat order.
// - Unit power = 통솔/100 × formation value (front: defense, wedge: attack) × (100 + 진형강화)/100 × 1.1 with a 친애 partner in the
//   roster (the original combo bonus +10 % per unit, 2B1B10) × (1 + 0.05 × trait steps) (steps: own unconditional trait effects 5/7/19
//   plus the area traits of the other members, clamped to -10..+10 as the original attack / defense inputs do).
// - Soldiers are the health: hold = Σ front defense power × soldiers, attack = Σ (front attack + wedge attack × kWedgeReach) × soldiers;
//   a wedge (안행) strikes from two hexes behind the front line. Score = hold × attack, × (1 + kFrontSynergy) with two fronts or more.
// - Seats: the number of units starts from unit_count (4,500 -> 2, 15,000 -> 3, 30,000 -> 4, 50,000 -> 5, 60,000 -> 6; sortie1228-1). When
//   the picked officers cannot lead every soldier one unit is added at a time, up to unit_count_most; when none leads them all, the roster
//   that leads the most goes. Too few officers for that number = one unit fewer at a time, down to two. Wedges are filled first with 안행 holders by attack power, then the fronts by defense power. From four units on the
//   wedges are never fewer than the fronts (proposal G); within that the score picks the split. The user's table (7 = 3+3+1, 6 = 3+3,
//   5 = 2+3, 4 = 2+2, 3 = 2 + 안행, 2 = 1+1) is the fixture's expectation, not a rule here.
constexpr double kWedgeReach=1.5,kFrontSynergy=0.1,kBond=1.1;
struct Coefficients {int attack[21]={},defense[21]={},boost[21]={};};
// Formation table defaults (KB rules_combat 4.1), used when the game value cannot be read.
inline Coefficients default_coefficients() {
    Coefficients c;
    const int atk[8]={0,30,45,30,10,18,21,5},def[8]={0,30,18,12,40,30,21,5};
    for(unsigned f=1;f<8;++f){c.attack[f]=atk[f];c.defense[f]=def[f];}
    return c;
}
struct Facts {int lead=0;int self_steps=0;int area_steps=0;};
inline int clamp_steps(int s) {return s<-10?-10:s>10?10:s;}
inline double unit_power(int lead,int value,int boost,bool bond,int steps) {
    return lead/100.0*value*(100.0+boost)/100.0*(bond?kBond:1.0)*(1.0+0.05*clamp_steps(steps));
}
inline bool wedge_capable(const Officer &p) {return (p.mask&(1u<<3))!=0 && accepts(p,6);}
// The support seats 3, 7, 8 (1,000 soldiers each) beside the main seats already in `selected`. 2026-12-07 (user 「공성군세 편성할때 …
// (응원,악주) 같이 따라가긴 하나??」): one seat. sortie1228-4 (user 2026-12-28 「응원무장 자리를 늘려서 응원 보좌 악주 개성이 거기에 들어가게 해줘」):
// up to support_count(budget) seats; a trait nobody of the roster has yet first, then the same trait again, 경국 last; 통솔 breaks ties.
// people[0..count) = everyone of the city, also those too weak for a main seat.
inline unsigned seat_supports(const Officer *people,const Facts *facts,unsigned count,unsigned budget,unsigned *selected) {
    selected[3]=selected[7]=selected[8]=128;
    unsigned minimum=0,have=0,seated=0;
    for(unsigned i=0;i<7;++i)if(selected[i]<count) {minimum+=role(i)==0?3000:1500;have|=people[selected[i]].aid;}
    for(unsigned slot:{3u,7u,8u}) {
        if(seated>=support_count(budget) || budget<minimum+1000)break;
        int pick=-1,best=-1,lead=-1;
        for(unsigned k=0;k<count;++k) {
            bool taken=false;for(unsigned i=0;i<seats;++i)if(selected[i]==k)taken=true;
            if(taken || !accepts(people[k],3))continue;
            const int rank=(people[k].aid&~have)?2:people[k].aid?1:0;
            if(rank>best || (rank==best && facts[k].lead>lead)) {best=rank;lead=facts[k].lead;pick=static_cast<int>(k);}
        }
        if(pick<0)break;
        selected[slot]=static_cast<unsigned>(pick);have|=people[pick].aid;minimum+=1000;++seated;
    }
    return seated;
}
// One roster of exactly n main units. likes: stride x stride (row i, column j = i and j in 친애; stride >= count), may be null.
// Returns false when no split forms. out_carried: the soldiers its officers can lead.
inline bool power_units(unsigned n,const Officer *people,const Facts *facts,const unsigned char *likes,unsigned stride,unsigned count,const Coefficients &c,
                        unsigned *selected,unsigned budget,unsigned &out_fronts,unsigned &out_wedges,double &out_score,unsigned &out_carried) {
    const unsigned share=budget/(n+1);
    auto soldiers=[&](unsigned k){return static_cast<double>(people[k].capacity<share?people[k].capacity:share);};
    double best=-1;unsigned best_seats[7];unsigned best_f=0,best_w=0;
    for(unsigned f=1;f<=3 && f<n;++f) {
        const unsigned w=n-f;
        if(w>3 || (n>=4 && w<f))continue;
        bool used[128]={};unsigned wedge[3],front[3],wn=0,fn=0;
        // wedges first: 안행 holders by attack power, then other rear-capable officers
        for(unsigned pass=0;pass<2 && wn<w;++pass) {
            while(wn<w) {
                int pick=-1;double power=-1;
                for(unsigned k=0;k<count;++k) {
                    if(used[k] || people[k].support || !accepts(people[k],6) || (pass==0 && !wedge_capable(people[k])))continue;
                    const unsigned fm=formation(people[k],6);
                    const double v=unit_power(facts[k].lead,c.attack[fm<21?fm:0],c.boost[fm<21?fm:0],false,facts[k].self_steps);
                    if(v>power){power=v;pick=static_cast<int>(k);}
                }
                if(pick<0)break;
                used[pick]=true;wedge[wn++]=static_cast<unsigned>(pick);
            }
        }
        while(fn<f) {
            int pick=-1;double power=-1;
            for(unsigned k=0;k<count;++k) {
                if(used[k] || people[k].support || !accepts(people[k],0))continue;
                const unsigned fm=formation(people[k],0);
                const double v=unit_power(facts[k].lead,c.defense[fm<21?fm:0],c.boost[fm<21?fm:0],false,facts[k].self_steps)*soldiers(k);
                if(v>power){power=v;pick=static_cast<int>(k);}
            }
            if(pick<0)break;
            used[pick]=true;front[fn++]=static_cast<unsigned>(pick);
        }
        if(fn!=f || wn!=w)continue;
        unsigned members[6];unsigned m=0;
        for(unsigned i=0;i<f;++i)members[m++]=front[i];
        for(unsigned i=0;i<w;++i)members[m++]=wedge[i];
        auto bonded=[&](unsigned k){if(!likes)return false;for(unsigned i=0;i<m;++i)if(members[i]!=k && likes[k*stride+members[i]])return true;return false;};
        auto steps=[&](unsigned k){int s=facts[k].self_steps;for(unsigned i=0;i<m;++i)if(members[i]!=k)s+=facts[members[i]].area_steps;return s;};
        double hold=0,attack=0;
        for(unsigned i=0;i<f;++i) {
            const unsigned k=front[i],fm=formation(people[k],0),x=fm<21?fm:0;
            hold+=unit_power(facts[k].lead,c.defense[x],c.boost[x],bonded(k),steps(k))*soldiers(k);
            attack+=unit_power(facts[k].lead,c.attack[x],c.boost[x],bonded(k),steps(k))*soldiers(k);
        }
        for(unsigned i=0;i<w;++i) {
            const unsigned k=wedge[i],fm=formation(people[k],6),x=fm<21?fm:0;
            attack+=unit_power(facts[k].lead,c.attack[x],c.boost[x],bonded(k),steps(k))*soldiers(k)*kWedgeReach;
        }
        const double score=hold*attack*(f>=2?1.0+kFrontSynergy:1.0);
        if(score>best) {
            best=score;best_f=f;best_w=w;
            static const unsigned front_seats[3]={0,1,5},wedge_seats[3]={6,2,4};
            for(unsigned i=0;i<7;++i)best_seats[i]=128;
            for(unsigned i=0;i<f;++i)best_seats[front_seats[i]]=front[i];
            for(unsigned i=0;i<w;++i)best_seats[wedge_seats[i]]=wedge[i];
        }
    }
    if(best<0)return false;
    out_carried=0;
    for(unsigned i=0;i<7;++i) {
        selected[i]=best_seats[i];if(selected[i]>=count)continue;
        const Officer &p=people[selected[i]];
        out_carried+=siege(formation(p,i)) && p.capacity>8000?8000u:p.capacity;
    }
    out_fronts=best_f;out_wedges=best_w;out_score=best;return true;
}
// people[0..strong) are tried for the main seats first, then people[0..count). selected: sortie::seats entries, 128 = empty. limit: main units.
// Returns false when not even two units form (the caller keeps the older roster).
inline bool power_roster(const Officer *people,const Facts *facts,const unsigned char *likes,unsigned stride,unsigned strong,unsigned count,
                         const Coefficients &c,unsigned *selected,unsigned budget,unsigned limit=7,unsigned *out_fronts=nullptr,
                         unsigned *out_wedges=nullptr,double *out_score=nullptr) {
    for(unsigned i=0;i<seats;++i)selected[i]=128;
    if(count<2 || count>128 || strong>count || limit<2)return false;
    if(limit>6)limit=6;
    unsigned least=unit_count(budget),most=unit_count_most(budget);
    if(least>limit)least=limit;
    if(most>limit)most=limit;
    if(least<2)return false;
    const unsigned pools[2]={strong,count},pool_n=strong<count?2u:1u;
    unsigned got[7],f=0,w=0,led=0,best_led=0;double score=0,best=0;unsigned best_f=0,best_w=0;bool found=false;
    auto attempt=[&](unsigned n,unsigned pool) {
        if(pool<2 || !power_units(n,people,facts,likes,stride,pool,c,got,budget,f,w,score,led) || (found && led<=best_led))return;
        found=true;best_led=led;best=score;best_f=f;best_w=w;for(unsigned i=0;i<7;++i)selected[i]=got[i];
    };
    for(unsigned q=0;q<pool_n && !found;++q)for(unsigned n=least;n<=most && best_led<budget;++n)attempt(n,pools[q]);
    for(unsigned n=least-1;n>=2 && !found;--n)for(unsigned q=0;q<pool_n && !found;++q)attempt(n,pools[q]);
    if(!found)return false;
    seat_supports(people,facts,count,budget,selected);
    if(out_fronts)*out_fronts=best_f;
    if(out_wedges)*out_wedges=best_w;
    if(out_score)*out_score=best;
    return true;
}
}
