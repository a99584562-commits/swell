#pragma once
#include "Physics.hpp"
struct Vertex {C4 p,n,col;};
struct Scene {C4 eye,right,up,forward,time,board,state,light,profile,past,ahead,offset;};
inline C4 v4(V p,float w=1){return {p.x,p.y,p.z,w};}
inline V rgb(unsigned hex){return V{float(hex>>16),float((hex>>8)&255),float(hex&255)}/255.f;}
inline V blend(V a,V b,float u){return a+(b-a)*u;}
const V up={0,1,0},X={1,0,0},Z={0,0,1};
struct Batch{
    std::vector<Vertex> verts;
    std::vector<unsigned> idx;
    unsigned count()const{return unsigned(verts.size());}
    void clear(){verts.clear();idx.clear();}
    void pt(V pos,V n,V c,float a=1){verts.push_back({v4(pos),v4(n),v4(c,a)});}
    void tri(unsigned a,unsigned b,unsigned c){idx.insert(idx.end(),{a,b,c});}
    void quad(unsigned a,unsigned b,unsigned c,unsigned d){tri(a,b,c);tri(a,c,d);}
    void flat(V a,V b,V c,V color){
        auto i=count();V n=unit(cross3(b-a,c-a));if(n.y<0)n=-n;
        pt(a,n,color);pt(b,n,color);pt(c,n,color);tri(i,i+1,i+2);
    }
    void strip(unsigned j,int k,int N){
        if(!k)return;
        quad(j+k-1,j+k,j+k+N,j+k-1+N);
    }
    // Cross sections along a bone allow unequal radii, elbow and knee taper.
    void tube(V a,V b,float r,float R,V c,int N=9,V guide=Z,float depth=1){
        if(simd_length_squared(b-a)<1.e-8f)return;
        V t=unit(b-a);if(abs(dot3(t,guide))>.97f)guide=abs(t.x)>.7f?up:X;
        V u=unit(cross3(t,guide)),v=cross3(t,u);
        unsigned j=count();
        for(int i=0;i<N;i++){
            float th=2*PI_F*i/N;
            V d=u*cos(th)+v*(depth*sin(th)),n=unit(u*cos(th)+v*(sin(th)/depth)+t*((r-R)/simd_length(b-a)));
            pt(a+d*r,n,c);pt(b+d*R,n,c);
            int k=(i+1)%N;quad(j+2*i,j+2*k,j+2*k+1,j+2*i+1);
        }
    }
    void egg(V p,V a,V b,V c,V col,int N=10){
        V ax=a/simd_length_squared(a),by=b/simd_length_squared(b),cz=c/simd_length_squared(c);
        for(int j=0;j<=N/2;j++){
            float lat=PI_F*(float(j)/(N/2)-.5f);
            unsigned k=count();
            for(int i=0;i<=N;i++){
                float lon=2*PI_F*i/N,xx=cos(lon)*cos(lat),yy=sin(lat),zz=sin(lon)*cos(lat);
                pt(p+a*xx+b*yy+c*zz,unit(ax*xx+by*yy+cz*zz),col);
                if(j)strip(k-N-1,i,N+1);
            }
        }
    }
    void ball(V p,float r,V c,int N=8){egg(p,X*r,up*r,Z*r,c,N);}
    void limb(V a,V b,float r,float mid,float R,V c){
        V m=blend(a,b,.36f);
        tube(a,m,r,mid,c,12);tube(m,b,mid,R,c,12);ball(a,r,c,10);ball(b,R,c,10);
    }
    void patch(V a,V b,V c,V d,V n,V color){
        auto j=count();pt(a,n,color);pt(b,n,color);pt(c,n,color);pt(d,n,color);quad(j,j+1,j+2,j+3);
    }
};
