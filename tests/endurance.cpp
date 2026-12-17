#include "../Rider.hpp"
#include <cassert>
#include <cstdio>
int main(){
    std::mt19937 rnd{2026};Ride a;Rider body;Batch b;
    int caught=0,falls=0,attempts=240,checks=0;
    for(int k=0;k<attempts;k++){
        a.reset();a.assist=k%2==0;
        float turn=0,delay=float(rnd()%130)*.01f;
        for(int frame=0;frame<2200;frame++){
            if(frame%43==0)turn=(int(rnd()%201)-100)*.01f;
            Input i{a.phase==Surf?turn:0.f,float(a.phase<=Catch),a.phase==Catch&&a.ready>delay,false};
            if(a.phase==Surf){i.weight=.65f*sin(frame*.017f);i.crouch=frame%190<76;i.grab=frame%53<33;}
            if(a.phase==Rise&&a.pop==0)caught++;
            a.update(i,step);
            assert(std::isfinite(a.y)&&std::isfinite(a.speed)&&std::isfinite(a.rock));
            if(frame%37==0||a.crash){
                b.clear();body.build(b,a,false);
                for(auto& v:b.verts)for(int j=0;j<3;j++)assert(std::isfinite(v.p[j])&&std::isfinite(v.n[j]));
                checks++;
            }
            if(a.crash){
                falls++;
                for(int j=0;j<265;j++){
                    a.update({},step);
                    assert(simd_length(a.separation)<1.95f);
                }
                break;
            }
        }
    }
    printf("runs %d, pop ups %d, falls %d, finite model checks %d\n",attempts,caught,falls,checks);
}
