#import "Overlay.hpp"
#import "Sound.hpp"
#import <QuartzCore/QuartzCore.h>
#import <GameController/GameController.h>
@interface Hud : NSView
@property Game *game;
@end
@implementation Hud
-(BOOL)isFlipped{return YES;}
-(NSView*)hitTest:(NSPoint)p{return nil;}
-(void)drawRect:(NSRect)dirty{
    [[NSColor clearColor]set];NSRectFillUsingOperation(dirty,NSCompositingOperationCopy);
    overlay(*_game,self.bounds.size);
}
@end
@interface SurfView : MTKView<MTKViewDelegate>{
    Engine *eng;
    Sound *sound;
    Hud *hud;
    double last,accum,averageGPU;
    int cap;
    bool keys[256],startDown,gamepadPause,padBack;
    int lastDirection;
}
-(void)leave;
@end
@implementation SurfView
-(instancetype)initWithFrame:(NSRect)frame device:(id<MTLDevice>)device{
    self=[super initWithFrame:frame device:device];
    if(self){
        eng=new Engine(device);sound=new Sound;
        NSUserDefaults *settings=NSUserDefaults.standardUserDefaults;
        [settings registerDefaults:@{@"volume":@7,@"assist":@YES,@"instruments":@YES,@"hints":@YES}];
        auto &g=eng->g;
        g.a.suitID=std::clamp(int([settings integerForKey:@"suit"]),0,5);
        g.a.deckID=std::clamp(int([settings integerForKey:@"deck"]),0,3);
        g.camera=std::clamp(int([settings integerForKey:@"camera"]),0,2);
        g.menu.level=std::clamp(int([settings integerForKey:@"volume"]),0,10);
        g.menu.quality=std::clamp(int([settings integerForKey:@"quality"]),0,2);
        g.a.assist=[settings boolForKey:@"assist"];
        g.hud=[settings boolForKey:@"instruments"];
        g.menu.hints=[settings boolForKey:@"hints"];
        eng->g.best=[[NSUserDefaults standardUserDefaults]floatForKey:@"longestRide"];
        eng->g.muted=[[NSUserDefaults standardUserDefaults]boolForKey:@"silent"];
        hud=[[Hud alloc]initWithFrame:self.bounds];hud.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
        hud.game=&eng->g;hud.wantsLayer=YES;[self addSubview:hud];
        cap=1600;self.preferredFramesPerSecond=60;self.autoResizeDrawable=NO;self.delegate=self;
        sound->start();last=CACurrentMediaTime();
    }return self;
}
-(BOOL)acceptsFirstResponder{return YES;}
-(void)leave{
    if(!eng)return;
    auto &g=eng->g;
    if(!g.title&&!g.paused)g.act(Action::Back);
    NSUserDefaults *settings=NSUserDefaults.standardUserDefaults;
    [settings setInteger:g.a.suitID forKey:@"suit"];
    [settings setInteger:g.a.deckID forKey:@"deck"];
    [settings setInteger:g.camera forKey:@"camera"];
    [settings setInteger:g.menu.level forKey:@"volume"];
    [settings setInteger:g.menu.quality forKey:@"quality"];
    [settings setBool:g.a.assist forKey:@"assist"];
    [settings setBool:g.hud forKey:@"instruments"];
    [settings setBool:g.menu.hints forKey:@"hints"];
    memset(keys,0,sizeof(keys));
    sound->volume=0;
    [[NSUserDefaults standardUserDefaults]setFloat:g.best forKey:@"longestRide"];
    [[NSUserDefaults standardUserDefaults]setBool:g.muted forKey:@"silent"];
}
-(void)mouseMoved:(NSEvent*)e{
    if(!eng||!eng->g.showing())return;
    NSPoint pos=[hud convertPoint:e.locationInWindow fromView:nil];
    float scale=std::min(hud.bounds.size.width/1280.,hud.bounds.size.height/720.);
    eng->g.menu.point(pos.x/scale,pos.y/scale);
    if(eng->g.menu.hover>=0)[NSCursor.pointingHandCursor set];else [NSCursor.arrowCursor set];
    hud.needsDisplay=YES;
}
-(void)mouseDown:(NSEvent*)e{
    auto& g=eng->g;
    if(!g.showing())return;
    [self mouseMoved:e];
    g.click(g.menu.pointerX,g.menu.pointerY);
    if(!g.showing())[NSCursor.arrowCursor set];
    hud.needsDisplay=YES;
}
-(void)keyDown:(NSEvent*)e{
    int key=e.keyCode;if(key>=256||e.isARepeat)return;
    auto& g=eng->g;
    if(g.navigate(key)){hud.needsDisplay=YES;[NSCursor.arrowCursor set];return;}
    keys[key]=true;
    if(key==15){g.reset();g.a.held=keys[49];return;}
    if(key==8)g.act(Action::Camera);
    if(key==4)g.act(Action::Display);
    if(key==46)g.act(Action::Sound);
    if(key==17)g.act(Action::Assist);
    if(key==3)[self.window toggleFullScreen:nil];
}
-(void)keyUp:(NSEvent*)e{if(e.keyCode<256)keys[e.keyCode]=false;}
-(void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)size{}
-(void)drawInMTKView:(MTKView*)v{
    auto &g=eng->g;
    double now=CACurrentMediaTime(),delta=std::clamp(now-last,.0001,.075);last=now;
    if(!self.window.isKeyWindow){sound->volume=0;return;}
    double ms=eng->gpuMillis.load();
    if(ms>0)averageGPU+=.083*(ms-averageGPU);
    if(eng->frame>85&&eng->frame%120==0){
        if(averageGPU>17.)cap=std::max(1152,cap-160);
        else if(averageGPU<10.5)cap=std::min(1920,cap+160);
    }
    int renderWidth=g.menu.quality==0?cap:g.menu.quality==1?1152:1920;
    CGFloat ratio=std::min(self.window.backingScaleFactor,renderWidth/std::max(1.,self.bounds.size.width));
    CGSize res=CGSizeMake(round(self.bounds.size.width*ratio),round(self.bounds.size.height*ratio));
    if(!CGSizeEqualToSize(self.drawableSize,res))self.drawableSize=res;
    auto drawable=self.currentDrawable;if(!drawable)return;
    auto pad=GCController.controllers.firstObject.extendedGamepad;
    bool start=pad.buttonA.isPressed;
    if(g.showing()){
        int dir=pad.dpad.up.isPressed?126:pad.dpad.down.isPressed?125:pad.dpad.left.isPressed?123:pad.dpad.right.isPressed?124:0;
        if(dir&&dir!=lastDirection)g.navigate(dir);
        lastDirection=dir;
        if(pad.buttonB.isPressed&&!padBack)g.navigate(53);
        if(start&&!startDown){g.navigate(36);g.a.held=true;}
    }
    padBack=pad.buttonB.isPressed;
    startDown=start;
    if(pad.buttonMenu.isPressed&&!gamepadPause&&!g.title)g.navigate(53);
    gamepadPause=pad.buttonMenu.isPressed;
    float turn=(keys[2]||keys[124])-(keys[0]||keys[123])+pad.leftThumbstick.xAxis.value;
    float wt=(keys[13]||keys[126])-(keys[1]||keys[125])+pad.leftThumbstick.yAxis.value+pad.rightTrigger.value-pad.leftTrigger.value;
    accum+=delta;
    while(accum>=step){
        g.tick({std::clamp(turn,-1.f,1.f),std::clamp(wt,-1.f,1.f),bool(keys[49]||start),bool(keys[5]||pad.buttonX.isPressed),bool(keys[7]||pad.buttonB.isPressed),bool(keys[11]||pad.buttonY.isPressed),bool(keys[14]||pad.rightShoulder.isPressed)});
        accum-=step;
    }
    sound->sync(g);
    eng->render(drawable.texture,drawable,g.paused?0:delta,keys[12]||pad.leftShoulder.isPressed);
    if(eng->frame%2==0)hud.needsDisplay=YES;
}
@end
@interface App : NSObject<NSApplicationDelegate,NSWindowDelegate>
@property(strong) NSWindow *window;
@property(strong) SurfView *game;
@end
@implementation App
-(void)applicationDidFinishLaunching:(NSNotification*)n{
    auto gpu=MTLCreateSystemDefaultDevice();
    if(!gpu){NSLog(@"Не найден Metal");[NSApp terminate:nil];return;}
    NSMenu *bar=[NSMenu new];auto item=[bar addItemWithTitle:@"Swell" action:nil keyEquivalent:@""];
    NSMenu *menu=[NSMenu new];[menu addItemWithTitle:@"Выйти из Swell" action:@selector(terminate:) keyEquivalent:@"q"];item.submenu=menu;NSApp.mainMenu=bar;
    NSSize screen=NSScreen.mainScreen.visibleFrame.size;
    float width=std::min(1440.,std::min(screen.width*.94,screen.height*1.52));
    auto frame=NSMakeRect(0,0,width,width*9/16);
    self.window=[[NSWindow alloc]initWithContentRect:frame styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskResizable|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    self.window.title=@"Swell  —  Бухта на закате  •  0.4";
    self.window.minSize=NSMakeSize(800,490);self.window.delegate=self;
    self.window.releasedWhenClosed=NO;self.window.acceptsMouseMovedEvents=YES;
    self.game=[[SurfView alloc]initWithFrame:frame device:gpu];
    self.window.contentView=self.game;[self.window center];[self.window makeKeyAndOrderFront:nil];
    [self.window makeFirstResponder:self.game];[NSApp activateIgnoringOtherApps:YES];
}
-(void)windowDidResignKey:(NSNotification*)n{[self.game leave];}
-(void)applicationWillTerminate:(NSNotification*)n{[self.game leave];}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
@end
int main(int argc,char **argv){@autoreleasepool{
    [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    App* delegate=[App new];NSApp.delegate=delegate;[NSApp run];(void)delegate;
}return 0;}
