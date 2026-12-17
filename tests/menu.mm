#include "../Overlay.hpp"
#include <cassert>
#include <cstdio>

int main(){@autoreleasepool{
    [NSApplication sharedApplication];
    auto session=std::make_unique<Game>();
    Game &g=*session;
    NSBitmapImageRep *im=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:1280 pixelsHigh:720 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:5120 bitsPerPixel:32];
    auto bitmap=[NSGraphicsContext graphicsContextWithBitmapImageRep:im];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithCGContext:bitmap.CGContext flipped:YES];
    auto paint=[&](){overlay(g,NSMakeSize(1280,720));};
    for(int deck=0;deck<4;deck++)for(int k=0;k<5;k++){
        g.act(Action::Home);paint();
        g.click(800,63);paint();assert(g.menu.panel==Panel::Gear);
        int suit=(deck*5+k)%6;
        g.click(148+237*(suit%2),190+58*(suit/2));paint();
        g.click(148+237*(deck%2),411+65*(deck/2));paint();
        g.click(1100,65);paint();assert(g.menu.angle==1);
        g.click(260,604);paint();assert(g.menu.panel==Panel::Main);
        g.click(134+233*k,614);paint();
        assert(g.title && g.menu.selection==k);
        g.click(200,443);assert(!g.title&&g.a.sea.index==k);
        assert(g.a.suitID==suit&&g.a.deckID==deck);
        for(int i=0;i<120*12;i++){
            g.tick({0.f,g.a.phase<=Catch?1.f:0.f,g.a.phase==Catch&&g.a.ready>.35f});
        }
        printf("%d %s, %.1f m %s\n",k,g.a.sea.wave.name,g.a.distance,g.a.reason);
        assert(g.a.phase==Surf&&!g.a.crash&&g.a.distance>17);
        float start=g.a.sea.t;
        g.navigate(53);paint();g.tick({});
        assert(g.paused&&start==g.a.sea.t);
        g.click(488,421);paint();assert(g.menu.panel==Panel::Options);
        g.navigate(124);assert(g.camera==1);g.navigate(123);assert(g.camera==0);
        g.navigate(53);paint();g.navigate(36);assert(!g.paused);
    }
    g.act(Action::Home);paint();
    g.navigate(34);paint();assert(g.menu.panel==Panel::Gear);
    int prior=g.a.suitID;g.navigate(124);paint();assert(g.a.suitID==(prior+1)%6);
    g.navigate(125);paint();assert(g.a.deckID==0);g.navigate(36);paint();
    g.click(958,61);paint();assert(g.menu.panel==Panel::Guide);
    g.click(640,610);paint();assert(g.menu.panel==Panel::Main);
    g.click(1090,61);paint();
    assert(g.menu.panel==Panel::Options);
    g.click(700,253);assert(g.menu.level==6);
    g.click(884,254);assert(g.menu.level==7);
    g.click(878,317);assert(!g.a.assist);
    g.click(873,380);assert(!g.hud);
    g.click(876,447);assert(!g.menu.hints);
    g.click(881,514);assert(g.menu.quality==1);
    g.click(636,590);paint();assert(g.menu.panel==Panel::Main);
    g.navigate(124);paint();g.navigate(36);assert(!g.title&&g.a.sea.index==0);
    puts("Menu and settings passed.");
}}
