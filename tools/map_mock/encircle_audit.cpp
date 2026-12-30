// 포위점령 점검(imjin1226-27): 도우미의 계산(src/encircle_core.h)을 그대로 불러 전장의 이웃 표를 잰다. encircle_check.js가 표를 만들고 결과를 읽는다.
// 입력 줄: 번호 예외 주인 종류 이웃수 이웃…   출력: 한 곳(1)·두 곳(2)을 뺏기면 저절로 넘어가는 지역. s = 땅 모양만(모두 한 세력, 적은 땅 없음), n = 시작할 때의 주인
#include "../../src/encircle_core.h"
#include <cstdio>
#include <cstdlib>
using namespace encircle_core;
int main(int argc,char **argv) {
    if(argc<2)return 1;
    FILE *f=nullptr;if(fopen_s(&f,argv[1],"r") || !f)return 1;
    static Map now,shape;static Hostile h;int r,e,o,k,n;bool force[kForces]={};
    while(fscanf_s(f,"%d %d %d %d %d",&r,&e,&o,&k,&n)==5) {
        if(r<1 || r>=kRegions || n<0 || n>8 || o<0 || o>=kForces)return 2;
        now.edge[r]=e!=0;now.owner[r]=static_cast<uint8_t>(o);now.n[r]=static_cast<uint8_t>(n);now.hard[r]=k==16||k==17;force[o]=true;
        for(int j=0;j<n;++j) {int q;if(fscanf_s(f,"%d",&q)!=1)return 2;now.adj[r][j]=static_cast<uint16_t>(q);}
    }
    fclose(f);shape=now;for(int i=1;i<kRegions;++i)shape.owner[i]=1;
    for(int a=0;a<kForces;++a)for(int b=0;b<kForces;++b)h.h[a][b]=a!=b;
    const auto show=[&](char c,const std::vector<Find> &v,const Map &m) {
        for(const Find &x:v) {printf("%c %d %d %d %d",c,x.force,m.owner[x.a],x.a,x.b);for(int i=1;i<kRegions;++i)if(x.gain[i])printf(" %d",i);printf("\n");}
    };
    bool from[kForces];std::vector<Find> v;
    for(bool &b:from)b=true;
    solve(shape,h,2,from,0,true,v);show('s',v,shape);
    for(int p=1;p<46;++p)if(force[p]) {v.clear();solve(now,h,p,from,0,true,v);show('n',v,now);}
    return 0;
}
