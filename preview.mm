#include "Overlay.hpp"
#include "tests/session.hpp"
int main(){@autoreleasepool{
    [NSApplication sharedApplication];
    auto gpu=MTLCreateSystemDefaultDevice();
    if(!gpu)return 3;
    Engine e(gpu);auto& g=e.g;
    int w=1280,h=720;
    auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget;d.storageMode=MTLStorageModeShared;
    auto target=[gpu newTextureWithDescriptor:d];
    int frame=0;g.reset();
    float times[]={.2f,3.8f,5.f,9.7f,11.6f,13.8f,14.2f,14.52f,15.85f,17.4f,19.5f,20.52f,21.21f,21.94f,22.37f,22.75f,23.14f,23.66f,24.45f,26.8f,28.17f,32.2f,35.f,36.4f,37.3f,38.5f,39.6f,41.8f,43.3f,44.9f,46.6f,47.5f};
    for(int k=0;k<50;k++){
        if(k<32){
        while(frame<int(times[k]*120)){g.tick(sessionInput(g.a));frame++;}
        g.camera=k==21?2:k==27?1:0;
        }else if(k==32)g.act(Action::Back);
        else if(k==33)g.act(Action::Options);
        else if(k==34)g.act(Action::Guide);
        else if(k>=35&&k<=39){
            g.act(Action::Home);g.choose(k-35);
            for(int j=0;j<176;j++)g.tick({});
        }else if(k==40)g.act(Action::Options);
        else if(k==41)g.act(Action::Guide);
        else{
            g.act(Action::Home);g.choose(0);g.act(Action::Gear);
            g.a.suitID=(k-42)%6;g.a.deckID=(k-42)%4;g.menu.focus=g.a.suitID;
            if(k==48){g.menu.angle=2;g.a.suitID=4;}
            if(k==49){g.menu.angle=3;g.a.suitID=3;}
            for(int j=0;j<154;j++)g.tick({});
        }
        g.snap=true;
        e.render(target,nil,1);
        fprintf(stderr,"%d %.2fms\n",k,e.gpuMillis.load());
        NSBitmapImageRep *im=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w*4 bitsPerPixel:32];
        auto p=im.bitmapData;
        [target getBytes:p bytesPerRow:w*4 fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];for(int i=0;i<w*h*4;i+=4){std::swap(p[i],p[i+2]);p[i+3]=255;}
        [NSGraphicsContext saveGraphicsState];
        NSGraphicsContext *bitmap=[NSGraphicsContext graphicsContextWithBitmapImageRep:im];NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithCGContext:bitmap.CGContext flipped:YES];
        NSAffineTransform *flip=[NSAffineTransform transform];[flip translateXBy:0 yBy:h];[flip scaleXBy:1 yBy:-1];[flip concat];
        overlay(g,NSMakeSize(w,h));[NSGraphicsContext restoreGraphicsState];
        [[im representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@"/tmp/swell%d.png",k] atomically:YES];
    }
}}
