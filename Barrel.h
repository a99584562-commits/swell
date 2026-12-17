// One cross section in the moving frame. Compiled by clang and Metal.
// z is relative to the peak in units of profile width. y is measured in metres.
#ifdef __METAL_VERSION__
typedef float2 SectionPoint;
#else
typedef simd_float2 SectionPoint;
#endif
struct Barrel {
    float crest, width, height, fold;
    float front, back, frontSlope, backSlope;
    float travel, reach, crown, thickness;
};
inline SectionPoint bezier4(SectionPoint a,SectionPoint b,SectionPoint c,SectionPoint d,float k){
    float u=1.f-k;
    return a*(u*u*u)+b*(3.f*u*u*k)+c*(3.f*u*k*k)+d*(k*k*k);
}
// The rising face turns over at the crown. The jet accelerates downward
// and its tangent rolls from horizontal to almost vertical.
inline SectionPoint jet(Barrel b,float t){
    float u=1.f-t;
    float z=3.63f+(b.reach-3.63f)*(1.f-u*u)+.32f*t*u;
    float y=b.crown-b.height*(.043f*t+1.071f*t*t);
    return SectionPoint{z,y};
}
inline SectionPoint jetNormal(Barrel b,float t){
    float x=b.height*(.043f+2.142f*t);
    float y=b.width*(2.f*(b.reach-3.63f)*(1.f-t)+.32f*(1.f-2.f*t));
    float inv=1.f/sqrt(x*x+y*y);
    return SectionPoint{x*inv/b.width,y*inv};
}
inline float jetRadius(Barrel b,float t){
    return b.thickness*(.57f+.43f*(1.f-t)*(1.f-t));
}
// A continuous path around the sheet, from the face to the back of the swell.
inline SectionPoint barrelPoint(Barrel b,float q){
    bool outside=q>.5f;
    float a=outside?1.f-q:q;
    float sign=outside?1.f:-1.f;
    float l=b.travel;
    SectionPoint folded;
    if(a<.235f){
        float k=a/.235f;
        SectionPoint start=SectionPoint{outside?-2.25f:2.25f,outside?b.back:b.front};
        float dz=outside?2.36f:-1.64f;
        SectionPoint lead=start+SectionPoint{dz,dz*(outside?b.backSlope:b.frontSlope)};
        SectionPoint end=jet(b,0.f)+jetNormal(b,0.f)*(sign*b.thickness);
        SectionPoint handle=end+SectionPoint{outside?-1.98f:-1.49f,.011f*b.height};
        folded=bezier4(start,lead,handle,end,k);
    }else if(a<.464f){
        float k=(a-.235f)/.229f;
        float t=l*k;
        folded=jet(b,t)+jetNormal(b,t)*(sign*jetRadius(b,t));
    }else{
        float phi=3.14159265f*(q-.464f)/.072f;
        SectionPoint n=jetNormal(b,l);
        SectionPoint tangent=SectionPoint{n.y/b.width,-n.x*b.width};
        folded=jet(b,l)+(tangent*sin(phi)-n*cos(phi))*jetRadius(b,l);
    }
    return folded;
}
