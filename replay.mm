#include "Overlay.hpp"
#include "Sound.hpp"
#include "tests/session.hpp"
#include <chrono>
int main(int argc,char **argv){@autoreleasepool{
    [NSApplication sharedApplication];
    auto gpu=MTLCreateSystemDefaultDevice();
    if(!gpu)return 3;
    auto engine=std::make_unique<Engine>(gpu);
    auto& e=*engine;auto& g=e.g;
    Sound sound;
    sound.ch[1].rng=62877;
    int w=1280,h=720;
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModeShared;
    auto target=[gpu newTextureWithDescriptor:d];
    FILE* audio=fopen("/tmp/swell-surf.f32","wb");
    auto start=std::chrono::steady_clock::now();
    NSBitmapImageRep *im=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w*4 bitsPerPixel:32];
    auto p=im.bitmapData;
    int frame=0;
    for(int k=-255;k<1485;k++){@autoreleasepool{
        if(k==-207)g.act(Action::Gear);
        if(k==-196){g.act(Action::Suit,1);g.act(Action::Board,1);g.menu.focus=1;}
        if(k==-166){g.act(Action::Suit,2);g.act(Action::Board,2);g.menu.focus=3;}
        if(k==-124){g.act(Action::Suit,1);g.act(Action::Board,-1);g.menu.focus=4;}
        if(k==-88){g.act(Action::Suit,1);g.act(Action::Board,-2);g.menu.focus=5;}
        if(k==-49){g.act(Action::Suit,1);g.act(Action::Back);}
        if(!k)g.reset();
        if(k==910){g.camera=2;g.snap=true;}
        if(k==1040){g.camera=0;g.snap=true;}
        if(k==1220){g.camera=1;g.snap=true;}
        if(k==1305){g.camera=0;g.snap=true;}
        for(int n=0;n<4;n++){
            g.tick(sessionInput(g.a));
            sound.sync(g);
            float samples[800];
            for(int j=0;j<800;j++){
                float edge=sound.edge.load()*(1+(j%2?sound.pan.load():-sound.pan.load()));
                samples[j]=sound.ch[j%2].next(sound.wash,edge,sound.under,sound.volume,1);
            }
            fwrite(samples,4,800,audio);
        }
        e.render(target,nil,1/30.f);
        [target getBytes:p bytesPerRow:w*4 fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
        for(int i=0;i<w*h*4;i+=4){std::swap(p[i],p[i+2]);p[i+3]=255;}
        [NSGraphicsContext saveGraphicsState];
        NSGraphicsContext *bitmap=[NSGraphicsContext graphicsContextWithBitmapImageRep:im];
        NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithCGContext:bitmap.CGContext flipped:YES];
        NSAffineTransform *flip=[NSAffineTransform transform];[flip translateXBy:0 yBy:h];[flip scaleXBy:1 yBy:-1];[flip concat];
        overlay(g,NSMakeSize(w,h));[NSGraphicsContext restoreGraphicsState];
        if(fwrite(p,1,w*h*4,stdout)!=size_t(w*h*4))return 4;
        if(++frame%90==0)fprintf(stderr,"%d %.1f s, x %.1f, %d очк. %s %s\n",frame,std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count(),g.a.x,g.a.points,g.a.move,g.a.reason);
    }}
    fclose(audio);
    return g.a.crash?1:0;
}}
