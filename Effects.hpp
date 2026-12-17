#pragma once
#include "Rider.hpp"
#include <deque>
struct Drop {V p,v;float age,life,radius,alpha;};
struct Trace {V p,side;float age,v,bank;};
struct Effects{
    std::vector<Drop> drops;
    std::deque<Trace> track;
    std::mt19937 rng{2171};
    float ran(){return (rng()>>8)/16777216.f;}
    float carry=0,emit=0;
    void tick(Ride &a,float dt){
        const Sea& sea=a.sea;
        for(auto& d:drops){
            d.age+=dt;d.v.y-=9.81f*dt;d.p+=d.v*dt;d.p.z-=sea.c()*dt;
        }
        drops.erase(std::remove_if(drops.begin(),drops.end(),[&](Drop d){
            return d.age>d.life || d.p.y<sea.height(d.p.x,d.p.z)-.04f;
        }),drops.end());
        for(auto &w:track){w.age+=dt;w.p.z-=sea.c()*dt;}
        while(!track.empty()&&track.front().age>2.65f)track.pop_front();
        V f={cos(a.yaw),0,sin(a.yaw)},side=cross3(f,up),p={a.x,a.y,a.z};
        if(!a.air&&!a.crash){
            carry+=dt;
            if(carry>.014f){
                carry=0;track.push_back({p-f*.59f,side,0,a.speed,a.bank});
            }
            emit+=dt*(26.f+a.speed*(134+170*abs(a.bank))+a.impact*1350);
            while(emit>=1){
                emit--;
                float s=ran()>.5f?1.f:-1.f;
                if(ran()<abs(a.bank)*.75f)s=a.bank>0?-1:1;
                float pressure=sat(a.speed*.11f)*(.64f+.89f*abs(a.bank))+.64f*a.impact+.19f*a.slap;
                bool stroke=a.phase<=Catch && ran()<a.power*.42f;
                if(stroke)s=sin(a.stroke)>0?-1:1;
                V q=p+side*(s*(stroke?.43f:(.218f+.103f*ran())))+f*(stroke?.32f:(ran()*1.14f-.77f));
                q.y=sea.height(q.x,q.z)+.058f;
                V vel=f*(a.speed*(.22f+.46f*ran()))+side*(s*(.34f+ran()*pressure*3.67f))+up*(.36f+ran()*pressure*2.7f);
                V n=sea.normal(q.x,q.z);
                vel.y+=std::clamp((-n.x*vel.x+n.z*(sea.c()-vel.z))/n.y,-.35f,3.8f);
                vel+=n*(.13f+ran()*pressure*.56f);
                if(stroke)vel+=up*ran()*1.36f-f*1.1f;
                float b=ran();
                drops.push_back({q,vel,0,.19f+.62f*ran(),.006f+.026f*b*b,.42f+.58f*ran()});
            }
        }
        if(a.recovery==Swimming&&ran()<.82f){
            V q=p+a.separation+side*(.4f*sin(a.swim));
            q.y=sea.height(q.x,q.z)+.1f;
            drops.push_back({q,up*ran()*1.7f+side*(ran()-.5f)*2.f,0,.4f,.047f,.78f});
        }
        if(a.crash>0&&a.crash<.32f)for(int i=0;i<22;i++){
            float a1=ran()*PI_F*2;V d=X*sin(a1)+Z*cos(a1);
            drops.push_back({p+d*ran()+Z*.48f,d*ran()*4.f+up*(1.1f+ran()*5),0,.68f,.05f+ran()*.137f,.9f});
        }
    }
    void puff(Batch &b,V p,V dx,V dy,V col,float alpha){
        unsigned j=b.count();
        b.pt(p-dx-dy,V{-1,-1,1},col,alpha);b.pt(p+dx-dy,V{1,-1,1},col,alpha);
        b.pt(p+dx+dy,V{1,1,1},col,alpha);b.pt(p-dx+dy,V{-1,1,1},col,alpha);
        b.quad(j,j+1,j+2,j+3);
    }
    void draw(Batch& b,Batch& birds,const Ride& a,const Scene& s){
        V right=s.right.xyz,vert=s.up.xyz;
        V white={.93f,.99f,1};
        float t=a.sea.t;
        for(auto &w:track){
            for(float side:{-1.f,1.f}){
                float scale=.93f-side*w.bank*.56f;
                for(int j=0;j<4;j++){
                    float age=w.age;
                    float bias=sin(21*w.p.z+27*w.p.x+j*7.7f);
                    V p=w.p+side*w.side*(.16f+age*(.54f+w.v*.102f)*scale*(1+.28f*bias)*(.28f+.24f*j));
                    p.y=a.sea.height(p.x,p.z)+.052f;
                    float radius=.092f+.074f*age+.04f*bias;
                    puff(b,p-X*a.x,X*radius,unit(cross3(X,a.sea.normal(p.x,p.z)))*radius,white,sat(w.v/6)*(.36f+.13f*bias)*(1-age/2.65f)*scale);
                }
            }
        }
        // Re-use each longitudinal slice for rim spindrift, rain and impact foam.
        // The seeds are fixed to water coordinates, so moving the camera does not reseed them.
        for(int i=0;i<1320;i++){
            int cell=int(floorf(a.x*16.f))-189+i;
            float wx=cell/16.f,dx=wx-a.x;
            Barrel sec=a.sea.barrel(wx);
            float fade=smooth(69,43,dx)*smooth(23,14,abs(a.z));
            float thick=sec.width;
            float age=fmodf(abs(cell*.61803f)+t*.91f,1.f);
            float strength=.5f+.5f*sin(wx*.32f-.43f*t+sin(wx*.15f));
            float z=sec.crest+age*(.68f+strength*.9f);
            float y=a.sea.height(wx,z)+age*(1-age)*(.58f+strength*2.35f)-.02f;
            float rad=.041f+.18f*strength*age+.139f*abs(sin(wx*139.f));
            puff(b,V{dx,y,z},right*rad,vert*rad,white,(.12f+.45f*strength)*sin(age*PI_F)*(1-sec.fold));
            if(sec.fold<.01f||fade<=0)continue;
            SectionPoint tip=barrelPoint(sec,.5f);
            float endZ=sec.crest+tip.x*thick;
            float floor=a.sea.height(wx,endZ);
            float impact=smooth(1.7f,-.2f,tip.y-floor)*smooth(.56f,.92f,sec.travel);
            float air=smooth(.3f,1,sec.fold)*fade;
            V mist=V{dx,sec.crown+sec.thickness,sec.crest+thick*3.54f};
            mist+=up*(age*(1-age)*3.f)-Z*(age*2.03f);
            puff(b,mist,right*rad*1.35f,vert*rad*1.6f,white,air*.31f*sin(age*PI_F));
            if(air<=0)continue;
            for(int j=0;j<4;j++){
                float seed=cell*4+j;
                float age=fmodf(abs(sin(seed*.83f))*21.14f+1.53f*t,1.f);
                float r=.19f+.32f*age;
                V wisps=V{dx+.3f*age*sin(seed),sec.crown+.36f*sec.thickness,sec.crest+3.32f*thick};
                wisps+=up*(age*(1-age)*(1.96f+sin(seed))-age*.4f)+Z*(age*1.72f);
                puff(b,wisps,right*r,vert*r,white,.24f*air*sin(age*PI_F));
            }
            for(int j=0;j<7;j++){
                float seed=cell*7+j;
                float age=fmodf(abs(sin(seed*.83f))*21.14f+1.44f*t,1.f);
                float variation=sin(seed*4.74f);
                if(impact<1){
                    // Foam dragged off the falling lip keeps its downward velocity.
                    float fall=(.35f+2.7f*sec.travel)*age+1.94f*age*age;
                    V rain={dx+.15f*sin(seed),tip.y-fall+.21f*variation,endZ+age*(.68f+.76f*variation)-.42f*sin(seed)};
                    float r=(.161f+.21f*abs(variation))*(1-.62f*age)*sqrtf(thick);
                    puff(b,rain,right*r,vert*(r+.18f*age),white,air*(1-impact)*.76f*(1-age*age));
                }
                if(impact>.01f){
                    float spread=age*(1.4f+1.28f*variation);
                    z=endZ-.26f*thick-spread;
                    y=a.sea.height(wx,z)+age*(1-age)*(2.4f+2.1f*sin(seed*.34f))*sqrtf(thick);
                    rad=.12f+.21f*age+.237f*abs(variation);
                    puff(b,V{dx+.3f*age*variation,y,z},right*rad,vert*(rad*1.29f),white,air*impact*.84f*sin(age*PI_F));
                }
            }
        }
        for(auto& d:drops){
            float q=d.age/d.life,r=d.radius*(1+.58f*q);
            puff(b,d.p-X*a.x,right*r,vert*r+d.v*.0035f,white,d.alpha*(1-q*q));
        }
        for(int i=0;i<7&&a.inside<.01f;i++){
            V p=V{46+8*cos(.16f*t+i*3.f),9.2f+3.1f*sin(t*.27f+i*47.f)+5.f*a.inside,36+14*sin(.089f*t+i*7.1f)};
            for(float side:{-1.f,1.f}){
                V mid=p+Z*side*.36f+up*(.118f+.096f*sin(t*4+i));
                V tip=mid+Z*side*.34f-up*(.154f+.18f*sin(t*4+i))+X*.16f;
                birds.flat(p-X*.11f,mid,p+X*.114f,rgb(0x454451));birds.flat(mid,p+X*.114f,tip,rgb(0x454451));
            }
        }
    }
};
