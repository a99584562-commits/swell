#pragma once
#include "../Physics.hpp"
// A scripted controller for the demo and regression tests, no simulation overrides.
inline Input sessionInput(const Ride& a){
    Input i;
    if(a.crash){
        i.weight=1;
        i.crouch=a.recovery==Swimming&&a.boardGap<.53f;
    }else if(a.sea.index==0)i.weight=-1;
    else {
        i.weight=a.phase<=Catch?1:0;
        i.crouch=a.phase==Catch&&a.ready>.37f;
        if(a.sea.index==1&&a.phase==Surf){
            if(a.distance>=22&&a.distance<25){i.release=true;i.turn=1;}
            if(a.distance>32)i.turn=-1;
        }
    }
    return i;
}
