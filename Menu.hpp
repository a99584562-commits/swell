#pragma once
#include <vector>
#include <algorithm>
enum class Panel { Main, Options, Guide, Gear };
enum class Action { Start, Waves, Options, Guide, Back, Home, Retry, Volume, Assist, Camera, Display, Hints, Quality, Sound, Select, Gear, Suit, Board, Rotate };
struct Hit {
    float x,y,w,h;
    Action action;
    int arg;
    bool contains(float px,float py)const{return px>=x&&px<=x+w&&py>=y&&py<=y+h;}
};
struct Menu {
    Panel panel=Panel::Main;
    int selection=0,focus=0,hover=-1,quality=0,level=7;
    int angle=0;
    bool hints=true,byMouse=false;
    float pointerX=-1,pointerY=-1;
    std::vector<Hit> targets;
    void change(Panel p){
        panel=p;focus=0;hover=-1;byMouse=false;targets.clear();
    }
    void point(float x,float y){
        pointerX=x;pointerY=y;byMouse=true;hover=-1;
        for(int i=0;i<int(targets.size());i++)if(targets[i].contains(x,y))hover=i;
    }
    void stepFocus(int delta){
        int n=int(targets.size());
        if(!n)return;
        focus=(focus+delta+n)%n;
        byMouse=false;
    }
    bool target(float x,float y,float w,float h,Action action,int arg=0){
        int i=int(targets.size());
        targets.push_back({x,y,w,h,action,arg});
        bool hot=byMouse?targets.back().contains(pointerX,pointerY):focus==i;
        if(hot&&byMouse)hover=i;
        return hot;
    }
};
