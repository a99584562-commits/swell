#pragma once
#include "Engine.hpp"
static NSColor *ink(float r,float g,float b,float a=1){return [NSColor colorWithSRGBRed:r green:g blue:b alpha:a];}
static void pill(float x,float y,float w,float h,float radius,NSColor *color){
    [color setFill];[[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,w,h) xRadius:radius yRadius:radius]fill];
}
static void word(NSString *str,float x,float y,float size,NSColor *color,float weight=NSFontWeightSemibold,float align=0,float kern=0,bool italic=false){
    NSFont *font=[NSFont systemFontOfSize:size weight:weight];
    if(italic)font=[[NSFontManager sharedFontManager]convertFont:font toHaveTrait:NSItalicFontMask];
    auto attrs=@{NSFontAttributeName:font,NSForegroundColorAttributeName:color,NSKernAttributeName:@(kern)};
    [str drawAtPoint:NSMakePoint(x-[str sizeWithAttributes:attrs].width*align,y) withAttributes:attrs];
}
static void strokeBox(float x,float y,float w,float h,float r,NSColor *color,float line=1){
    [color setStroke];auto p=[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,w,h) xRadius:r yRadius:r];
    p.lineWidth=line;[p stroke];
}
static void fade(NSRect rect,NSColor *a,NSColor *b,float angle){
    NSGradient *grad=[[NSGradient alloc]initWithStartingColor:a endingColor:b];[grad drawInRect:rect angle:angle];
}
static void sunWave(float x,float y,float size,NSColor *accent){
    pill(x+size*.39f,y,size*.48f,size*.48f,size*.24f,accent);
    for(int k=0;k<3;k++){
        auto p=[NSBezierPath bezierPath];p.lineWidth=size*.085f;p.lineCapStyle=NSLineCapStyleRound;
        for(int i=0;i<38;i++){
            float z=i/37.f;
            NSPoint q=NSMakePoint(x+z*size,y+size*(.52f+k*.17f+.063f*sin(z*7.7f-.61f)));
            if(i)[p lineToPoint:q];else [p moveToPoint:q];
        }
        [accent setStroke];[p stroke];
    }
}
static void soundMark(float x,float y,bool on,NSColor *col){
    auto p=[NSBezierPath bezierPath];
    [p moveToPoint:NSMakePoint(x-11,y-4)];[p lineToPoint:NSMakePoint(x-6,y-4)];
    [p lineToPoint:NSMakePoint(x,y-9)];[p lineToPoint:NSMakePoint(x,y+9)];
    [p lineToPoint:NSMakePoint(x-6,y+4)];[p lineToPoint:NSMakePoint(x-11,y+4)];[p closePath];[col set];[p fill];
    p=[NSBezierPath bezierPath];p.lineWidth=2;p.lineCapStyle=NSLineCapStyleRound;
    if(on)for(float w:{4.f,8.f}){
        [p moveToPoint:NSMakePoint(x+w,y-w)];
        [p curveToPoint:NSMakePoint(x+w,y+w) controlPoint1:NSMakePoint(x+1.6f*w,y-w*.5f) controlPoint2:NSMakePoint(x+1.6f*w,y+w*.5f)];
    }else{
        [p moveToPoint:NSMakePoint(x+5,y-3)];[p lineToPoint:NSMakePoint(x+11,y+3)];
        [p moveToPoint:NSMakePoint(x+11,y-3)];[p lineToPoint:NSMakePoint(x+5,y+3)];
    }
    [p stroke];
}
static void waveLine(float x,float y,int k,float width,NSColor *color,float clock){
    auto p=[NSBezierPath bezierPath];p.lineWidth=2.2f;p.lineCapStyle=NSLineCapStyleRound;
    float amps[]={12,19,29,8,24};
    for(int j=0;j<=96;j++){
        float f=j/96.f,z=f-.54f-.014f*sin(clock*1.38f);
        float h=amps[k]*exp(-z*z*(z<0?27.f:94.f))+.067f*amps[k]*sin(17*f-clock);
        if(k==4||k==1)h+=amps[k]*(k==4?.59f:.34f)*exp(-125*(z+.28f)*(z+.28f));
        NSPoint pt=NSMakePoint(x+width*f,y-h);
        if(j)[p lineToPoint:pt];else[p moveToPoint:pt];
    }
    [color setStroke];[p stroke];[p lineToPoint:NSMakePoint(x+width,y+4)];[p lineToPoint:NSMakePoint(x,y+4)];[p closePath];
    [[color colorWithAlphaComponent:.115]setFill];[p fill];
}
static void button(Menu &m,Action act,NSString *name,float x,float y,float w,float h,bool primary=false){
    bool hot=m.target(x,y,w,h,act);
    auto fg=primary?ink(.033,.098,.114):ink(1,1,1);
    auto bg=primary?(hot?ink(1,.826,.46):ink(1,.73,.318)):ink(.045,.126,.159,hot?.97:.76);
    pill(x,y,w,h,h*.49f,bg);
    if(!primary)strokeBox(x+.5,y+.5,w-1,h-1,h*.49f,hot?ink(1,.85,.58):ink(.92,1,1,.29),hot?2:1);
    if(primary){
        word(name,x+26,y+h*.5f-13,20,fg,NSFontWeightBold);
        word(@"→",x+w-34,y+h*.5f-18,27,fg,NSFontWeightSemibold,.5);
    }else word(name,x+w*.5f,y+h*.5f-10,16,fg,NSFontWeightSemibold,.5);
}
static void menuScreen(Game& g,float w,float h){
    auto &m=g.menu;
    auto white=ink(1,.991,.948),gold=ink(1,.796,.413),sub=ink(.757,.872,.893),navy=ink(.018,.075,.097);
    auto faint=ink(.91,.993,1,.17),clear=ink(.011,.082,.107,0);
    float c=w*.5f;
    m.targets.clear();m.hover=-1;
    if(g.title&&m.panel==Panel::Gear){
        float x=48,y=h*.5f-313;
        fade(NSMakeRect(0,0,w*.69f,h),ink(.01,.054,.084,.7),clear,0);
        pill(x,y,529,626,30,ink(.014,.064,.091,.93));
        strokeBox(x,y,529,626,30,faint);
        sunWave(x+32,y+33,30,gold);
        word(@"Снаряжение",x+79,y+27,30,white,NSFontWeightBold);
        word(@"КОСТЮМ",x+34,y+96,13,sub,NSFontWeightBold,0,1.6f);
        word(@"←   →",x+497,y+93,16,sub,NSFontWeightSemibold,1);
        for(int k=0;k<6;k++){
            float xx=x+32+(k%2)*237,yy=y+123+58*(k/2);
            bool on=k==g.a.suitID,hot=m.target(xx,yy,227,49,Action::Suit,k);
            auto outfit=style(k);
            pill(xx,yy,227,49,13,on?white:ink(.087,.174,.198,hot?1:.79));
            V shade=rgb(outfit.torso),trim=rgb(outfit.trim);
            pill(xx+13,yy+12,25,25,13,ink(shade.x,shade.y,shade.z));
            pill(xx+27,yy+25,13,13,7,ink(trim.x,trim.y,trim.z));
            word([NSString stringWithUTF8String:outfit.name],xx+53,yy+14,16,on?navy:white,NSFontWeightSemibold);
            if(hot)strokeBox(xx,yy,227,49,13,gold,2);
        }
        word(@"ДОСКА",x+34,y+314,13,sub,NSFontWeightBold,0,1.6f);
        word(@"↑   ↓",x+497,y+311,16,sub,NSFontWeightSemibold,1);
        for(int k=0;k<4;k++){
            float xx=x+32+(k%2)*237,yy=y+341+65*(k/2);
            bool on=k==g.a.deckID,hot=m.target(xx,yy,227,56,Action::Board,k);
            auto board=boardSpec(k);
            pill(xx,yy,227,56,13,on?white:ink(.087,.174,.198,hot?1:.79));
            unsigned colors[]={0xff6844,0x24d4b8,0xd99047,0x785bbc};
            V v=rgb(colors[k]);
            float len=board.length*14;
            pill(xx+21,yy+28-len*.5,board.beam*24,len,board.beam*12,ink(v.x,v.y,v.z));
            pill(xx+21,yy+21,board.beam*24,3,0,k==0?navy:white);
            word([NSString stringWithUTF8String:board.name],xx+52,yy+17,16,on?navy:white);
            word([NSString stringWithFormat:@"%.2f м",board.length],xx+212,yy+19,14,on?navy:sub,NSFontWeightMedium,1);
            if(hot)strokeBox(xx,yy,227,56,13,gold,2);
        }
        NSString *info[]={@"Универсальная доска для дуг и вылетов.",@"Короткие повороты и быстрые вращения.",@"Больше устойчивости и плавные длинные дуги.",@"Узкий нос и высокая скорость на большой волне."};
        word(info[g.a.deckID],x+34,y+485,16,sub,NSFontWeightRegular);
        button(m,Action::Back,@"Готово",x+32,y+536,464,58,true);
        button(m,Action::Rotate,@"C    Сменить ракурс",w-296,40,236,48);
        return;
    }
    if(g.title&&m.panel==Panel::Main){
        fade(NSMakeRect(0,0,w*.71f,h),ink(.008,.04,.067,.91),clear,0);
        fade(NSMakeRect(0,h-224,w,224),clear,ink(.004,.045,.073,.77),90);
        sunWave(61,42,34,gold);
        word(@"Бухта на закате",111,47,19,white,NSFontWeightSemibold);
        float y=(h-720)*.48f+124;
        word(@"SWELL",48,y-15,154,white,NSFontWeightBlack,0,-3.0,true);
        auto profile=Sea::shape(m.selection);
        word([NSString stringWithUTF8String:profile.name],62,y+170,44,white,NSFontWeightBold,0,-1);
        NSString *descriptions[]={@"Длинный склон и плавный вход в трубу",@"Быстрая стенка для резких поворотов",@"Самая высокая волна и длинный свод",@"Пологая волна для первых манёвров",@"Крутой склон с короткими трубами"};
        word(descriptions[m.selection],65,y+231,19,sub,NSFontWeightMedium);
        button(m,Action::Start,@"Выйти на воду",64,y+283,252,62,true);
        button(m,Action::Gear,@"Снаряжение",w-564,36,155,46);
        button(m,Action::Guide,@"Управление",w-399,36,142,46);
        button(m,Action::Options,@"Настройки",w-247,36,130,46);
        bool mute=m.target(w-107,36,46,46,Action::Sound);
        pill(w-107,36,46,46,23,ink(.021,.071,.091,mute?.96:.77));
        strokeBox(w-106.5f,36.5f,45,45,22.5f,mute?gold:faint,mute?2:1);
        soundMark(w-84,59,!g.muted,white);
        word(@"СТАРТОВАЯ ВОЛНА",63,h-183,13,white,NSFontWeightHeavy,0,1.9f);
        word(@"←   →    Выбрать волну",w-62,h-184,15,white,NSFontWeightMedium,1);
        float gap=11,ww=(w-124-4*gap)/5;
        for(int k=0;k<5;k++){
            float x=62+k*(ww+gap),top=h-149;
            bool selected=m.selection==k;
            bool hot=m.target(x,top,ww,101,Action::Select,k);
            auto info=Sea::shape(k);
            pill(x,top,ww,101,20,selected?white:ink(.016,.09,.121,hot?.94:.77));
            strokeBox(x+.5f,top+.5f,ww-1,100,20,hot?gold:faint,hot?2:1);
            word([NSString stringWithFormat:@"%02d",k+1],x+19,top+15,13,selected?ink(.095,.38,.38):gold,NSFontWeightBold,0,1.5);
            word([NSString stringWithUTF8String:info.name],x+18,top+37,23,selected?navy:white,NSFontWeightBold);
            word([NSString stringWithFormat:@"%.0f–%.0f м",info.amplitude*4.25f,(info.amplitude+info.boost)*4.25f],x+19,top+69,15,selected?ink(.16,.33,.36):sub);
            waveLine(x+ww-88,top+69,k,71,selected?ink(.028,.48,.5):ink(.64,.898,.92),selected?g.clock:0);
        }
        if(g.a.suitID||g.a.deckID){
            word([NSString stringWithFormat:@"%s   ·   %s",style(g.a.suitID).name,boardSpec(g.a.deckID).name],338,y+305,17,white,NSFontWeightSemibold);
        }else if(g.best>0)word([NSString stringWithFormat:@"Рекорд  %.0f м",g.best],338,y+303,16,white,NSFontWeightSemibold);
        return;
    }
    pill(0,0,w,h,0,ink(.012,.044,.058,.48));
    bool controls=m.panel==Panel::Guide;
    float width=controls?790:608,height=controls?594:m.panel==Panel::Options?574:508;
    float x=c-width*.5f,y=(h-height)*.5f;
    pill(x,y,width,height,31,ink(.017,.079,.102,.946));
    strokeBox(x+.5f,y+.5f,width-1,height-1,31,faint);
    sunWave(x+38,y+34,28,gold);
    word(controls?@"Управление":m.panel==Panel::Options?@"Настройки":@"Пауза",x+84,y+27,30,white,NSFontWeightBold);
    if(controls){
        NSArray *keys=@[@"W",@"S",@"A   D",@"Пробел",@"X",@"G   B",@"E",@"C   Q",@"H   M   F",@"Esc   R"];
        NSArray *defs=@[@"Грести, всплыть или подплыть к доске",@"Пропустить волну лёжа или перенести вес на хвост",@"Поворот к гребню и к берегу",@"Залезть на доску или встать. В стойке присесть и отпустить для эйра",@"Ненадолго сорвать хвост в повороте у гребня",@"В воздухе захватить доску у передней ноги или за хвост",@"Выйти за гребень с открытого участка",@"Сменить ракурс или оглянуться",@"Скрыть приборы, выключить звук, открыть на весь экран",@"Пауза или перезапуск сессии"];
        for(int i=0;i<10;i++){
            float yy=y+92+i*41;
            pill(x+36,yy+1,104,30,9,ink(.12,.222,.236));
            word(keys[i],x+88,yy+6,15,gold,NSFontWeightBold,.5);
            word(defs[i],x+163,yy+6,16,white,NSFontWeightMedium);
        }
        button(m,Action::Back,@"Назад",c-86,y+519,172,46);
    }else if(m.panel==Panel::Options){
        NSString *labels[]={@"Камера",@"Громкость прибоя",@"Помощь в поворотах",@"Игровые приборы",@"Подсказки",@"Графика"};
        Action actions[]={Action::Camera,Action::Volume,Action::Assist,Action::Display,Action::Hints,Action::Quality};
        NSArray *camera=@[@"За спиной",@"От первого лица",@"Общий план"];
        NSArray *quality=@[@"Авто",@"Плавность",@"Детальность"];
        for(int i=0;i<6;i++){
            float yy=y+87+65*i;
            bool hot=m.target(x+26,yy,width-52,57,actions[i]);
            if(hot)pill(x+26,yy,width-52,57,14,ink(.104,.218,.237));
            word(labels[i],x+43,yy+17,18,white,NSFontWeightMedium);
            float right=x+width-49;
            if(i==0||i==5){
                word(@"‹",right-193,yy+8,29,gold);
                word(i?quality[m.quality]:camera[g.camera],right-92,yy+18,17,sub,NSFontWeightSemibold,.5);
                word(@"›",right,yy+8,29,gold,NSFontWeightSemibold,1);
            }else if(i==1){
                word(@"−",right-195,yy+14,21,gold);
                for(int j=0;j<10;j++)pill(right-165+14*j,yy+23,10,12,3,(!g.muted&&j<m.level)?gold:faint);
                word(@"+",right,yy+14,21,gold,NSFontWeightBold,1);
            }else{
                bool on=i==2?g.a.assist:i==3?g.hud:m.hints;
                pill(right-50,yy+15,50,27,14,on?gold:ink(.2,.3,.34));
                pill(right-(on?24:47),yy+18,21,21,11,on?navy:white);
            }
            if(!hot)pill(x+42,yy+59,width-84,1,0,faint);
        }
        button(m,Action::Back,@"Готово",c-90,y+494,180,48);
    }else{
        NSString *stats[]={@"Дистанция",@"Очки",@"Лучший проезд"};
        float stat[]={g.a.total,float(g.a.points),g.best};
        for(int i=0;i<3;i++){
            float sx=x+40+i*179;
            word(stats[i],sx,y+100,15,sub,NSFontWeightMedium);
            word([NSString stringWithFormat:i==1?@"%.0f":@"%.0f м",stat[i]],sx,y+125,29,white,NSFontWeightBold);
        }
        pill(x+38,y+186,width-76,1,0,faint);
        button(m,Action::Start,@"Продолжить",x+39,y+217,width-78,60,true);
        button(m,Action::Options,@"Настройки",x+39,y+292,259,51);
        button(m,Action::Guide,@"Управление",c+6,y+292,259,51);
        button(m,Action::Retry,@"Начать заново",x+39,y+357,width-78,51);
        button(m,Action::Home,@"Выбор волны",x+39,y+421,width-78,51);
    }
}
static void overlay(Game& g,NSSize bounds){
    auto &a=g.a;
    [NSGraphicsContext saveGraphicsState];
    float scale=std::min(bounds.width/1280.,bounds.height/720.);
    NSAffineTransform *t=[NSAffineTransform transform];[t scaleBy:scale];[t concat];
    float w=bounds.width/scale,h=bounds.height/scale,c=w*.5f;
    auto white=ink(1,.992,.95),sub=ink(.88,.955,.985,.91),gold=ink(1,.775,.375),dark=ink(.026,.078,.099,.81);
    if(g.showing()){
        menuScreen(g,w,h);
    }else if(a.crash){
        NSString *action=@"";
        if(a.recovery==Submerged)action=@"Удерживай W, чтобы всплыть";
        if(a.recovery==Swimming)action=a.boardGap<.68f?@"Пробел    Забраться на доску":@"Удерживай W, чтобы подплыть к доске";
        if(a.recovery==Climbing)action=@"Возвращение на доску";
        if(a.crash>.3f){
            pill(c-215,32,430,68,23,dark);
            word([NSString stringWithUTF8String:a.reason],c,42,19,white,NSFontWeightBold,.5);
            word([NSString stringWithFormat:@"%.0f м за волну    ·    %.0f м за сессию",a.distance,a.total],c,70,15,sub,NSFontWeightSemibold,.5);
        }
        if(action.length){
            pill(c-210,h-101,420,58,24,dark);
            word(action,c,h-86,18,gold,NSFontWeightBold,.5);
            float progress=a.recovery==Submerged?1-a.submersion:a.recovery==Swimming?sat((1.48f-a.boardGap)/.94f):a.climb;
            pill(c-160,h-57,320*progress,3,1,gold);
        }
    }else if(g.hud||g.menu.hints){
        if(g.hud){
            fade(NSMakeRect(0,0,w,134),ink(.01,.033,.059,.61),ink(.01,.033,.059,0),90);
            word([NSString stringWithFormat:@"%02d",int(a.speed*3.6+.5)],32,16,43,white,NSFontWeightBlack,0,-1.2f,true);
            word(@"км/ч",98,40,15,white);
            for(int j=0;j<20;j++){
                float amount=sat(a.speed*1.48f-j);
                pill(35+j*6,75,4,6,1,amount>0?gold:ink(.9,.978,1,.28));
            }
            pill(176,31,1,43,.5,ink(1,1,1,.44));
            word(@"НА ВОЛНЕ",199,30,11,sub,NSFontWeightHeavy,0,1.3);
            word([NSString stringWithFormat:@"%.0f м",a.distance],198,46,22,white,NSFontWeightBold);
            if(a.points){
                word(@"ОЧКИ",w-36,27,12,gold,NSFontWeightBold,1,1.5);
                word([NSString stringWithFormat:@"%d",a.points],w-35,40,30,white,NSFontWeightBlack,1,-.6,true);
            }
            if(a.phase<=Catch){
                auto next=Sea::shape(a.sea.index+int(a.skip));
                NSString *wave=[NSString stringWithUTF8String:next.name];
                NSString *title=[NSString stringWithFormat:@"%@   ·   %.0f–%.0f м",wave,next.amplitude*4.25f,(next.amplitude+next.boost)*4.25f];
                NSString *desc=[NSString stringWithFormat:@"%@    /    %02d",a.skip?@"СЛЕДУЮЩАЯ":@"ВОЛНА",a.sea.index+1+int(a.skip)];
                word(desc,c,25,12,gold,NSFontWeightBold,.5,1.5);
                word(title,c,44,21,white,NSFontWeightBold,.5);
            }else if(a.show>.01f||a.air||a.tube>.03f){
                NSString *move=a.air?(a.grabbed?(a.tailCaught?@"Тейл-грэб":@"Инди-грэб"):@"Эйр"):a.tube>.03f?[NSString stringWithFormat:@"В трубе    %.1f с",a.tube]:[NSString stringWithUTF8String:a.move];
                pill(c-113,28,226,45,23,dark);
                strokeBox(c-113,28,226,45,23,ink(.84,.99,1,.23));
                word(move,c,38,19,gold,NSFontWeightBold,.5);
                if(a.tube>.03f){
                    float seg=a.sea.segment(a.x);
                    pill(c-84,79,168,3,1.5,ink(.97,1,1,.35));
                    pill(c-84,79,168*sat((seg-76)/62),3,1.5,gold);
                }
            }
        }
        NSString *hint=nil;
        if(a.phase==Paddle)hint=a.skip?@"Волна проходит    ·    Q оглянуться":@"W грести     ·     S пропустить     ·     Q оглянуться";
        if(a.phase==Catch)hint=@"Волна подхватила!    Пробел — встать";
        if(a.phase==Surf&&a.distance<32)hint=@"A к гребню     ·     D к берегу     ·     Esc  пауза";
        if(a.phase==Surf&&a.distance>=32&&a.distance<56&&a.show<=0)hint=@"Зажми пробел и отпусти на подъёме для эйра";
        if(a.phase==Surf&&a.normalized()<1.95f)hint=@"D    Вернись вниз по склону";
        if(a.phase==Surf&&a.normalized()>6.7f)hint=@"A    Поверни к гребню";
        if(a.phase==Surf&&a.distance>56&&a.distance<72&&a.inside<.3f)hint=@"X в повороте у гребня    ·    Отпусти для снэпа";
        if(a.phase==Surf&&a.inside>.48f&&a.tube==0&&a.show<=0)hint=@"Присядь и держись середины волны";
        if(a.kick)hint=@"Кик-аут    ·    Выход за гребень";
        if(a.skip&&a.show>0)hint=@"Кик-аут    ·    Ждём новую волну";
        if(a.air)hint=@"G / B   Грэб     ·     A / D   Вращение";
        if(hint&&g.menu.hints){
            bool now=a.phase==Catch;
            pill(c-240,h-90,480,51,25,now?gold:dark);
            strokeBox(c-240,h-90,480,51,25,ink(.88,.96,1,.23));
            word(hint,c,h-76,18,now?dark:white,NSFontWeightBold,.5);
        }
        if(g.menu.hints&&a.phase<=Catch){
            pill(c-138,h-29,276,4,2,ink(1,1,1,.28));
            pill(c-138,h-29,276*(a.skip?sat((24.f-a.z)/48.f):sat((24.f-a.line())/(24.f-6.4f*a.sea.wave.width))),4,2,gold);
        }
    }
    [NSGraphicsContext restoreGraphicsState];
}
