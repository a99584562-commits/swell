#pragma once
#include "Physics.hpp"
#include <array>
// Fixed world lattice recentered by integral cells. Damped wave equation, foam advection.
// Solver at 60 Hz. Courant number 0.53, below the 2D stability limit.
struct Ripple{
    static constexpr int N=176;
    static constexpr float dx=.078125f;
    using Grid=std::array<float,N*N>;
    Grid h{},old{},foam{},scratch{},out{};
    int ox=0,oz=0,tick=0;
    void recenter(Grid& field,int x,int z){
        scratch.fill(0);
        if(abs(x)<N&&abs(z)<N){
            for(int j=std::max(0,-z);j<std::min(N,N-z);j++){
                std::copy_n(field.data()+(j+z)*N+std::max(x,0),N-abs(x),scratch.data()+j*N+std::max(-x,0));
            }
        }
        field.swap(scratch);
    }
    void advance(const Ride& a){
        if(tick++%2)return;
        float x=a.x/dx,z=(a.z+a.sea.travel)/dx;
        int tx=int(roundf(x))-N/2,tz=int(roundf(z))-N/2;
        if(tx!=ox||tz!=oz){
            recenter(h,tx-ox,tz-oz);recenter(old,tx-ox,tz-oz);recenter(foam,tx-ox,tz-oz);ox=tx;oz=tz;
        }
        for(int j=1;j<N-1;j++){
            for(int i=1;i<N-1;i++){
                int k=j*N+i;
                float curvature=h[k-1]+h[k+1]+h[k-N]+h[k+N]-4*h[k];
                float damp=.963f-.18f*float(i<7||j<7||i>N-8||j>N-8);
                out[k]=h[k]+(h[k]-old[k])*damp+.282f*curvature-.0016f*h[k];
                foam[k]=sat(foam[k]*.976f+std::max(0.f,abs(curvature)-.012f)*1.62f);
            }
        }
        if(!a.air){
            float co=cos(a.yaw),si=sin(a.yaw);
            float strength=sat(a.speed*.13f)*(.71f+.33f*a.load);
            for(int j=N/2-18;j<N/2+18;j++)for(int i=N/2-18;i<N/2+18;i++){
                float xx=(ox+i-x)*dx,zz=(oz+j-z)*dx;
                float f=co*xx+si*zz,side=-si*xx+co*zz;
                int k=j*N+i;
                float edge=abs(side)-(.24f-.16f*f*f);
                float support=smooth(.91f,.41f,abs(f));
                float outward=exp(-92.f*(edge-.057f)*(edge-.057f));
                float pressure=strength*support*(1.f-.61f*a.bank*(side>0?1:-1));
                float impulse=pressure*(.0078f*outward-.009f*smooth(.0f,-.21f,edge));
                if(a.phase<=Catch){
                    float arm=side>0?-1:1;
                    float dist=powf(f-.32f-.41f*cos(a.stroke)*arm,2)+powf(abs(side)-.48f,2);
                    impulse-=a.power*sat(arm*sin(a.stroke))*exp(-dist*36)*.012f;
                }
                if(a.impact>.02f)impulse+=.013f*a.impact*support*outward;
                out[k]+=impulse;
                foam[k]=sat(foam[k]+abs(impulse)*6.7f);
            }
        }
        old.swap(h);h.swap(out);
    }
};
