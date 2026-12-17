#pragma once
#include "Shapes.hpp"
struct Look {
    const char* name;
    unsigned torso,legs,panels,trim;
};
inline Look style(int id){
    static constexpr Look all[]={
        {"Закат",0xff5322,0x152438,0xaf321c,0xffedc4},
        {"Лагуна",0x12bcab,0x113c46,0x086c70,0xdfef88},
        {"Ультрафиолет",0x7955eb,0x25163f,0x421f84,0xff65ac},
        {"Пингвин",0x16263a,0x142435,0x102039,0x26e6cb},
        {"Акула",0x537d9a,0x304960,0x395b75,0xf5f2d4},
        {"Утёнок",0xffc326,0x194462,0xf58822,0xfff1c2}
    };
    return all[id];
}
inline void fin(Batch& b,V root,V f,V u,V side,V col){
    // Rounded leading edge and swept tip, with thickness on both sides.
    V last=root;
    for(int j=0;j<=16;j++){
        float k=j/16.f;unsigned start=b.count();
        V centre=root+u*(k*.252f)+f*(k*k*.136f);
        float chord=.135f*powf(1.002f-k,.71f);
        for(int i=0;i<=16;i++){
            float a=i*PI_F/8;
            b.pt(centre+f*(cos(a)*chord)+side*(sin(a)*chord*.36f),
                 unit(f*cos(a)+side*(2.1f*sin(a))+u*k*.84f),col*(.83f+.21f*k));
            if(j)b.strip(start-17,i,17);
        }
        last=centre;
    }
    b.ball(last,.005f,col);
}
inline void hood(Batch& b,int id,V p,V front,V top,V side){
    V dark=rgb(0x102336),ice=rgb(0xfff1d8),amber=rgb(0xff8620),sea=rgb(0x18e1c2);
    auto egg=[&](V at,float x,float y,float z,V c){b.egg(at,front*x,top*y,side*z,c,20);};
    if(id==3){
        egg(p,.185f,.189f,.176f,dark);
        for(float s:{-1.f,1.f}){
            egg(p+front*.086f+side*(.051f*s)-top*.021f,.118f,.137f,.103f,ice);
            egg(p+front*.178f+side*(s*.067f)+top*.035f,.043f,.063f,.054f,dark);
            egg(p+front*.208f+side*(s*.064f)+top*.053f,.016f,.018f,.015f,ice);
            egg(p+front*.136f+side*(s*.113f)-top*.035f,.022f,.016f,.027f,rgb(0xff9872));
        }
        egg(p+front*.219f-top*.049f,.084f,.032f,.082f,amber);
        egg(p+front*.214f-top*.076f,.068f,.015f,.067f,rgb(0xe95c23));
        // A mint snorkel and raised diving mask sit on the hood.
        V brow=p+top*.133f+front*.092f;
        egg(brow,.059f,.058f,.177f,sea);
        egg(brow+front*.012f,.056f,.046f,.159f,rgb(0x174359));
        for(float s:{-1.f,1.f}){
            egg(brow+front*.049f+side*(.061f*s),.021f,.035f,.066f,rgb(0x4fc4df));
            V near=p+side*(s*.149f)+top*.088f;
            b.tube(near,brow+side*(s*.141f),.018f,.019f,sea,12);
            b.tube(near,near-front*.127f-top*.03f-side*(s*.049f),.018f,.018f,sea,12);
            egg(near,.037f,.034f,.028f,sea);
        }
        V tube=p+side*.189f;
        b.tube(tube-top*.05f,tube+top*.245f,.018f,.021f,sea,12);
        b.tube(tube+top*.21f,tube+top*.26f,.023f,.023f,amber,12);
        b.ball(tube+top*.26f,.023f,amber,12);
    }else if(id==4){
        V slate=rgb(0x648faa);
        egg(p+top*.011f,.212f,.176f,.171f,slate);
        egg(p+front*.05f-top*.078f,.208f,.092f,.159f,ice);
        egg(p+front*.194f-top*.04f,.099f,.061f,.14f,rgb(0x52253a));
        egg(p+top*.044f+front*.122f,.19f,.094f,.164f,slate);
        fin(b,p+top*.121f,-front*.73f,top*.69f,side*.73f,slate);
        for(float s:{-1.f,1.f}){
            V eye=p+front*.101f+side*s*.15f+top*.059f;
            b.ball(eye,.041f,ice,16);b.ball(eye+front*.017f+side*s*.019f,.029f,dark,14);
            b.ball(eye+front*.027f+side*s*.037f+top*.012f,.009f,ice);
            for(int j=0;j<3;j++){
                V a=p-front*(.01f+.039f*j)+side*(s*(.171f-.011f*j));
                b.tube(a+top*.027f,a-top*.038f-front*.018f,.006f,.003f,dark,7);
            }
        }
        for(int j=-5;j<=5;j++){
            float scale=j*.18f;
            V tooth=p+front*(.298f-.081f*scale*scale)+side*(.135f*scale)-top*.015f;
            b.tube(tooth,tooth-top*(.049f-.018f*abs(scale)),.016f,.001f,ice,8);
        }
    }else{
        V yellow=rgb(0xffce21);
        egg(p+top*.004f,.18f,.18f,.179f,yellow);
        for(float s:{-1.f,1.f}){
            egg(p+front*.134f+side*(s*.104f)+top*.037f,.034f,.049f,.034f,dark);
            b.ball(p+front*.155f+side*(s*.119f)+top*.052f,.012f,ice,10);
            egg(p+front*.097f+side*(s*.142f)-top*.018f,.032f,.022f,.018f,rgb(0xff8a50));
        }
        egg(p+front*.201f-top*.044f,.122f,.033f,.115f,amber);
        egg(p+front*.198f-top*.074f,.105f,.017f,.089f,rgb(0xf06016));
        for(int i=-1;i<=1;i++){
            V tuft=p+side*(i*.043f)+top*.168f;
            b.egg(tuft,front*.032f,(top-front*.61f+side*(i*.45f))*(i?.057f:.083f),side*.027f,yellow,14);
        }
    }
}
