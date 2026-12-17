#pragma once
#include "Wardrobe.hpp"

struct Rider{
    V f,u,r,o,head,tail,eye,sight;
    int outfit=0,deck=0;
    V skin=rgb(0xd88757),suit=rgb(0x152438),seam=rgb(0x334a58),shirt=rgb(0xff5322),hair=rgb(0x322022),cream=rgb(0xfff0cc);
    V loc(float a,float b,float c){return o+a*f+b*u+c*r;}
    float curve(float x){return .045f+.125f*powf(std::max(x,0.f),3)+.042f*powf(std::min(x,0.f),2);}
    void board(Batch &b){
        int N=40;
        auto spec=boardSpec(deck);
        float length=spec.length*.5f;
        V pad=rgb(0x152438);
        for(int i=0;i<=96;i++){
            float x=i/48.f-1;
            float exponent=deck==1?(x>0?.62f:.29f):deck==2?.39f:deck==3?.88f:(x>0?.76f:.54f);
            float width=spec.beam*.5f*powf(std::max(.0001f,1-x*x),exponent)*(.99f+.04f*cos(x*5));
            if(deck==1&&x<-.65f)width=std::max(width,.182f);
            auto j=b.count();
            for(int k=0;k<=N;k++){
                float a=2*PI_F*k/N;
                float tip=x*length;
                if(deck==1)tip+=.137f*smooth(-.79f,-1,x)*(1-abs(sin(a)));
                V p=loc(tip,curve(x)+.038f*cos(a),sin(a)*width);
                V n=unit(u*cos(a)+r*.35f*sin(a)+f*(.1f*x));
                V col=abs(sin(a))>.935f?rgb(0xf6381f):cream;
                if(x<-.32f && cos(a)>0 && abs(sin(a))<.79f)col=pad;
                if(x>.66f)col=x>.76f?rgb(0xff5523):pad;
                if(x>.54f&&x<.58f)col=rgb(0xed5429);
                float rail=abs(sin(a));
                if(deck==1){
                    col=rail>.88f?rgb(0x075258):rgb(0x12c6ad);
                    if(sin(21*x+sin(a)*3.2f)>0.f&&rail<.87f)col=rgb(0x40e1bf);
                    if(x>.29f&&x<.58f)col=rgb(0xf8d75c);
                    if(rail<.078f)col=pad;
                }else if(deck==2){
                    col=rail>.81f?rgb(0xffe6b1):rgb(0xc47a36);
                    col*=.94f+.069f*sin(72*sin(a)+1.2f*sin(8*x));
                    if(rail<.11f||abs(rail-.59f)<.067f)col=rgb(0xffe7b6);
                    if(x>.67f)col=rgb(0x23575a);
                    if(x>.57f&&x<.62f)col=rgb(0xfef5ce);
                }else if(deck==3){
                    col=rail>.78f?rgb(0xfd5658):rgb(0x1d1b3c);
                    if(abs(x-.57f+.174f*rail)<.051f||rail<.07f)col=rgb(0xffda49);
                    if(x>.71f)col=rgb(0xfc485b);
                }
                b.pt(p,n,col);
                if(i)b.strip(j-N-1,k,N+1);
            }
        }
        for(int j=0;deck!=2&&j<18;j++){
            float x=-.85f+.03f*j;
            float half=.091f*(deck==3?.48f:1);
            b.tube(loc(x*length,curve(x)+.039f,-half),loc(x*length,curve(x)+.039f,half),.005f,.005f,pad,5);
        }
        for(int i=-1;i<=1;i++){
            if((deck==1&&!i)||(deck==2&&i))continue;
            float x=i?-.56f:-.74f;
            V a=loc(x*length,curve(x)-.03f,i*.12f);
            b.flat(a,a-f*.15f,a-f*.19f-u*(deck==2?.23f:.14f),pad);
        }
        tail=loc(-.83f*length,.085f,0);
    }
    V joint(V a,V b,V guide,float len){
        V d=unit(b-a); V bend=guide-d*dot3(guide,d);
        return (a+b)*.5f+unit(bend)*sqrtf(std::max(.0005f,len*len-.25f*simd_length_squared(b-a)));
    }
    // A single continuous mesh around the bent joint. Blend bone frames in the crease.
    void neoprene(Batch &b,V a,V mid,V tip,V guide,bool leg,float side){
        const int M=36,N=26;
        V a0=unit(mid-a),a1=unit(tip-mid);
        V axis=abs(dot3(guide,a0))>.93f?r:guide;
        V across=unit(cross3(a0,axis));
        float bend=1-dot3(a0,a1);
        for(int j=0;j<=M;j++){
            float v=2.f*j/M;
            V p=v<1?blend(a,mid,v):blend(mid,tip,v-1);
            float blendZone=smooth(.82f,1.18f,v);
            V tangent=unit(blend(a0,a1,blendZone));
            V along=unit(cross3(across,tangent)),crossway=cross3(tangent,along);
            float radii[]={.106f,.104f,.095f,.074f,.064f,.068f,.063f,.044f,.034f};
            float arms[]={.078f,.075f,.072f,.059f,.046f,.054f,.046f,.034f,.028f};
            int ix=std::min(7,int(4*v));
            float *width=leg?radii:arms;
            float radius=mixf(width[ix],width[ix+1],4*v-ix);
            auto first=b.count();
            for(int i=0;i<=N;i++){
                float angle=i*(2*PI_F/N);
                V n=along*cos(angle)+crossway*sin(angle);
                float ripple=sin(v*73+sin(3*angle)*1.58f);
                float folds=.0027f*ripple*exp(-19*(v-1)*(v-1))*bend;
                V color=leg?suit:shirt;
                if(leg){
                    if(v>.69f+.07f*cos(angle)&&v<1.26f && cos(angle)>.21f)color=rgb(0x263345);
                    if(abs(sin(angle)-.67f*side)<.075f)color=seam;
                    if(v>1.8f)color=rgb(0x0b1621);
                    if(v>1.7f && v<1.78f && side>0)color=rgb(0xf56b31);
                }else{
                    if(v>.4f)color=rgb(0x1b2b40);
                    if(v>.5f&&v<.6f)color=cream;
                    if(v>.62f&&v<.69f)color=shirt;
                    if(v>1.91f)color=skin;
                }
                if(outfit&&v<1.88f){
                    if(!leg){
                        color=v>.55f?suit:shirt;
                        if(v>.44f&&v<.55f)color=cream;
                        if(outfit==2&&sin(16.f*v+angle)>.53f)color=cream;
                        if(outfit==5&&v>1.17f)color=shirt;
                    }else{
                        color=suit;
                        if(abs(cos(angle)-.26f*side)<.17f)color=rgb(style(outfit).panels);
                        if(v>1.56f&&v<1.69f)color=cream;
                    }
                }
                b.pt(p+n*(radius+folds),unit(n+tangent*.1f*ripple*bend),color);
                if(j)b.strip(first-N-1,i,N+1);
            }
        }
    }
    void build(Batch &b,const Ride& a,bool fp,bool fitting=false){
        outfit=a.suitID;deck=a.deckID;
        Look design=style(outfit);
        shirt=rgb(design.torso);suit=rgb(design.legs);cream=rgb(design.trim);
        float t=a.sea.t,fall=smooth(0,.68f,a.crash)*(1-smooth(.71f,1.58f,a.crash)),spin=4.2f*fall;
        float swim=smooth(.74f,1.43f,a.crash)*(1-smooth(.31f,.96f,a.climb));
        float pull=smooth(0,.32f,a.climb)*(1-smooth(.71f,1,a.climb));
        float paddleRoll=sin(a.stroke-.24f)*a.power;
        float tuck=std::max(a.grab,a.rear);
        float flight=smooth(.0f,.26f,a.air);
        float chin=a.shoulderLead*.42f+.18f*a.skid;
        float breath=sin(t*3.1f+.24f*sin(t));
        V dir=X*cos(a.yaw)+Z*sin(a.yaw);
        float pitch=a.pitch+.32f*fall;
        f=unit(dir*cos(pitch)+up*sin(pitch));
        V across=unit(cross3(f,up));
        float angle=a.rock+spin;
        r=unit(across*cos(angle)-cross3(f,across)*sin(angle));
        u=cross3(r,f);
        o=V{0,a.y+a.hull,a.z}+up*(sin(PI_F*fall)*.68f);
        board(b);
        V boardF=f,boardU=u,boardR=r;
        float progress=a.pop*(1-smooth(.15f,.89f,a.crash));
        float p=smooth(.13f,1,progress),push=smooth(0,.43f,progress),stepin=smooth(.17f,.8f,progress);
        float low=std::min(1.33f,std::max(std::max(tuck,.52f*a.squat+.5f*a.knees),.75f*sin(progress*PI_F))+.19f*abs(a.lean)+.19f*a.impact+.23f*a.inside+.16f*flight+.061f*(1+sin(t*3.48f+2*a.bank))*p);
        V deck=o;
        if(a.crash){
            o+=a.separation;
            V along=X*cos(a.yaw+a.rotation.y*fall)+Z*sin(a.yaw+a.rotation.y*fall);
            f=unit(along*cos(a.rotation.z*fall)-up*sin(a.rotation.z*fall));V lat=unit(cross3(along,up));
            r=lat*cos(a.rotation.x*fall)+cross3(f,lat)*sin(a.rotation.x*fall);u=cross3(r,f);
            if(a.crash>1.55f){
                f=unit(blend(boardF,dir,swim));
                r=unit(blend(boardR,cross3(dir,up),swim));u=unit(cross3(r,f));r=cross3(f,u);
            }
        }
        float flex=a.massShift+.12f*a.shoulderRate;
        V bodyUp=unit(blend(u,up,.77f*p)+r*(flex*.37f*p)+f*(a.trim*.09f*p));
        // Hips counterbalance the shoulders over the planted feet.
        V hip=loc(-.19f+.071f*p+.224f*(a.footPressure-.5f)*p-.09f*a.rear,.207f,0)+bodyUp*(.487f*p+.133f*push-.242f*low*p-.067f*tuck);
        hip+=p*(r*(.09f*a.counter-.045f*low)+up*(.012f*breath-.028f*abs(a.sway)))-up*(swim*.34f);
        hip+=u*(.098f*sin(stepin*PI_F)+.075f*pull)-r*.087f*pull;
        float twist=.36f*a.shoulderLead+.22f*a.skid+.085f*sin(t*2.7f)+.22f*a.rear;
        V belly=unit(blend(f+u*(.17f+.31f*push),bodyUp+f*(.084f+.17f*low-.36f*a.rear)+r*(.14f+low*.28f),p)+up*(swim*.63f));
        V torso=unit(blend(f*.91f+u*(.29f+.44f*push)-r*.106f*paddleRoll,bodyUp+f*(.19f+.14f*low+.45f*a.grab-.82f*a.rear)+r*(.18f+.36f*low+.14f*a.counter-.21f*a.inside),p)+up*(swim*.93f)+f*(.018f*breath));
        auto orient=[&](V axis,float amount){
            V right=r*cos(amount)-f*sin(amount);
            return unit(right-axis*dot3(axis,right));
        };
        float hipTurn=p*(1.38f+a.hipYaw*.35f);
        float topTurn=p*(1.14f+twist);
        V pelvis=orient(belly,hipTurn);
        V side=orient(torso,topTurn);
        float roll=(1-p)*(.39f*paddleRoll+.32f*swim*sin(a.swim))+.36f*p*a.counter;
        side=unit(side*cos(roll)+cross3(torso,side)*sin(roll));
        V chest=cross3(torso,side);
        V shoulder=hip+belly*.231f+torso*.268f+u*.098f*pull;
        V neck=shoulder+torso*.068f;
        V gaze=unit(blend(f,r*(chin-.39f)+f*.81f,p)+up*(.17f+.18f*(1-p)-.15f*low)-r*(.225f*swim+.24f*a.rear));
        gaze=unit(blend(gaze,X+.15f*Z,.32f*p*(1-flight)));
        if(fitting)gaze=unit(dir*.76f+Z*(.62f+.13f*sin(t*1.6f))+up*(.017f+.04f*cos(t*2.7f)));
        head=neck+unit(bodyUp+up*.45f)*.136f+gaze*.078f;
        eye=head+gaze*.113f+up*.025f;
        sight=unit(blend(gaze, X*.98f+Z*.16f+up*.012f,.51f*p));
        b.egg(hip,pelvis*.177f,belly*.139f,cross3(belly,pelvis)*.126f,suit,20);
        V spine=hip+belly*.105f;
        b.tube(hip,spine,.164f,.142f,suit,20,chest,.75f);
        b.tube(spine,spine+belly*.04f,.15f,.157f,seam,20,chest,.79f);
        for(int j=0;j<=35;j++){
            float h=j/35.f;
            V spineAxis=unit(blend(belly,torso,smooth(.05f,.85f,h)));
            V ribs=unit(blend(pelvis,side,h));
            ribs=unit(ribs-spineAxis*dot3(spineAxis,ribs));
            V front=cross3(spineAxis,ribs);
            V centre=blend(spine+belly*.025f,shoulder,h)+(belly-torso)*(.143f*h*(1-h));
            unsigned start=b.count();
            for(int k=0;k<=48;k++){
                float angle=k*PI_F/24;
                float ca=cos(angle),sa=sin(angle);
                V n=unit(ribs*ca+front*sa*1.41f);
                float folds=sin(43*h+2.6f*sin(angle*3)+cos(angle*5.2f))*exp(-5*h);
                float width=.154f+.061f*smooth(.12f,.84f,h)+.009f*folds-.012f*sin(PI_F*h);
                float thick=.115f+.027f*smooth(.16f,.83f,h)+.008f*folds;
                V q=centre+ribs*ca*width+front*sa*thick;
                V col=shirt;
                if(abs(ca)>.79f+.13f*h || h<.13f-.14f*sa)col=suit;
                if(abs(abs(ca)-.735f)<.043f)col=rgb(0xbf361c);
                if(sa<-.96f && abs(ca)<.045f)col=rgb(0x421f20);
                if(h>.77f+.21f*abs(ca))col=rgb(0xec441c);
                if(sa<-.61f && abs(ca)>.48f && h>.32f && h<.69f)col=rgb(0xd44223);
                if(sa<-.32f && h>.68f && h<.721f)col=rgb(0xf4c383);
                if(abs(ca)>.91f && h>.35f && h<.64f)col=rgb(0x263e50);
                if(outfit){
                    col=shirt;
                    if(abs(ca)>.82f)col=rgb(design.panels);
                    if(outfit==1&&sin(19*h+5*ca+sin(angle*6))>.44f)col=rgb(0x09656d);
                    if(outfit==2&&sin(17*h+4*abs(ca))>.16f)col=rgb(0x301c6b);
                    if(outfit==2&&sin(17*h+4*abs(ca))>.865f)col=cream;
                    if((outfit==3||outfit==4)&&sa>.51f+.15f*h)col=rgb(0xf6f1db);
                    if(outfit==5&&sa>.57f)col=rgb(0xffedb5);
                    if(h<.13f||h>.93f)col=rgb(design.panels);
                }
                b.pt(q,unit(n+spineAxis*.19f*folds),col);
                if(j)b.strip(start-49,k,49);
            }
        }
        b.egg(shoulder,side*.223f,torso*.077f,chest*.146f,shirt,20);
        b.tube(shoulder+torso*.043f,neck,.123f,.092f,suit,14,chest,.82f);
        b.tube(neck,head,.077f,.084f,skin,14);
        // Shoulder yoke and short rear zip sit on the moving upper back.
        V collar=shoulder-chest*.144f;
        b.tube(collar+torso*.014f,collar-torso*.082f,.007f,.005f,suit,7);
        b.tube(collar-torso*.067f,collar-torso*.094f,.008f,.009f,cream,8);
        if(outfit==4)fin(b,shoulder-torso*.172f-chest*.112f,-torso,-chest,side,shirt);
        if(outfit==5){
            for(int j=0;j<32;j++){
                float angle=2*PI_F*j/32;
                V q=hip+belly*.071f+(pelvis*cos(angle)+cross3(belly,pelvis)*sin(angle))*.202f;
                b.ball(q,.059f,j%8<4?rgb(0xfffaf0):rgb(0xff442a),10);
            }
        }
        if(outfit==3){
            b.tube(shoulder+torso*.024f,neck+torso*.022f,.122f,.11f,cream,22,chest,.85f);
            b.egg(shoulder+chest*.151f,side*.086f,torso*.036f,chest*.021f,rgb(0xf25436),12);
        }
        if((!fp || a.crash)&&outfit>=3){
            V right=unit(cross3(gaze,up)),top=cross3(right,gaze);
            hood(b,outfit,head,gaze,top,right);
        }else if(!fp || a.crash){
            V right=unit(cross3(gaze,up)),top=cross3(right,gaze);
            b.egg(head,gaze*.106f,top*.132f,right*.092f,skin,18);
            b.egg(head+top*.058f-gaze*.026f,gaze*.119f,top*.105f,right*.106f,hair,18);
            b.egg(head+gaze*.036f-top*.054f,gaze*.063f,top*.075f,right*.078f,skin,14);
            b.egg(head+gaze*.108f-top*.012f,gaze*.021f,top*.027f,right*.014f,skin,10);
            for(float s:{-1.f,1.f}){
                b.egg(head+right*(s*.092f),gaze*.02f,top*.034f,right*.014f,skin,10);
                b.egg(head+gaze*.097f+right*s*.039f+top*.018f,gaze*.009f,top*.007f,right*.019f,hair,8);
            }
            V brow=head+gaze*.097f+top*.034f;
            for(float q:{-1.f,1.f}){
                b.tube(brow+right*(q*.022f),brow+right*(q*.059f)-gaze*.012f,.004f,.003f,hair,6);
                b.egg(head+right*(q*.094f)-top*.007f,gaze*.012f,top*.02f,right*.008f,rgb(0xa8593c),10);
                b.egg(head+right*(q*.082f)+top*.021f-gaze*.031f,top*.053f,right*.016f,gaze*.052f,hair,10);
            }
            b.tube(head+gaze*.1f-top*.052f-right*.024f,head+gaze*.1f-top*.052f+right*.024f,.003f,.003f,rgb(0x813a2a),6);
            b.egg(head+gaze*.048f-top*.078f,gaze*.049f,top*.049f,right*.069f,rgb(0xa85c42),16);
            for(int k=0;k<72;k++){
                float l=k*2.4f,rad=.092f*sqrtf((k+.5f)/72);
                V h=head+gaze*(cos(l)*rad-.025f)+right*(sin(l)*rad)+top*(.148f-rad*.56f);
                V lock=unit(gaze*.77f+right*(.38f+.21f*sin(k*1.72f))+top*(.24f*sin(l)));
                b.egg(h,lock*.058f,top*(.032f+.01f*sin(3*l)),unit(cross3(lock,top))*.027f,hair*(1.11f+.35f*sin(l*12)),10);
            }
        }
        for(float s:{-1.f,1.f}){
            float phi=a.stroke+(s>0?PI_F:0);
            V root=hip+pelvis*(s*.095f);
            float stepFoot=smooth(s<0?.12f:.25f,s<0?.7f:.81f,progress);
            V foot=blend(loc(-1.033f,.141f+.06f*sin(phi)*a.power,.107f*s),loc(-.106f-.337f*s,.126f,-.066f),stepFoot);
            foot+=u*(.11f*sin(stepFoot*PI_F)) + swim*(up*(-.23f+.122f*sin(a.swim+s*1.57f))+r*(s*.12f+.21f)+f*.14f);
            foot+=fall*(u*(s*.21f)+r*(s*.27f));
            V knee=joint(root,foot,blend(u+.18f*s*r,r+f*(.43f-.31f*s+.37f*a.hipYaw+.22f*a.lean),stepin),.434f);
            if(stepin<.2f)knee=blend(blend(root,foot,.54f)+u*.018f,knee,stepin*5);
            knee+=u*(swim*.081f*std::max(0.f,sin(a.swim+s*1.57f)));
            neoprene(b,root,knee,foot,r,true,s);

            b.tube(blend(knee,foot,.83f),blend(knee,foot,.9f),.047f,.045f,seam);
            V toes=foot+blend(-f*.176f,r*.132f+f*(.091f-.053f*s),stepin)-u*.022f;
            b.limb(foot,toes,.041f,.048f,.031f,skin);
            V middle=blend(foot,toes,.45f)-u*.014f;
            V axis=unit(toes-foot);
            b.egg(middle,axis*.12f,u*.038f,unit(cross3(axis,u))*.048f,skin,12);
            for(int j=-2;j<=2;j++)b.ball(toes+blend(r,f,stepin)*(.016f*j)+blend(-f,r,stepin)*.029f,.012f,skin);
            if(s>0){
                V last=foot;
                for(int k=1;k<=15;k++){
                    float v=k/15.f;V next=blend(foot,tail,v)+(r*.36f-u*.085f)*sin(PI_F*v);
                    b.tube(last,next,.005f,.005f,suit,5);last=next;
                }
            }
            V arm=shoulder+side*(s*.199f);
            float stroke=phi+swim*(a.swim-a.stroke);
            float strength=mixf(a.power,.76f,swim);
            float recovery=std::max(0.f,-sin(stroke));
            V paddle=arm+f*(cos(stroke)*.598f*strength+.19f*(1-strength))+r*(s*(.113f+.29f*recovery+.065f*sin(stroke)))-u*(.24f+.41f*sin(stroke)*strength);
            paddle+=r*(-.25f*swim);
            if(pull>0){
                V grip=deck+boardF*(.22f-.126f*s)+boardR*(.119f+.106f*s)+boardU*.122f;
                paddle=blend(paddle,grip,pull);
            }
            V hand=blend(paddle,loc(.238f,.12f,.227f*s),smooth(0,.22f,progress));
            V reach=arm+f*(-s*(.48f+.097f*a.lean))+r*(.32f-.17f*a.lean*s+.058f*sin(t*2.45f))-bodyUp*(.21f+.11f*low+.214f*s*a.lean+.082f*sin(t*2.7f+s));
            reach+=up*(s*.23f*a.shoulderLead+.13f*flight)+r*(.215f*a.counter-.14f*s*a.shoulderRate)+f*(.14f*twist);
            if(s>0)reach=blend(reach,arm-f*.44f-r*.42f+up*.12f,sat(-a.massShift));
            if(s<0)reach=blend(reach,arm+f*.42f+r*.22f+up*.28f,sat(abs(a.skid)));
            hand=blend(hand,reach,smooth(.36f,.93f,progress));
            if(s>0){
                // Rear hand trails across the face in world space even on a steep board.
                V drag=arm-X*(.28f+.087f*sin(t*2.71f))-Z*(.42f+.068f*sin(t*2.22f));
                float surface=a.sea.height(a.x+drag.x,drag.z);
                drag.y=std::clamp(surface+.12f+.096f*sin(t*4.28f),arm.y-.44f,arm.y-.095f);
                hand=blend(hand,drag,a.inside*.97f);
            }
            if(s<0)hand=blend(hand,loc(.18f,.132f,.225f),a.grab);
            else hand=blend(hand,loc(-.64f,.138f,.151f),a.rear);
            if(fall)hand+=(up*.24f+side*s*.42f)*fall;
            if(simd_length(hand-arm)>.637f)hand=arm+unit(hand-arm)*.637f;
            V flexDir=blend(-f+r*s+(.28f+.77f*recovery)*u,-r*.73f-up*(.16f+.28f*s*a.counter)-.21f*f*s,p);
            flexDir=blend(flexDir,-boardF*.69f+boardR*(.41f+.86f*s)+boardU*.22f,pull);
            if(s>0)flexDir=blend(flexDir,up*.55f-X*.62f+Z*.19f,a.inside*.97f);
            V elbow=joint(arm,hand,flexDir,.329f);
            b.ball(arm,.078f,shirt,14);
            neoprene(b,arm,elbow,hand,u,false,s);
            if(s<0){
                V axis=unit(hand-elbow);
                V band=hand-axis*.053f;
                b.tube(band-axis*.018f,band+axis*.018f,.041f,.039f,suit,18);
                b.ball(band+up*.032f,.024f,seam,10);
            }
            V fingers=unit(blend(unit(hand-elbow),-u,s<0?a.grab:a.rear));
            b.limb(hand,hand+fingers*.088f,.029f,.038f,.032f,skin);
            V lateral=unit(cross3(fingers,abs(fingers.y)>.94f?f:up));
            V palm=unit(cross3(fingers,lateral))*s;
            for(int j=0;j<4;j++){
                float spread=(j-1.5f)*.016f;
                V a1=hand+fingers*.078f+lateral*spread;
                V knuckle=a1+fingers*(.042f-.004f*abs(j-1))+lateral*(spread*.21f)+palm*.004f;
                b.tube(a1,knuckle,.0098f,.008f,skin,8);
                b.tube(knuckle,knuckle+fingers*(.032f-.02f*tuck)+palm*(.012f+.024f*tuck),.008f,.006f,skin,8);
            }
            {
                V thumb=hand+fingers*.042f+lateral*(s*.027f);
                b.tube(thumb,thumb+lateral*(s*.025f)+fingers*.048f,.014f,.009f,skin,8);
            }
        }
        o=deck;
    }
};
