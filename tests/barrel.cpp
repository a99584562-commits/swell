#include "../Physics.hpp"
#include <cassert>
#include <cstdio>

int main(){
    int tested=0,wet=0;
    for(int k=0;k<5;k++)for(int frame=0;frame<24;frame++){
        Sea sea;sea.wave=Sea::shape(k);
        sea.advance(frame*.37f);
        for(int column=0;column<220;column++){
            float x=column*sea.wave.period;
            Barrel b=sea.barrel(x);
            if(b.fold<.99f)continue;
            tested++;
            auto a=barrelPoint(b,0.f),z=barrelPoint(b,1.f);
            assert(abs(a.x-2.25f)<.001f&&abs(z.x+2.25f)<.001f);
            assert(abs(a.y-sea.height(x,b.crest+a.x*b.width))<.001f);
            assert(abs(z.y-sea.height(x,b.crest+z.x*b.width))<.001f);
            for(float q:{.235f,.464f,.5f,.536f,.765f}){
                V2 p=barrelPoint(b,q-.00001f),r=barrelPoint(b,q+.00001f);
                assert(simd_length(p-r)<.01f);
            }
            for(int j=0;j<=32;j++){
                float q=.235f+.229f*j/32.f;
                V2 span=barrelPoint(b,1-q)-barrelPoint(b,q);
                span.x*=b.width;
                assert(simd_length(span)>.045f*b.height);
            }
            if(b.travel>1.f){
                wet++;
                V2 tip=barrelPoint(b,.5f);
                assert(tip.y<sea.height(x,b.crest+tip.x*b.width));
                assert(Sea::ceiling(b,4.1f)>sea.height(x,b.crest+4.1f*b.width)+1.4f);
            }
        }
    }
    assert(tested>6000&&wet>2500);
    printf("Continuous joins and sheet thickness: %d sections, %d plunging tips.\n",tested,wet);
}
