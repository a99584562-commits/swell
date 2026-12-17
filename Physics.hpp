#pragma once
#ifdef __wasm__
#include "web/vector.hpp"
#else
#include <simd/simd.h>
#endif
#include <cmath>
#include <algorithm>
#include <vector>
#include <random>
using V=simd_float3;
using V2=simd_float2;
using C4=simd_float4;
using std::sin; using std::cos; using std::abs; using std::exp;
constexpr float PI_F=3.14159265f, step=1.f/120;
inline float sat(float a){return std::clamp(a,0.f,1.f);}
inline float smooth(float a,float b,float v){v=sat((v-a)/(b-a));return v*v*(3-2*v);}
inline float mixf(float a,float b,float w){return a+(b-a)*w;}
inline float follow(float a,float b,float k,float dt){return mixf(a,b,1-exp(-k*dt));}
inline V unit(V a){return simd_normalize(a);}
inline V cross3(V a,V b){return simd_cross(a,b);}
inline float dot3(V a,V b){return simd_dot(a,b);}
#include "Barrel.h"
struct Sea {
    static constexpr float spacing=48;
    struct Profile{
        float amplitude,width,boost,pace,period,curlFactor;
        const char* name;
    };
    static Profile shape(int k){
        switch((k%5+5)%5){
            case 1:return {1.56f,1.29f,.92f,5.47f,1.12f,1.f,"Риф"};
            case 2:return {2.68f,1.86f,1.09f,6.85f,1.32f,1.f,"Гигант"};
            case 3:return {.72f,.91f,.42f,3.98f,.79f,.26f,"Раскат"};
            case 4:return {1.91f,1.39f,1.34f,5.96f,.94f,1.f,"Шторм"};
            default:return {1,1,.79f,4.65f,1,1,"Поинт"};
        }
    }
    int index=0;
    float t=0,travel=0,origin=0,prevOrigin=0;
    Profile wave=shape(0);
    float c()const{return wave.pace;}
    float segment(float x)const{
        float v=(x-origin)/wave.period;
        return v-220*floorf(v/220);
    }
    void advance(float dt){t+=dt;travel+=c()*dt;}
    void next(float x){
        prevOrigin=origin;origin=x;
        wave=shape(++index);
        travel-=spacing;
    }
    float runningHeight(float x)const{
        return (wave.amplitude+wave.boost*section(x))*(4.25f+.53f*sin(.115f*x-.57f*t)+.24f*sin(.34f*x-.71f*t));
    }
    float crest(float x)const{return 0.62f*sin(.125f*x-.88f*t)+.43f*sin(.233f*x-.42f*t);}
    // z is measured in the frame translating with the swell. Keep in sync with Ocean.metal.
    float section(float x)const{
        float d=segment(x);
        return smooth(34,78,d)*(1-smooth(133,173,d));
    }
    float curl(float x)const{
        float d=segment(x);
        return wave.curlFactor*smooth(51,85,d)*(1-smooth(126,161,d));
    }
    float height(float x,float z)const{
        float d=z-crest(x);
        float h=runningHeight(x);
        float w=d<0?8.7f+(wave.width-1)*3:wave.width*(3.26f+.27f*sin(x*.25f-.46f*t));
        float b=d/w;
        float q=z+travel;
        return (1-smooth(15,22,abs(d)))*(h*exp(-.5f*b*b)-.39f*exp(-.034f*(d-8*wave.width)*(d-8*wave.width)))
          +.078f*sin(.88f*x-.55f*q+1.65f*t)+.054f*sin(1.47f*q+.49f*x-2.32f*t)+.026f*sin(2.4f*x+1.6f*q-2.82f*t);
    }
    Barrel barrel(float x)const{
        Barrel b{};
        b.crest=crest(x);b.width=wave.width;
        float sectionX=x+.88f*sin(x*.195f-.82f*t)+.47f*sin(.46f*x-1.6f*t);
        float peel=curl(sectionX);
        b.fold=smooth(.025f,.52f,peel);
        if(b.fold==0)return b;
        float f=b.crest+2.25f*b.width,r=b.crest-2.25f*b.width;
        b.front=height(x,f);b.back=height(x,r);
        b.frontSlope=(height(x,f+.045f)-height(x,f-.045f))*b.width/.09f;
        b.backSlope=(height(x,r+.045f)-height(x,r-.045f))*b.width/.09f;
        b.height=height(x,b.crest);
        float pulse=sin(.32f*x-1.43f*t+.36f*sin(.47f*x));
        b.thickness=b.height*(.064f+.008f*pulse+.004f*sin(x*1.6f-2.f*t));
        b.crown=b.height*(1.093f+.013f*pulse);
        b.travel=.048f+.978f*smooth(.16f,.98f,peel)+.015f*sin(1.7f*x-3.7f*t)+.009f*sin(4.12f*x-4.9f*t);
        b.reach=7.68f+.34f*pulse+.17f*sin(x*.77f-t*.82f)+.09f*sin(2.94f*x-4.7f*t);
        return b;
    }
    // Locate the underside directly above the board in the closed section.
    static float ceiling(Barrel b,float d){
        if(b.fold<.999f || d<2.f)return 1e4f;
        float lo=.086f,hi=.464f;
        if(d>barrelPoint(b,hi).x)return 1e4f;
        for(int i=0;i<11;i++){
            float mid=(lo+hi)*.5f;
            if(barrelPoint(b,mid).x<d)lo=mid;else hi=mid;
        }
        return barrelPoint(b,hi).y;
    }
    V normal(float x,float z)const{return unit(V{height(x-.06f,z)-height(x+.06f,z),.12f,height(x,z-.06f)-height(x,z+.06f)});}
};
struct BoardSpec{
    float length,beam,turn,rail,drag,lift,spin;
    const char* name;
};
inline BoardSpec boardSpec(int type){
    switch(type){
        case 1:return {1.78f,.576f,1.17f,.91f,.988f,1.045f,1.1f,"Фиш"};
        case 2:return {2.74f,.60f,.72f,1.31f,1.038f,1.09f,.69f,"Лонгборд"};
        case 3:return {2.42f,.476f,.86f,1.17f,.907f,.96f,.86f,"Ган"};
        default:return {2.f,.536f,1.f,1.f,1.f,1.f,1.f,"Шортборд"};
    }
}
struct Input {float turn=0,weight=0;bool crouch=false,grab=false,release=false,tailGrab=false,exitWave=false;};
enum Phase {Paddle, Catch, Rise, Surf};
enum Recovery {Riding, Tumbling, Submerged, Swimming, Climbing};
struct Ride{
    int suitID=0,deckID=0;
    Phase phase=Paddle;
    Recovery recovery=Riding;
    int passed=0,rides=0,falls=0;
    float submersion=0,climb=0,swim=0,boardGap=0,total=0;
    bool skip=false,skipHeld=false;
    float kick=0;int exits=0;
    float shoulderLead=0,shoulderRate=0,counter=0,knees=0,kneeRate=0,hipYaw=0;
    float skid=0,slideArc=0,settle=0,floater=0,rear=0,grabTime=0;
    bool tailCaught=false;
    float drive=0,lipTurn=0;
    int snaps=0,floaters=0;
    float depth()const{return smooth(.02f,.94f,submersion);}
    bool passing()const{return skip || (phase==Paddle&&line()<=0);}
    float normalized()const{return line()/sea.wave.width;}
    void waitForNext(){
        skip=true;phase=Paddle;ready=0;effort=0;power=0;
    }
    void kickOut(float dt){
        // Redirect the rail over the back before dropping from the stance to the deck.
        kick+=dt;sea.advance(dt);
        float d=normalized();
        lean=follow(lean,d>.74f?-.62f:0,6,dt);
        yaw=follow(yaw,d>.54f?-.32f:1.28f,2.1f,dt);
        course=follow(course,yaw,5,dt);spin=follow(spin,0,6,dt);
        bank=follow(bank,.51f*lean,6,dt);
        speed=follow(speed,.32f,d>.51f?.72f:2.55f,dt);
        float dx=speed*cos(course)*dt;
        x+=dx;z+=(speed*sin(course)-sea.c())*dt;
        y=sea.height(x,z);
        pop=smooth(-2.28f,.61f,normalized());
        squat=follow(squat,pop,7,dt);trim=follow(trim,0,5,dt);
        floatBoard(dt);
        if(!crash&&pop<=.01f){
            exits++;waitForNext();kick=0;award("Кик-аут",90);
            drive=lipTurn=skid=arc=stress=lost=floater=distance=peak=0;
        }
    }
    void advanceWave(){
        sea.next(x);z+=Sea::spacing;
        skip=false;effort=0;power=0;ready=0;passed++;
        if(!crash){yaw=course=1.28f;spin=0;speed=.24f;}
        y=sea.height(x,z);
    }
    float pop=0,stroke=0,power=0,ready=0,effort=0;
    bool held=false;
    Sea sea;
    float x=0,z=18.5f,y=0,vy=0,speed=.3f,yaw=1.28f,course=1.28f,bank=0,lean=0,squat=0,trim=0,spin=0,tilt=0;
    float massShift=0,sway=0,stress=0,compression=0,load=1,footPressure=.5f;
    float hull=0,heave=0,pitch=0,rock=0,pitchRate=0,rockRate=0,slap=0;
    float air=0,crash=0,lost=0,distance=0,peak=0,hang=0,impact=0,charge=0,carve=0,arc=0,lastTurn=0;
    int turns=0,points=0,barrels=0;
    float tube=0,inside=0,show=0,grab=0,spun=0,takeoff=0;
    bool grabbed=false;
    const char *move="";
    void award(const char *name,int score){move=name;show=2.f;points+=score;}
    V separation={},eject={},tumble={},rotation={};
    const char* reason="";
    bool assist=true;
    Ride(){y=sea.height(x,z);}
    float line()const{return z-sea.crest(x);}
    void reset(){bool a=assist;int outfit=suitID,board=deckID;*this=Ride();assist=a;suitID=outfit;deckID=board;}
    void wipe(const char* why){
        if(crash)return;
        crash=.001f;reason=why;impact=1;recovery=Tumbling;falls++;
        skip=true;kick=0;air=0;grab=rear=charge=inside=tube=0;skid=slideArc=settle=0;submersion=climb=0;
        separation=eject=tumble=rotation=V{};
        V right=cross3(Xaxis(),V{0,1,0});
        float edge=abs(lean)>.13f?lean:(bank>0?.59f:-.59f);
        eject=Xaxis()*(.39f*speed)+right*(edge*2.7f)+V{0,.74f+sat(vy)*1.58f,0};
        tumble=V{4.3f*edge,spin,2.1f+.35f*speed};
    }
    void fall(Input i,float dt){
        bool press=i.crouch&&!held;
        held=i.crouch;crash+=dt;sea.advance(dt);
        float oldHeight=y;
        x+=speed*cos(course)*dt;z+=(speed*sin(course)-sea.c()*.91f)*dt;
        speed*=exp(-2.7f*dt);y=sea.height(x,z);
        float hit=sea.height(x+separation.x,z+separation.z);
        float effort=sat(i.weight);
        swim+=dt*(2.2f+effort*4.1f);
        spin=follow(spin,0,5,dt);bank=follow(bank,0,6,dt);
        lean=follow(lean,0,7,dt);trim=follow(trim,0,5,dt);
        squat=follow(squat,0,6,dt);
        massShift=follow(massShift,0,6,dt);compression=follow(compression,0,5,dt);
        V side=cross3(Xaxis(),V{0,1,0});
        if(recovery==Tumbling){
            separation.y+=oldHeight-y;
            float immersion=sat((hit-y-separation.y+.16f)*1.25f);
            eject.y+=(-9.81f+10.3f*immersion)*dt;
            eject*=exp(-dt*(.52f+immersion*2.46f));
            separation+=eject*dt;
            rotation+=tumble*dt;tumble*=exp(-dt*(.25f+immersion*2.64f));
            submersion=smooth(.34f,.98f,crash);
            if(crash>.94f){recovery=Submerged;pop=0;}
        }else{
            float blend=1-exp(-4.65f*dt);
            rotation*=1-blend;
            yaw=follow(std::remainder(yaw,2*PI_F),1.28f,2.4f,dt);course=yaw;
            if(recovery==Submerged){
                // Positive buoyancy brings the swimmer up even without a stroke.
                submersion=std::max(0.f,submersion-dt*(.26f+1.04f*effort));
                boardGap=1.48f;
                if(submersion==0)recovery=Swimming;
            }else if(recovery==Swimming){
                boardGap=std::max(.43f,boardGap-effort*dt*(1.15f+.21f*sin(swim)));
                if(press&&boardGap<.68f)recovery=Climbing;
            }else if(recovery==Climbing){
                climb=sat(climb+dt/1.17f);
                boardGap=follow(boardGap,.43f,6,dt);
            }
            float mount=smooth(.14f,.9f,climb);
            V target=side*boardGap-Xaxis()*.22f;
            float surface=sea.height(x+target.x,z+target.z);
            target.y=surface-y-.117f-submersion*1.12f+.095f*sin(PI_F*climb);
            separation+=(target*(1-mount)-separation)*blend;
            if(climb>=1){
                recovery=Riding;crash=0;phase=Paddle;
                separation=rotation=eject=tumble=V{};
                pop=impact=power=ready=this->effort=0;
                stress=lost=distance=peak=arc=floater=lipTurn=drive=climb=boardGap=0;
                show=0;grabbed=tailCaught=false;
                yaw=course=1.28f;spin=vy=0;speed=.28f;
                skip=line()<sea.wave.width*8.15f;
            }
        }
        if(simd_length(separation)>1.94f){
            V axis=unit(separation);separation=axis*1.94f;
            eject-=axis*std::max(0.f,dot3(axis,eject))*1.18f;
        }
        impact*=exp(-dt*3);
        if(z<=-24)advanceWave();
        if(crash)floatBoard(dt);
    }
    void floatBoard(float dt){
        // Planing support at the nose, tail, centre and both rails. Damped pitch & roll.
        V dir=Xaxis();
        V side=cross3(dir,V{0,1,0});
        auto depth=[&](V offset){return sea.height(x+offset.x,z+offset.z)-y;};
        auto board=boardSpec(deckID);
        float length=board.length*.5f,beam=board.beam/.536f;
        float nose=depth(dir*(.78f*length)),tail=depth(dir*(-.74f*length));
        float port=depth(side*(-.236f*beam)),star=depth(side*(.236f*beam));
        // Estimate the load transfer from centripetal acceleration and tail pressure.
        float lateral=speed*spin/9.81f;
        float equilibrium=std::clamp(.53f*lateral+.31f*lean,-.87f,.87f);
        sway+=dt*((equilibrium-massShift)*74.f-11.f*sway);
        massShift+=sway*dt;
        footPressure=follow(footPressure,sat(.5f+.31f*trim-.11f*abs(bank)-.1f*pitchRate),8,dt);
        load=follow(load,std::clamp(1+.36f*lateral*massShift+.195f*abs(pitchRate)+impact,0.f,2.7f),12,dt);
        compression=follow(compression,sat((load-1)*.92f+inside*.43f),9,dt);
        if(phase==Surf && !air && !crash){
            float imbalance=abs(lateral-massShift)+.33f*abs(sway)+abs(rockRate)*.128f;
            stress=std::max(0.f,stress+dt*(imbalance-1.11f-.53f*squat));
            if(stress>.62f)wipe("Потеря опоры на канте");
        }
        float rideHeight=.19f*(nose+tail)+.11f*(port+star)-.023f+.017f*sat(speed*.13f)-.017f*(load-1);
        float targetPitch=atanf((nose-tail)/(1.52f*length))+.018f-.112f*(footPressure-.5f);
        float targetRock=atanf((star-port)/(.472f*beam))*.79f-.48f*bank-.13f*massShift;
        if(air){rideHeight=0;targetPitch=tilt;targetRock=-bank;}
        auto spring=[&](float &v,float &rate,float target,float k){
            rate+=((target-v)*k*k-1.54f*k*rate)*dt;
            v+=rate*dt;
        };
        spring(hull,heave,rideHeight,31);
        spring(pitch,pitchRate,targetPitch,22);
        spring(rock,rockRate,targetRock,19/sqrtf(board.rail));
        // Head and shoulders lead, pelvis follows, knees absorb changes in rail load.
        float anticipate=std::clamp(.65f*lean+.14f*spin-.16f*skid,-1.15f,1.15f);
        spring(shoulderLead,shoulderRate,anticipate,10.8f);
        hipYaw=follow(hipYaw,.43f*massShift+.18f*bank,5.2f,dt);
        counter=follow(counter,std::clamp(-sway*.135f-.38f*massShift+.29f*skid,-.84f,.84f),6,dt);
        spring(knees,kneeRate,sat(.49f*compression+.58f*squat+.24f*inside+.62f*impact+.27f*abs(pitchRate)+.13f*abs(lean)),13);
        slap=follow(slap,sat(abs(pitchRate)*.52f+abs(heave)*1.3f),13,dt);
    }
    V Xaxis() const{return V{cos(yaw),0,sin(yaw)};}
    void update(Input i,float dt){
        bool edgeSkip=i.weight<-.6f&&!skipHeld;skipHeld=i.weight<-.6f;
        if(crash){fall(i,dt);return;}
        if(kick>0 || (phase==Surf&&i.exitWave&&!air&&sea.curl(x)<.31f)){
            kickOut(dt);return;
        }
        if(phase<=Catch && (edgeSkip || (line()<6.6f*sea.wave.width&&effort<.38f)))waitForNext();
        if(skip){
            show=std::max(0.f,show-dt);
            held=i.crouch;
            sea.advance(dt);
            speed=follow(speed,.23f,3,dt);lean=follow(lean,0,5,dt);
            bank=follow(bank,.09f*sin(sea.t*3),6,dt);trim=follow(trim,-.32f,5,dt);
            yaw=follow(std::remainder(yaw,2*PI_F),1.28f,2,dt);course=yaw;spin=0;
            z+=(.17f-sea.c())*dt;
            if(z<=-24)advanceWave();
            y=sea.height(x,z);floatBoard(dt);return;
        }
        V n=sea.normal(x,z);
        float d=normalized(), c=sea.c();
        auto board=boardSpec(deckID);
        show=std::max(0.f,show-dt);
        grab=follow(grab,air&&i.grab?1:0,13,dt);
        rear=follow(rear,air&&i.tailGrab&&!i.grab?1:0,13,dt);
        if(air){
            grabTime=(grab>.63f||rear>.63f)?grabTime+dt:0;
            if(grabTime>.095f){grabbed=true;tailCaught=rear>grab;}
        }
        if(phase==Surf){
            Barrel local=sea.barrel(x);
            float lip=local.fold*smooth(.44f,.98f,local.travel);
            float edge=local.fold>0?barrelPoint(local,.464f).x:7.5f;
            inside=lip*smooth(1.05f,2.4f,d)*(1-smooth(edge-.82f,edge,d));
            bool enclosed=lip>.77f && !air && d>2.05f && d<edge-.29f;
            if(enclosed){
                if(tube==0){barrels++;award("Вход в трубу",100);}
                tube+=dt;
            }else if(tube>0){
                if(tube>1.2f && lip<=.77f)award("Выход из трубы",int(100*tube));
                tube=0;
            }
            if(local.fold>.99f){
                float headroom=Sea::ceiling(local,d)-y;
                float stance=1.44f-.34f*squat-.12f*knees-.14f*inside;
                if((lip>.72f&&(d>edge-.1f||d<1.98f))||headroom<stance){
                    wipe("Накрыло в трубе");return;
                }
            }
        }
        float old=squat;
        squat=follow(squat,i.crouch?1:0,i.crouch?6:11,dt);
        lean=follow(lean,i.turn,6.6f,dt);
        trim=follow(trim,i.weight,4.5f,dt);
        float extend=(old-squat)/dt;
        charge=std::max(0.f,charge-dt*3);
        if(extend>4.5f)charge=std::max(charge,old);
        impact*=exp(-6*dt);
        bool press=i.crouch&&!held;
        held=i.crouch;
        if(phase<=Catch){
            power=follow(power,sat(i.weight),6,dt);
            effort+=dt*power;
            stroke+=dt*(.65f+power*5.25f);
            spin=follow(spin,lean*(.98f-.25f*power),5,dt);
            yaw+=spin*dt;
            course=follow(course,yaw,4.8f,dt);
            float across=sin(course);
            float slope=dot3(n,V{cos(course),0,sin(course)})/n.y;
            float gravity=9.81f*slope/(1+slope*slope);
            float paddle=2.28f*board.lift*power*(.86f+.28f*sin(stroke*2));
            float drag=mixf(.37f,.071f,smooth(2.1f,4.3f,speed))+.24f*sat(-trim);
            // Until the board planes, displacement drag prevents surfing the trough prone.
            if(d>6.36f)drag+=.065f*smooth(6.36f,7.44f,d);
            speed=std::clamp(speed+dt*(paddle+gravity-drag*speed*speed-.12f),.08f,10.f);
            bank=.095f*sin(stroke)*power+.12f*lean;
            tilt=atanf(-slope);
            bool mellow=sea.wave.amplitude<.9f;
            if(effort>1.45f && d<(mellow?7.34f:6.4f) && speed>c*.84f && across>.56f && n.z>(mellow?.135f:.29f))phase=Catch;
            if(phase==Catch)ready+=dt;
            if((d<3.65f || speed>5.5f) && effort<1.45f)wipe("Не успел разгрестись");
            if(d<3.1f && across<.53f)wipe("Волна ударила в борт");
            if(d<.48f)wipe("Волна накрыла сзади");
            if(ready>1.8f || (ready>1.17f && speed>7.45f && d>6.04f))wipe("Нос доски ушёл под воду");
            if(press&&!crash){
                if(phase==Catch){phase=Rise;rides++;}
                else wipe("Слишком рано встал");
            }
        }else if(!air){
            if(phase==Rise){
                pop=sat(pop+dt*1.72f);
                if(pop>=1)phase=Surf;
                if(abs(lean)>.87f && pop<.75f)wipe("Потеря равновесия");
            }
            // A loaded rail turns the board. The fins progressively bring velocity around.
            float grip=smooth(1.3f,6,speed);
            // Tail release: unload fins near the lip and recover alignment on the face.
            bool release=phase==Surf&&i.release&&abs(lean)>.25f&&speed>5.6f&&d<4.8f&&inside<.42f;
            skid=follow(skid,release?lean:0,release?12:7,dt);
            if(release){slideArc+=dt*abs(lean);settle=0;}
            else if(slideArc>0){
                settle+=dt;
                if(settle>.31f){
                    if(slideArc>.15f&&abs(yaw-course)<.38f&&d>1.14f&&d<6.68f){award("Снэп",160);snaps++;}
                    slideArc=settle=0;
                }
            }
            if(slideArc>.71f)wipe("Хвост доски сорвало");
            if(phase==Surf && d>-.18f && d<1.46f && speed>5.6f && abs(speed*sin(course)-c)<2.35f && sea.curl(x)<.41f)floater+=dt;
            else if(d>1.62f&&floater>0){
                if(floater>.24f){award("Флоатер",195);floaters++;}
                floater=0;
            }
            float roll=(.72f*lean+.28f*massShift)*(.68f+.22f*squat-.11f*trim);
            bank=follow(bank,roll,8,dt);
            float trimYaw=asinf(std::clamp((c+.5f*(3.25f+.81f*inside-d))/std::max(speed,5.6f),.23f,.94f));
            float centre=assist?1.32f*std::clamp(trimYaw-yaw,-.84f,.84f)*(1-sat(abs(lean)*2.1f)):0;
            float omega=(1.68f+.46f*squat-.37f*trim)*lean*(.4f+.6f*grip)*board.turn+centre+skid*1.31f;
            spin=follow(spin,omega,8,dt);
            yaw+=spin*dt;
            float slip=std::remainder(yaw-course,2*PI_F);
            course+=std::clamp(slip*board.rail*(1-.64f*abs(skid))*(5.35f+2.6f*squat+1.62f*(1-footPressure)),-2.7f,2.7f)*dt;
            V tangent={cos(course),0,sin(course)};
            float slope=dot3(tangent,n)/n.y;
            float gravity=9.81f*slope/(1+slope*slope);
            float planing=.038f/sqrtf(sea.wave.width)-.009f*(footPressure-.5f)+.009f*abs(bank)+.004f*abs(load-1);
            float drag=board.drag*planing*speed*speed+.39f+.24f*abs(trim)+3.6f*slip*slip;
            // Pumping does work only against the face. Loading at the bottom tightens the arc.
            float pump=std::max(0.f,extend)*(.25f+abs(bank)*.69f)*smooth(.08f,.48f,n.z);
            speed=std::clamp(speed+dt*(gravity-drag+pump),.12f,15.5f);
            tilt=atanf(-slope);
            if(phase==Surf && sea.curl(x)<.46f && d<4.75f && d>.45f && speed>6.f &&
                ((charge>.48f && sin(course)*speed<c+.28f) || (d<1.06f && vy>2.7f))){
                air=.001f; vy=std::clamp(vy+charge*4.86f,2.5f,6.45f);charge=0;
                course=mixf(course,asinf(std::clamp((c+.43f)/speed,0.f,.92f)),.89f);
                takeoff=yaw;grabbed=tailCaught=false;grabTime=spun=0;
            }
            if(abs(slip)>.86f+.48f*abs(skid) && speed>5)wipe("Срыв плавников");
            if(phase==Surf && trim>.82f && d>6.25f && speed>8 && sin(course)>.79f)wipe("Нос доски ушёл под воду");
            if(abs(lean)>.38f && speed>5){
                if(lastTurn*lean<0)arc=0;
                arc+=abs(spin)*dt;lastTurn=lean;
                if(d>4.5f&&lean<0)drive=1;
                if(d<3.45f&&lean>0)lipTurn=1;
                if(arc>.67f&&!release&&((lean<0&&drive&&d<5.7f)||(lean>0&&lipTurn&&d>1.65f))){
                    turns++;arc=-1.2f;carve=1;
                    award(lean<0?"Боттом-тёрн":d<3.5f?"Топ-тёрн":"Катбэк",85);
                    drive=lipTurn=0;
                }
            }else if(abs(lean)<.15f)arc=0;
        }else{
            air+=dt;vy-=9.81f*dt;
            spin=follow(spin,lean*board.spin*(7.8f+(grab+rear)*1.65f),7,dt);yaw+=spin*dt;spun=yaw-takeoff;
            tilt=follow(tilt,-trim*.68f+atan2f(vy,speed)*.64f,4,dt);
            bank=follow(bank,.48f*lean+.23f*rear-.19f*grab,4,dt);
        }
        sea.advance(dt);
        float dx=speed*cos(course)*dt;
        x+=dx;z+=(speed*sin(course)-c)*dt;if(phase>=Rise){distance+=speed*dt;total+=speed*dt;}
        peak=std::max(peak,speed);carve=std::max(0.f,carve-dt);
        float floor=sea.height(x,z);
        if(air){
            y+=vy*dt;
            if(y<=floor && air>.09f){
                hang=std::max(hang,air);
                float diff=abs(std::remainder(yaw-course,2*PI_F));
                if(diff>1.03f || tilt<-.95f || vy< -8.7f)wipe("Жёсткое приводнение");
                else {
                    if(abs(spun)>4.95f)award(grabbed?"360 + грэб":"Эйр 360",grabbed?800:560);
                    else award(grabbed?(tailCaught?"Тейл-грэб":"Инди-грэб"):"Эйр",grabbed?340:170);
                    speed*=1-.23f*diff;impact=.85f;
                    yaw=std::remainder(yaw,2*PI_F);course=mixf(course,yaw,.35f);spin*=.18f;
                }
                air=0;y=floor;
            }
        }else{
            vy=follow(vy,(floor-y)/dt,21,dt);y=floor;
        }
        floatBoard(dt);
        if(!air && phase>=Rise){
            if(normalized()<-1.05f)wipe("За гребнем");
            if(normalized()>11.8f)wipe("Волна ушла");
            lost=std::max(0.f,lost+dt*(speed<3.65f?1.f:-2.f));
            if(lost>1)wipe("Потеря скорости");
        }
    }
};
