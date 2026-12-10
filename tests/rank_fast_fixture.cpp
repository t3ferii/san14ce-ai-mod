// rank_fast: the fast comparator (src/rank_fast.h compare) gives the same answer as the asm model of the original 97700
// (reference, relation blocks included) for every direction flag pair, key, ability sum and relation grade, when the pow base
// passes constant_ok; and constant_ok refuses bases for which the relation blocks could change the answer. Mock check only:
// the in-game proof is the diagnostic build's shadow compare (rank_fast_day mismatches).
#include "../src/rank_fast.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <limits>
namespace {
struct Rng {uint64_t s;unsigned next(unsigned n) {s^=s<<13;s^=s>>7;s^=s<<17;return static_cast<unsigned>(s%n);}};
struct Officer {int key,force,might;};
int failures=0,checks=0;
void expect(bool ok,const char *what,long long a=0,long long b=0) {
    ++checks;if(!ok) {++failures;if(failures<20)std::printf("FAIL %s (%lld %lld)\n",what,a,b);}
}
unsigned fast(int f8,int fc,const Officer &a,const Officer &b,unsigned *key_calls=nullptr,unsigned *ability_calls=nullptr) {
    return rank_fast_core::compare(f8,fc,&a,&b,
        [&](const Officer *o) {if(key_calls)++*key_calls;return o->key;},
        [&](const Officer *o,int i) {if(ability_calls)++*ability_calls;return i==1?o->might:o->force;});
}
}
int main() {
    Rng rng{0x9E3779B97F4A7C15ull};
    const int flags[4][2]={{0,0},{0,1},{1,0},{1,1}};
    const double bases[]={2.0,0.5,1.0,-3.0,10.0,1e-30,1e30,0.0};
    // 1. Equivalence over random officers, every flag pair, every grade pair the loops can produce (both 0 or both 1..5).
    for(double c:bases) {
        const bool ok=rank_fast_core::constant_ok(c) || c==0.0;
        if(!ok)continue;
        for(unsigned n=0;n<200000;++n) {
            const int *f=flags[rng.next(4)];
            Officer a{static_cast<int>(rng.next(30000))-(rng.next(20)==0?30000:0),static_cast<int>(rng.next(130)),static_cast<int>(rng.next(130))};
            Officer b{rng.next(4)==0?a.key+static_cast<int>(rng.next(1999))-999:static_cast<int>(rng.next(30000)),
                      static_cast<int>(rng.next(130)),static_cast<int>(rng.next(130))};
            if(rng.next(8)==0) {b.force=a.force;b.might=a.might;}
            const bool empty1=rng.next(10)==0,empty2=rng.next(10)==0;
            const int ma1=empty1?0:1+static_cast<int>(rng.next(5)),mb1=empty1?0:1+static_cast<int>(rng.next(5));
            const int ma2=empty2?0:1+static_cast<int>(rng.next(5)),mb2=empty2?0:1+static_cast<int>(rng.next(5));
            const unsigned want=rank_fast_core::reference(f[0],f[1],a.key,b.key,a.force+a.might,b.force+b.might,c,ma1,mb1,ma2,mb2);
            expect(fast(f[0],f[1],a,b)==want,"fast == reference",a.key,b.key);
        }
    }
    // 2. Exhaustive small grid: keys around the 1000 boundaries (signed truncation), sums equal / not, all flags, all grades.
    const int keys[]={-2001,-1999,-1000,-999,-1,0,1,999,1000,1001,1999,2000,2999,3000,5000};
    for(const auto &f:flags)for(int ka:keys)for(int kb:keys)for(int s=0;s<3;++s)
        for(int g=0;g<=5;++g)for(int h=(g?1:0);h<=(g?5:0);++h) {
            Officer a{ka,50,50},b{kb,s==0?50:(s==1?40:60),50};
            const unsigned want=rank_fast_core::reference(f[0],f[1],ka,kb,100,b.force+50,2.0,g,h,g,h);
            expect(fast(f[0],f[1],a,b)==want,"grid fast == reference",ka,kb);
        }
    // 3. Call order and count: two key reads always, four ability reads only on a key tie.
    {Officer a{3500,70,80},b{3999,70,80},c{4000,1,1};unsigned k=0,ab=0;
     fast(0,1,a,b,&k,&ab);expect(k==2 && ab==4,"tie reads keys then abilities",k,ab);
     k=ab=0;fast(0,1,a,c,&k,&ab);expect(k==2 && ab==0,"no tie reads keys only",k,ab);}
    // 4. The guard: bases where pow(c, 0..5) overflows or vanishes are refused, and the reference shows why.
    expect(rank_fast_core::constant_ok(2.0),"c = 2.0 (build 1a4a447d) accepted");
    expect(!rank_fast_core::constant_ok(std::numeric_limits<double>::quiet_NaN()),"NaN refused");
    expect(!rank_fast_core::constant_ok(std::numeric_limits<double>::infinity()),"inf refused");
    expect(!rank_fast_core::constant_ok(1e300),"1e300 refused");
    expect(!rank_fast_core::constant_ok(1e-300),"1e-300 refused");
    {   // c = 1e100, dir false: block 1 gives A pow(c,5)*0 = inf*0 = NaN -> +1 but B pow(c,1)*0 = 0 -> -1, so the keys split
        // (4 vs 2 -> B > A false) where c = 2.0 keeps them tied and the sums decide (B 120 > A 100 -> true).
        const unsigned r=rank_fast_core::reference(1,1,2000,2000,100,120,1e100,5,1,1,1);
        const unsigned plain=rank_fast_core::reference(1,1,2000,2000,100,120,2.0,5,1,1,1);
        expect(r!=plain,"a refused base can change the original answer (why the guard exists)",r,plain);
    }
    std::printf("{\"status\":\"%s\",\"checks\":%d,\"failures\":%d,\"gameplay_verified\":false}\n",failures?"failed":"rank_fast_fixture_passed",checks,failures);
    return failures?1:0;
}
