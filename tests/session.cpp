#include "session.hpp"
#include "../Rider.hpp"
#include <cassert>
#include <cstdio>
int main(){
    for(int k=0;k<5;k++)for(float delay:{.21f,.58f,.93f}){
        Ride a;
        for(int f=0;f<120*85&&a.distance<214;f++){
            Input i;
            i.weight=a.sea.index==k&&a.phase<=Catch?1:0;
            i.crouch=a.phase==Catch&&a.ready>delay;
            a.update(i,step);
            assert(!a.crash);
        }
        assert(a.sea.index==k&&a.rides==1&&a.distance>=214);
        if(k!=3)assert(a.barrels);
        if(k==2)assert(a.peak>11.f);
    }
    puts("5 profiles x 3 response times: 15 successful takeoffs, 214 m each.");
    Ride a;Rider body;Batch b;
    int seen=0;float record=0,previous=0;
    for(int f=0;f<120*52;f++){
        a.update(sessionInput(a),step);
        seen|=1<<a.recovery;
        if(f%7==0){
            b.clear();body.build(b,a,false);
            for(auto& v:b.verts)for(int j=0;j<3;j++)assert(std::isfinite(v.p[j])&&std::isfinite(v.n[j]));
        }
        assert(a.total>=previous);previous=a.total;
        if(a.sea.index==2)record=std::max(record,a.sea.runningHeight(a.x));
    }
    assert(seen==31&&a.rides==2&&a.falls==1&&a.barrels&&record>15&&a.phase==Surf);
    printf("Skip, catch, fall, surface, swim, remount, catch giant %.1fm, pass barrel. %.1fm total\n",record,a.total);
    for(int k=0;k<3;k++){
        Ride test;
        for(int f=0;f<120*16&&!test.crash;f++){
            Input i;
            i.weight=test.phase<=Catch?1:0;
            i.crouch=test.phase==Catch&&test.ready>.37f;
            if(k==0&&f>1008&&f<1044){i.turn=1;i.release=true;}
            if(k==1&&f>1008&&f<1062)i.turn=-1;
            if(k==1&&f>1082&&f<1156)i.turn=1;
            if(k==2){i.crouch|=f>906&&f<978;i.tailGrab=test.air>0;}
            test.update(i,step);
        }
        assert(!test.crash);
        assert(k==0?test.snaps>0:k==1?test.floaters>0:test.tailCaught&&test.hang>.6f);
    }
    puts("Snap, floater and rear grab landed.");
    Ride kick;
    for(int f=0;f<120*32;f++){
        Input i;
        i.weight=kick.phase<=Catch?1:0;
        i.crouch=kick.phase==Catch&&kick.ready>.32f;
        i.exitWave=kick.sea.index==0&&kick.distance>19;
        kick.update(i,step);
        assert(!kick.crash);
    }
    assert(kick.rides==2&&kick.exits==1&&kick.phase==Surf);
    puts("Kick-out and second takeoff without a fall.");
}
