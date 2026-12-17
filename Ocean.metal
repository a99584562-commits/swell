#include <metal_stdlib>
using namespace metal;
#include "Barrel.h"
struct Scene {
    float4 eye, right, up, forward, time, board, state, light, profile, past, ahead, offset;
};
struct Vertex {float4 p,n,col;};
struct Out {float4 position [[position]];float3 world;float3 n;float4 color;};
constexpr sampler sm(coord::normalized, address::repeat,filter::linear,mip_filter::linear);
typedef texture2d<float> Tex;
float noise(Tex tex,float2 p){
    float2 u=fract(p);u=u*u*(3.-2.*u);
    return tex.sample(sm,(floor(p)+u+.5)/256.,level(0)).r;
}
float fbm(Tex tex,float2 p){
    float s=.54*noise(tex,p);
    p=float2(.8*p.x-.6*p.y,.6*p.x+.8*p.y)*2.12;
    s+=.265*noise(tex,p);
    s+=.13*noise(tex,p*2.15+1.);
    return s+.065*noise(tex,p*4.4);
}
float4 project(float3 p,constant Scene &s){
    float3 d=p-s.eye.xyz;
    float z=dot(d,s.forward.xyz);
    return float4(dot(d,s.right.xyz)*s.right.w,dot(d,s.up.xyz)*s.up.w,z*1.00005-.045,z);
}
vertex Out skyVertex(uint id [[vertex_id]],constant Scene &s [[buffer(1)]]){
    float2 a=float2(id==1?3.:-1.,id==2?3.:-1.);
    return {float4(a,.999999,1),s.forward.xyz+s.right.xyz*a.x/s.right.w+s.up.xyz*a.y/s.up.w,0,0};
}
constexpr sampler pano(coord::normalized, address::clamp_to_edge,filter::linear,mip_filter::linear);
float3 horizon(float3 r,Tex photo,constant Scene &s,float lod){
    float angle=atan2(r.z,r.x);
    float h=asin(clamp(r.y,-1.,1.));
    float u=.2846+(angle-.126+.009*sin(.083*s.time.x))/4.04;
    float v=.814-.745*h;
    float3 c=photo.sample(pano,float2(u,v),level(lod)).rgb;
    float mask=smoothstep(.0,.11,u)*(1.-smoothstep(.88,1.,u));
    float3 open=mix(float3(.945,.669,.531),float3(.254,.38,.52),smoothstep(-.04,.74,h));
    return mix(open,c,mask);
}
float4 shadowPos(float3 p,constant Scene &s){
    float3 dir=normalize(float3(.83,.74,.34)),side=normalize(cross(dir,float3(0,1,0)));
    float3 q=p-s.board.xyz;
    return float4(dot(q,side)*.409,dot(q,cross(side,dir))*.409,.5-dot(q,dir)*.12,1);
}
vertex float4 shadowVertex(uint id [[vertex_id]],constant Vertex *v [[buffer(0)]],constant Scene &s [[buffer(1)]]){
    return shadowPos(v[id].p.xyz,s);
}
float shade(float3 p,constant Scene &s,depth2d<float> depth){
    float3 q=shadowPos(p,s).xyz;
    if(any(abs(q.xy)>.99)||abs(q.z-.5)>.49)return 1.;
    constexpr sampler cmp(coord::normalized,filter::linear,compare_func::less_equal);
    float v=0;
    for(int j=-1;j<2;j++)for(int k=-1;k<2;k++)
        v+=depth.sample_compare(cmp,.5+q.xy*float2(.5,-.5)+float2(j,k)*.0016,q.z-.00165);
    return v/9.;
}
fragment float4 skyFrag(Out in [[stage_in]],constant Scene &s [[buffer(1)]],Tex tex [[texture(0)]],Tex photo [[texture(1)]]){
    return float4(mix(horizon(normalize(in.world),photo,s,0),float3(1.,.876,.722),s.state.w*.87),1);
}
float ridge(float x,float t){return .62*sin(.125*x-.88*t)+.43*sin(.233*x-.42*t);}
float sea(float x,float z,constant Scene &s){
    float t=s.time.x;
    float delta=z-ridge(x,t);
    float band=clamp(floor((delta+24.)/48.),-1.,1.);
    float d=delta-48.*band;
    float4 profile=band<0?s.ahead:(band>0?s.past:s.profile);
    float base=band<0?s.time.y:(band>0?s.offset.y:s.offset.x);
    float seg=fract((x-base)/(220.*profile.w))*220.;
    float rise=smoothstep(34.,78.,seg)*(1.-smoothstep(133.,173.,seg));
    float h=(profile.x+profile.z*rise)*(4.25+.53*sin(.115*x-.57*t)+.24*sin(.34*x-.71*t));
    float w=d<0.?8.7+(profile.y-1.)*3.:profile.y*(3.26+.27*sin(x*.25-.46*t));
    float b=d/w,q=z+s.time.w;
    float wake=1.-smoothstep(15.,22.,abs(d));
    wake*=1.-smoothstep(27.,48.,abs(z-s.board.z));
    float y=(h*exp(-.5*b*b)-.39*exp(-.034*(d-8.*profile.y)*(d-8.*profile.y)))*wake
        +.078*sin(.88*x-.55*q+1.65*t)+.054*sin(1.47*q+.49*x-2.32*t)+.026*sin(2.4*x+1.6*q-2.82*t);
    return y+smoothstep(52.,82.,abs(delta))*(.47*sin(.39*q+.12*x+.7*t)+.24*sin(.56*q-.21*x-.6*t));
}
float2 wakeUV(float2 p,constant Scene &s){
    return p/13.75+float2(s.eye.w,s.forward.w);
}
float pressure(float2 p,constant Scene &s,Tex ripple){
    float response=ripple.sample(pano,wakeUV(p,s),level(0)).r;
    float2 rel=p-s.board.xz;
    float2 dir=float2(cos(s.board.w),sin(s.board.w));
    float l=.84-dot(rel,dir), w=dot(rel,float2(-dir.y,dir.x));
    float stem=abs(w)-.17-l*.265;
    float envelope=smoothstep(-.14,.47,l)*(1.-smoothstep(1.05,5.5,l));
    float a=stem/(.135+.076*abs(l));
    float crest=exp(-a*a)-.39*exp(-.51*(a+1.68)*(a+1.68));
    float wavelet=.23*sin(21.*stem)*exp(-abs(stem)*2.);
    return response*.71+s.state.y*.79*envelope*(crest+wavelet)*(.036+.098*s.state.x)*(1.-.52*s.state.z*sign(w));
}
float3 sheet(float x,float q,Barrel b,constant Scene &s){
    float z=b.crest+(2.25-4.5*q)*b.width;
    float3 simple=float3(x,sea(x+s.time.y,z,s),z);
    if(b.fold<=0.)return simple;
    SectionPoint yz=barrelPoint(b,q);
    float v=1.-abs(2.*q-1.);
    float a=x+s.time.y,t=s.time.x;
    float rib=sin(3.2*a-2.8*t+3.*v)+.42*sin(8.7*a+4.4*v-5.3*t);
    float flutter=v*v*(.023+.085*v)*rib;
    flutter+=v*v*v*(.048*sin(13.13*a-6.1*t+15.*v)+.034*sin(19.*a-9.*t+3.*v));
    float3 rolled=float3(x,yz.y+flutter,b.crest+yz.x*b.width+.8*flutter);
    return mix(simple,rolled,b.fold);
}
vertex Out waterVertex(uint id [[vertex_id]],constant Vertex *v [[buffer(0)]],constant Scene &s [[buffer(1)]],Tex ripple [[texture(0)]],constant Barrel *slices [[buffer(2)]]){
    float3 params=v[id].p.xyz;
    int i=int(v[id].n.x);
    Barrel b=slices[i];
    float q=params.y;
    float x=params.x+s.time.y,z=b.crest+(2.25-4.5*q)*b.width+params.z;
    float3 p=float3(params.x,0,z), n;
    float e=.055,wake=0.;
    float d=(z-b.crest)/b.width;
    float rolled=0.;
    if(params.z==0.&&b.fold>0.){
        p=sheet(params.x,q,b,s);
        float3 across=sheet(params.x+.069,q,slices[i+1],s)-sheet(params.x-.069,q,slices[i-1],s);
        float3 around=sheet(params.x,q+.001,b,s)-sheet(params.x,q-.001,b,s);
        n=normalize(cross(across,around));
        rolled=b.fold;
    }else{
        p.y=sea(x,z,s);
        n=normalize(float3(sea(x-e,z,s)-sea(x+e,z,s),2.*e,sea(x,z-e,s)-sea(x,z+e,s)));
    }
    if(q==0.&&b.fold>.96&&b.travel>.77&&d>4.5&&d<12.5){
        float gap=d-b.reach;
        float backwash=exp(-gap*gap*.86)*smoothstep(.77,1.02,b.travel);
        float surf=s.time.x*-5.+x*3.1+gap*4.5;
        p.y+=backwash*b.width*(.5+.13*sin(surf)+.12*sin(2.72*surf+x));
        n=normalize(n+backwash*float3(.44*cos(surf),0.,gap*.72+.42*sin(surf*1.16)));
    }
    if(length(p.xz-s.board.xz)<7.&&q<.02){
        wake=pressure(p.xz,s,ripple);
        p.y+=wake;
        n=normalize(n+float3(wake-pressure(p.xz+float2(.04,0),s,ripple),0,wake-pressure(p.xz+float2(0,.04),s,ripple))*20.);
    }
    return {project(p,s),p,n,float4(d,wake,rolled,q)};
}
fragment float4 waterFrag(Out in [[stage_in]],constant Scene &s [[buffer(1)]],Tex tex [[texture(0)]],Tex photo [[texture(1)]],depth2d<float> shadowmap [[texture(2)]],Tex foamTex [[texture(3)]],Tex field [[texture(4)]]){
    float3 p=in.world;
    float3 r=normalize(p-s.eye.xyz),sun=s.light.xyz;
    float dist=length(p-s.eye.xyz);
    float d=in.color.r,t=s.time.x;
    float2 a=float2(p.x+s.time.y,p.z+s.time.w);
    float wrap=in.color.a;
    float rolled=in.color.b;
    float material=rolled*smoothstep(.0,.084,wrap)*(1.-smoothstep(.68,1.,wrap));
    bool lip=material>.0001;
    float arc=1.-abs(2.*wrap-1.);
    if(!lip&&abs(p.z)>24.&&abs(p.z)<72.){
        float neighbour=p.z<0?s.ahead.y:s.past.y;
        d=(d*s.profile.y-sign(p.z)*48.)/neighbour;
    }
    float2 flowUV=float2(a.x,arc*12.*s.profile.y-t*(4.4+1.6*s.offset.w));
    if(lip)d=mix(d,3.*(1.-arc),material);
    float face=smoothstep(8.,1.,abs(d));
    float2 q=a*float2(1.,.76)+float2(.38*t,-.9*t)+.19*sin(a.yx*1.23+t);
    float2 chop=tex.sample(sm,q*.027).gb-.5;
    chop+=.52*(tex.sample(sm,q.yx*.073-t*.012).gb-.5);
    chop+=.24*(tex.sample(sm,a*.19+t*.047).gb-.5);
    float2 capillary=q*float2(.241,.15)+.018*chop+.007*sin(4.*q.yx+t);
    chop+=.21*(tex.sample(sm,capillary-.042*t).gb-.5);
    chop+=.084*(tex.sample(sm,capillary.yx*2.7+.083*t).gb-.5);
    float3 n=normalize(in.n+float3(chop.x,.0,chop.y)*(.117+.045*(1.-face))*(1.-.7*smoothstep(18.,100.,dist)));
    float3 refl=reflect(r,n);
    float f=.105+.78*pow(1.-saturate(dot(n,-r)),3.1);
    float3 env=mix(float3(.91,.886,.79),float3(.156,.55,.75),smoothstep(.0,.52,refl.y));
    env=horizon(normalize(float3(refl.x,max(.009,abs(refl.y)),refl.z)),photo,s,2.1);
    env+=.12*float3(1,.6,.35)*pow(saturate(dot(refl,sun)),8.);
    float caustic=fbm(tex,q*.77);
    float3 water=mix(float3(.001,.069,.112),float3(.0,.35,.404),.64*caustic+.28*smoothstep(-1.,1.,p.y));
    float translucency=smoothstep(.16,1.,in.n.z)*smoothstep(.4,3.8,p.y);
    water+=float3(.013,.223,.194)*translucency*(.65+caustic);
    water+=float3(.001,.043,.039)*smoothstep(7.,23.,d);
    float depthShadow=distance(p,s.board.xyz)<3.2?shade(p,s,shadowmap):1.;
    float3 color=mix(water,env,f);
    color+=float3(.18,.16,.12)*translucency*smoothstep(.27,.79,caustic);
    color+=float3(.095,.064,.047)*pow(saturate(dot(normalize(r.xz),normalize(sun.xz))),18.)*smoothstep(.12,.87,in.n.z);

    float2 u=float2(a.x-.44*t,p.z+.92*t+.22*sin(a.x+t));
    float billows=fbm(tex,u*float2(.95,1.8));
    float bubbles=fbm(tex,u*5.2+billows*1.4);
    float breakage=.5+.5*sin(a.x*.32-.43*t+sin(a.x*.15));
    float mask=1.-smoothstep(.18,1.37+breakage*1.68,abs(d-.18));
    float2 wind=float2(a.x-.74*t,p.z+.59*t)+.18*float2(billows,caustic);
    float lace=fbm(tex,wind*float2(12.,17.)+billows*2.);
    float micro=tex.sample(sm,wind*.392+chop*.024).r;
    float cells=abs(lace-.51)*2.;
    float foam=smoothstep(.51,.91,mask-.78+billows*1.14+bubbles*.55+lace*.25);
    foam+=smoothstep(.62,.85,billows+.24*(1.-cells))*smoothstep(3.,.35,abs(d))*.42;
    foam+=smoothstep(.013,.121,in.color.g)*(.34+bubbles);
    foam+=.62*smoothstep(.64,.76,billows*.53+bubbles*.47)*smoothstep(3.,.6,abs(d));
    float2 silk=float2(a.x*4.,a.y*1.3-.45*t);
    float line=fbm(tex,silk+float2(.7*billows,.38*caustic));
    color+=float3(.087,.115,.118)*(line-.43)*face;
    foam+=.39*smoothstep(.55,.78,line+.16*billows)*face*smoothstep(3.,.0,abs(d));
    float streak=fbm(tex,float2(a.x*3.,a.y*.8-t*.42)+chop*.24+sin(q.yx)*.37);
    foam+=.28*smoothstep(.68,.788,streak)*(.23+.77*face);
    foam+=smoothstep(.7,.82,billows)*smoothstep(12.,24.,abs(d));
    float2 rel=p.xz-s.board.xz;
    float2 along=float2(cos(s.board.w),sin(s.board.w));
    float2 sh=float2(dot(rel,along),dot(rel,float2(-along.y,along.x)));
    float shadow=exp(-dot(sh*float2(1.4,3.8),sh*float2(1.4,3.8)));
    color*=1.-.46*shadow*s.state.y;
    float2 drift=float2(a.x-.45*t,p.z-.81*t+.36*sin(a.x*.6-t)+.3*billows);
    float web=foamTex.sample(sm,drift*float2(.165,.23)+.032*chop).r;
    float web2=foamTex.sample(sm,drift.yx*float2(.071,.113)+.041*caustic+t*.043).r;
    float patch=smoothstep(.35,.68,billows*.77+caustic*.23);
    foam=foam*(.46+.76*web)+(.56*web+.32*web2)*(mask+patch*.47)*face;
    foam+=smoothstep(.22,.91,web2)*smoothstep(.68,.76,billows)*.38;
    float aeration=field.sample(pano,wakeUV(p.xz,s)).r;
    foam+=aeration*(.26+1.23*web+.62*web2);
    foam*=.48+.38*micro+.21*smoothstep(.2,.8,cells)+.22*lace;
    color+=float3(.072,.083,.086)*smoothstep(.71,.95,micro)*smoothstep(.23,.76,lace);
    float spec=saturate(dot(refl,sun));
    color+=float3(1,.63,.36)*(.103*pow(spec,48.)+.61*pow(spec,560.)+2.6*pow(spec,3400.))*depthShadow;
    color+=float3(.5,.8,.85)*pow(saturate(dot(refl,normalize(float3(-.2,.72,-.66)))),48.)*.24;
    float3 white=mix(float3(.59,.733,.79),float3(1.09,.953,.82),.45+.4*in.n.y)*(.74+.44*bubbles);
    color=mix(color,white,saturate(foam))*(.79+.21*depthShadow);
    color=mix(color,float3(.12,.215,.258),smoothstep(55.,228.,dist)*.77);
    float seg=fract((p.x+s.time.y-s.offset.x)/(220.*s.profile.w))*220.;
    float curl=s.offset.z*smoothstep(51.,85.,seg)*(1.-smoothstep(126.,161.,seg));
    float shadowRange=(1.-smoothstep(6.7,9.,(p.z-ridge(p.x+s.time.y,t))/s.profile.y))*(1.-smoothstep(18.,23.,abs(p.z)));
    float shelter=max(s.state.w,smoothstep(.15,.83,curl)*smoothstep(.0,1.9,d)*.54*shadowRange);
    float openSky=1.-shelter;
    float3 haze=float3(.94,.861,.762);
    float shaft=pow(saturate(dot(r,normalize(float3(1.,-.08,.093)))),13.);
    float jetDepth=smoothstep(.35,.91,curl);
    float crash=smoothstep(5.5,7.88,d)*smoothstep(.52,.96,curl)*(1.-smoothstep(8.,13.,d));
    color=mix(color,color*float3(.32,.68,.77)+float3(.014,.089,.111)*caustic,shelter*.81);
    color=mix(color,white,saturate(crash*(.08+web+.45*web2+.44*billows)));
    if(lip){
        float2 flow=float2(flowUV.x+.17*sin(.75*flowUV.y+t)+.28*billows,flowUV.y+.74*caustic+.46*chop.x+1.24*sin(.72*a.x+.65*t+arc*4.32));
        flow+=float2(.35*sin(2.4*arc-1.2*t+a.x*.71),.58*sin(a.x*1.6+t));
        float strands=fbm(tex,flow*float2(3.7,.74));
        float vein=foamTex.sample(sm,flow*float2(.148,.059)+.019*chop).r;
        float fine=foamTex.sample(sm,flow*float2(.532,.16)-.09*t+.026*strands).r;
        float light=smoothstep(.05,.81,arc+.19*strands)*(.47+.57*billows);
        float path=(1.16-.62*arc)/(.37+.63*abs(dot(n,-r)));
        float3 scatter=exp(-path*float3(2.84,.93,.87));
        float3 under=mix(float3(.003,.084,.114),float3(.081,.48,.54),saturate(.31*strands+.64*light-.17*caustic));
        under+=scatter*(.25+.32*shaft+.16*light)*float3(.68,.84,.72);
        under+=float3(.043,.21,.172)*vein+float3(.11,.136,.14)*fine;
        under+=float3(1.,.62,.31)*shaft*(.15+.19*strands);
        under+=.17*env*(.2+.63*strands);
        float suds=smoothstep(.74,1.19,arc+.37*(billows-.36)+.24*(micro-.41)+.31*vein+.22*fine);
        float ribbon=foamTex.sample(sm,float2(flow.x*.076+.07*t,flow.y*.182)+.022*chop).r;
        under+=float3(.024,.13,.142)*ribbon;
        float3 breaker=mix(float3(.29,.544,.565),float3(1.04,.982,.87),saturate(.05+.56*vein+.42*fine+.42*strands));
        float3 rim=mix(under,breaker,suds);
        rim=mix(rim,white,.64*smoothstep(.82,1.,arc+.18*(ribbon-.33)));
        float3 reflected=mix(env,white,saturate(.22+.55*vein+.42*fine));
        reflected+=float3(1.,.72,.45)*pow(spec,94.)*.56;
        rim=mix(rim,reflected,smoothstep(.46,.69,wrap)*.88);
        rim=mix(rim,color,.32*(1.-jetDepth));
        rim*=.87+.13*jetDepth;
        float races=foamTex.sample(sm,flow*float2(.26,.108)+.021*chop).r;
        float breakup=smoothstep(.32,.68,arc+.19*strands-.11*billows)*(1.-smoothstep(.59,.87,wrap));
        rim=mix(rim,white,saturate(breakup*(.44*web+.38*races+.4*vein)));
        rim+=float3(.31,.21,.122)*pow(saturate(dot(reflect(r,n),sun)),24.)*strands;
        rim+=float3(.23,.36,.37)*smoothstep(.53,.87,vein)*smoothstep(.04,.44,wrap);
        rim=mix(rim,white,.41*smoothstep(.4,.8,arc)*smoothstep(.4,.9,web2));
        color=mix(color,rim,material);
    }
    float veil=shelter*(1.-exp(-.044*max(0.,dist-3.)));
    veil+=.19*openSky*smoothstep(18.,65.,dist);
    color=mix(color,mix(float3(.284,.518,.56),haze,shaft),veil);
    color+=float3(1.,.797,.54)*shaft*(.105+.12*veil)*shelter;
    color=mix(color,mix(float3(.36,.427,.439),haze,shelter),smoothstep(61.,158.,dist)*.82);
    color=mix(color,1.-exp(-color*1.38),shelter*.53);
    color=mix(color,haze,s.state.w*smoothstep(24.,69.,dist));
    if(dist>82.)color=mix(color,horizon(r,photo,s,1.),smoothstep(82.,211.,dist)*(1.-s.state.w));
    return float4(color,1);
}
vertex Out solidVertex(uint id [[vertex_id]],constant Vertex *v [[buffer(0)]],constant Scene &s [[buffer(1)]]){
    Vertex a=v[id];return {project(a.p.xyz,s),a.p.xyz,a.n.xyz,a.col};
}
fragment float4 solidFrag(Out in [[stage_in]],constant Scene &s [[buffer(1)]],Tex tex [[texture(0)]],Tex photo [[texture(1)]],depth2d<float> shadowmap [[texture(2)]],Tex foamTex [[texture(3)]]){
    float3 p=in.world,r=normalize(p-s.eye.xyz), n=normalize(in.n);
    float3 l=normalize(float3(.83,.74,.34));
    float occ=shade(p,s,shadowmap);
    float diff=saturate(dot(n,l)*.86+.14)*occ;
    float rim=pow(1.-saturate(dot(n,-r)),3.7);
    float3 albedo=in.color.rgb;
    float2 uv=float2(p.x+p.z*.77,p.y-p.z*.44);
    float wet=tex.sample(sm,uv*.59).r;
    float grain=tex.sample(sm,uv*1.33).g;
    if(distance(p,s.board.xyz)>16.)return float4(.234,.185,.21,1);
    float3 c=albedo*(float3(.49,.54,.67)+n.y*.137+float3(.76,.54,.31)*diff);
    c*=.81+.12*grain+.21*wet;
    float3 env=horizon(reflect(r,n),photo,s,4.);
    c+=env*.116*(.45+.55*n.y)*(.36+.77*wet);
    c+=float3(1.,.622,.328)*rim*(.12+.55*diff)+.42*pow(saturate(dot(reflect(r,n),l)),28.)*occ;
    c+=float3(.02,.064,.068)*saturate(-n.y)*occ;
    c*=.78+.22*occ;
    return float4(c,in.color.a);
}
fragment float4 sprayFrag(Out in [[stage_in]],constant Scene &s [[buffer(1)]],Tex tex [[texture(0)]],Tex froth [[texture(3)]]){
    float a=in.color.a;
    if(in.n.z>0.){
        float rad=length(in.n.xy);
        float coverage=1.-smoothstep(.12,1.,rad);
        a*=coverage*(.29+1.14*froth.sample(sm,in.n.xy*.22+in.world.xz*.19).r);
    }
    float salt=noise(tex,in.world.xy*5.+s.time.x);
    return float4(in.color.rgb*float3(.98,.921,.88)*(.8+.28*salt),a);
}
struct Quad {float4 pos [[position]];float2 uv;};
vertex Quad quadVertex(uint id [[vertex_id]]){
    float2 a=float2(id==1?3.:-1.,id==2?3.:-1.);
    return {float4(a,0,1),a*float2(.5,-.5)+.5};
}
fragment half4 extract(Quad in [[stage_in]],texture2d<half> hdr [[texture(0)]]){
    float2 pixel=1./float2(hdr.get_width(),hdr.get_height());
    half3 sum=0;
    for(int y=-1;y<2;y+=2)for(int x=-1;x<2;x+=2){
        half3 v=hdr.sample(pano,in.uv+pixel*float2(x,y)).rgb;
        sum+=v*smoothstep(.68h,1.27h,max(v.r,max(v.g,v.b)));
    }
    return half4(sum*.25h,1);
}
fragment half4 resolve(Quad in [[stage_in]],texture2d<half> hdr [[texture(0)]],texture2d<half> bloom [[texture(1)]],constant Scene &s [[buffer(1)]]){
    float2 px=1./float2(hdr.get_width(),hdr.get_height());
    float2 uv=in.uv;
    float2 centre=uv-.5;
    float t=s.time.x;
    float deep=s.light.w;
    uv+=deep*.012*sin(uv.yx*24.+3.*t);
    half3 c=hdr.sample(pano,uv).rgb;
    half3 top=hdr.sample(pano,uv+float2(0,px.y)).rgb;
    half3 bottom=hdr.sample(pano,uv-float2(0,px.y)).rgb;
    half3 left=hdr.sample(pano,uv-float2(px.x,0)).rgb;
    half3 right=hdr.sample(pano,uv+float2(px.x,0)).rgb;
    half3 lum=half3(.25,.62,.13);
    half x=abs(dot(left-right,lum)),y=abs(dot(top-bottom,lum));
    half3 avg=(top+bottom+left+right)*.25h;
    c=mix(c,avg,.41h*smoothstep(.08h,.45h,x+y));
    half3 glow=bloom.sample(pano,uv).rgb*.18h;
    for(int j=0;j<10;j++){
        float theta=j*2.4;
        float2 offset=float2(cos(theta),sin(theta));
        glow+=bloom.sample(pano,uv+offset*px*(5.+2.61*j)).rgb*.082h;
    }
    c+=glow*.164h;
    c*=1.02h;
    half3 br=max(half3(0),c-.74h);
    c=min(c,.74h)+.30h*(1.-exp(-br*3.5h));
    c=(c-.43h)*1.065h+.43h;
    c+=half3(.01,.026,.043)*(1.-saturate(c*1.84h));
    c*=half(1.-.44*dot(centre,centre));
    c=mix(c,c*half3(.12,.48,.56)+half3(.007,.178,.208),half(deep));
    if(deep>.01){
        float2 flow=uv*float2(35.,21.)+float2(1.7*sin(t*4.+uv.y*4.),8.*t);
        float2 cell=floor(flow);
        float seed=fract(sin(dot(cell,float2(29.27,84.19)))*1272.413);
        float edge=length(fract(flow)-.5);
        float ring=1.-smoothstep(.0,.072,abs(edge-seed*.21));
        c+=half3(.24,.38,.43)*half(deep*ring*step(.73,seed));
    }
    return half4(c,1);
}
