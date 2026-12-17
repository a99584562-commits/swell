#include "../Ripple.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
    for(int k=0;k<11;k++){
        Ride a;
        Ripple ripple;
        float maxWave=0;
        for(int f=0;f<3600&&!a.crash;f++){
            float t=f*step;
            Input i;
            i.weight=(a.phase<=Catch||k==10)?1:0;
            if(k==1)i.weight=t<.83f?1:0;
            if(k==2)i.turn=-1;
            if(k==3)i.crouch=t>.8f;
            if(k!=4&&a.phase==Catch&&a.ready>.37f)i.crouch=true;
            if(k==5&&a.phase>=Rise)i.turn=1;
            if(k>=6&&k<=9){
                if(t>7.55f&&t<8.15f)i.crouch=true;
                i.grab=k>6&&a.air>0;
                if(k>=8&&a.air>0&&a.air<(k==8?.68f:.5f))i.turn=1;
            }
            a.update(i,step);
            assert(std::isfinite(a.y)&&std::isfinite(a.speed)&&std::isfinite(a.rock));
            if(k==0||k==8){
                ripple.advance(a);
                for(float h:ripple.h){assert(std::isfinite(h));maxWave=std::max(maxWave,abs(h));}
            }
        }
        printf("%d: %.2fs %.1fm  top %.1f  turns %d  air %.2f  barrels %d  score %d  ripple %.3f  %s\n",k,a.sea.t,a.distance,a.peak,a.turns,a.hang,a.barrels,a.points,maxWave,a.reason);
        if(k==0||k==8)assert(maxWave>0&&maxWave<.45f);
        if((k>=1&&k<=5)||k==9)assert(a.crash);
        else assert(!a.crash&&a.distance>180&&a.barrels&&a.points>500);
        if(k==8)assert(a.points>1450&&a.hang>.9f);
        if(k==9)assert(a.points==0);
        a.reset();assert(a.phase==Paddle&&!a.crash&&a.points==0);
    }
}
