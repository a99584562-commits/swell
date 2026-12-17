#pragma once
#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>
#include "Effects.hpp"
#include "Ripple.hpp"
#include "Menu.hpp"
#include <atomic>
struct Mesh{
    id<MTLBuffer> data=nil,indices=nil;
    int count=0;
    void upload(id<MTLDevice> device,Batch &b){
        auto put=[&](id<MTLBuffer> __strong &dest,const void* bytes,size_t size){
            if(!size)return;
            if(!dest||dest.length<size)dest=[device newBufferWithLength:size*1.25 options:MTLResourceStorageModeShared];
            memcpy(dest.contents,bytes,size);
        };
        put(data,b.verts.data(),b.verts.size()*sizeof(Vertex));put(indices,b.idx.data(),b.idx.size()*sizeof(unsigned));
        count=int(b.idx.size());
    }
    void render(id<MTLRenderCommandEncoder> enc,id<MTLRenderPipelineState> pipe){
        if(!count)return;
        [enc setRenderPipelineState:pipe];[enc setVertexBuffer:data offset:0 atIndex:0];
        [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count indexType:MTLIndexTypeUInt32 indexBuffer:indices indexBufferOffset:0];
    }
};
struct Game{
    Ride a;Rider body;Effects fx;Ripple ripple;
    bool title=true,paused=false,hud=true,muted=false;
    int camera=0;
    float best=0,clock=0,freeLook=0,camY=0,camTilt=0,camYaw=0,camRoll=0;
    bool snap=true;
    Menu menu;
    bool showing()const{return title||paused;}
    void reset(){
        a.reset();a.sea.index=menu.selection;a.sea.wave=Sea::shape(menu.selection);
        // Keep enough room to paddle on the broader wave profiles.
        a.z=18.5f+5.25f*smooth(1.f,1.52f,a.sea.wave.width);
        a.y=a.sea.height(a.x,a.z);
        paused=false;title=false;snap=true;fx=Effects();ripple=Ripple();
        menu.change(Panel::Main);
    }
    void choose(int index){
        menu.selection=(index+5)%5;a.sea.origin=0;
        if(title){
            a.sea.index=menu.selection;a.sea.wave=Sea::shape(menu.selection);
            clock=0;fx=Effects();ripple=Ripple();snap=true;
        }
    }
    void act(Action action,int value=1){
        switch(action){
            case Action::Start:
                if(title)reset();else {paused=false;menu.change(Panel::Main);}
                break;
            case Action::Waves:choose(menu.selection+value);break;
            case Action::Select:choose(value);menu.focus=0;menu.byMouse=false;break;
            case Action::Gear:menu.change(Panel::Gear);menu.focus=a.suitID;menu.angle=0;choose(menu.selection);break;
            case Action::Suit:a.suitID=(a.suitID+value+6)%6;break;
            case Action::Board:a.deckID=(a.deckID+value+4)%4;break;
            case Action::Rotate:menu.angle=(menu.angle+value+4)%4;snap=true;break;
            case Action::Options:menu.change(Panel::Options);break;
            case Action::Guide:menu.change(Panel::Guide);break;
            case Action::Home:reset();title=true;choose(menu.selection);break;
            case Action::Retry:reset();break;
            case Action::Back:
                if(menu.panel!=Panel::Main){if(menu.panel==Panel::Gear)choose(menu.selection);menu.change(Panel::Main);}
                else if(!title){paused=!paused;menu.change(Panel::Main);}
                break;
            case Action::Sound:muted=!muted;if(!muted&&menu.level==0)menu.level=7;break;
            case Action::Volume:menu.level=std::clamp(menu.level+value,0,10);muted=!menu.level;break;
            case Action::Assist:a.assist=!a.assist;break;
            case Action::Camera:camera=(camera+value+3)%3;snap=true;break;
            case Action::Display:hud=!hud;break;
            case Action::Hints:menu.hints=!menu.hints;break;
            case Action::Quality:menu.quality=(menu.quality+value+3)%3;break;
        }
    }
    void activate(int n,int delta=0){
        if(n<0||n>=int(menu.targets.size()))return;
        auto hit=menu.targets[n];menu.focus=n;
        if(hit.action==Action::Select)act(hit.action,hit.arg);
        else if(hit.action==Action::Suit){a.suitID=hit.arg;}
        else if(hit.action==Action::Board){a.deckID=hit.arg;}
        else if(hit.action==Action::Volume&&delta==0)act(Action::Sound);
        else act(hit.action,delta==0?1:delta);
    }
    bool navigate(int code){
        if(code==53){act(Action::Back);return true;}
        if(!showing())return false;
        if(menu.panel==Panel::Gear&&(code==123||code==124||code==126||code==125)){
            int dir=(code==123||code==126)?-1:1;
            if(code==123||code==124){act(Action::Suit,dir);menu.focus=a.suitID;}
            else {act(Action::Board,dir);menu.focus=6+a.deckID;}
            menu.byMouse=false;return true;
        }
        if(menu.panel==Panel::Gear&&code==8){act(Action::Rotate);return true;}
        if(code==126||code==125||code==48){menu.stepFocus(code==126?-1:1);return true;}
        if(code==123||code==124){
            int dir=code==123?-1:1;menu.byMouse=false;
            if(title&&menu.panel==Panel::Main){act(Action::Waves,dir);menu.focus=0;}
            else if(menu.panel==Panel::Options&&menu.focus<6)activate(menu.focus,dir);
            else menu.stepFocus(dir);
            return true;
        }
        if(code==36||code==49||code==76){
            if(menu.panel==Panel::Gear&&menu.focus<10)act(Action::Back);
            else if(menu.targets.empty()){if(menu.panel==Panel::Main)act(Action::Start);}
            else activate(menu.focus);
            return true;
        }
        if(menu.panel!=Panel::Main)return true;
        if(title&&code==34){act(Action::Gear);return true;}
        if(code==40){act(Action::Guide);return true;}
        if(code==31){act(Action::Options);return true;}
        if(title&&(code==13||code==1)){reset();return false;}
        return false;
    }
    void click(float x,float y){
        if(!showing())return;
        menu.point(x,y);
        if(menu.hover<0)return;
        auto hit=menu.targets[menu.hover];
        float offset=hit.x+hit.w-x;
        if(hit.action==Action::Volume&&offset>47&&offset<194){
            menu.level=std::clamp(int(roundf((194-offset)/14.4f)),1,10);
            muted=false;
        }else if(hit.action==Action::Volume&&offset>236)act(Action::Sound);
        else activate(menu.hover,menu.panel==Panel::Options&&offset>117&&offset<237?-1:1);
    }
    void tick(Input in){
        if(paused)return;
        clock+=step;
        if(title){
            a.phase=Surf;a.pop=1;
            a.x=clock*7.58f;
            if(menu.panel==Panel::Gear)a.sea.origin=a.x;
            a.sea.t=clock;a.sea.travel=a.sea.c()*clock;
            a.z=a.sea.crest(a.x)+a.sea.wave.width*(3.46f+.46f*sin(clock*1.52f));
            a.inside=a.sea.curl(a.x);
            a.y=a.sea.height(a.x,a.z);a.yaw=.39f+.19f*cos(clock*1.52f);
            a.lean=-.48f*sin(clock*1.52f);a.bank=a.lean*.84f;
            a.squat=.31f+.22f*sin(clock*1.52f);
            V n=a.sea.normal(a.x,a.z);
            a.tilt=-atanf(dot3(n,X*cos(a.yaw)+Z*sin(a.yaw))/n.y);
            a.speed=8.36f;a.floatBoard(step);
        }else{
            int was=a.sea.index;
            a.update(in,step);
            if(was!=a.sea.index){
                for(auto& d:fx.drops)d.p.z+=Sea::spacing;
                for(auto& d:fx.track)d.p.z+=Sea::spacing;
            }
            if(a.distance>best)best=a.distance;
        }
        fx.tick(a,step);ripple.advance(a);
    }
    Scene view(float aspect,float dt,bool look){
        float p=smooth(0,1,a.pop);
        float mode=title?0:camera;
        float fall=a.depth();
        float rot=title?-.32f:mixf(a.yaw-.25f,-.27f+.22f*sin(a.yaw)+a.lean*.11f,p);
        rot=mixf(rot,.079f,a.inside*.96f);
        float h=title?1.53f:mixf(1.16f,1.69f,p);
        float range=title?3.79f:(mode==2?6.56f:mixf(3.36f,3.79f,p));
        float giant=smooth(1.05f,1.82f,a.sea.wave.width);
        float full=giant*(1-a.inside);
        h+=full*.39f;range+=full*1.52f;
        bool gear=title&&menu.panel==Panel::Gear;
        if(gear){
            float angles[]={-2.21f,-1.29f,-.29f,-1.42f};
            rot=angles[menu.angle]+.085f*sin(clock*.81f);
            h=menu.angle==3?3.44f:1.34f;
            range=(menu.angle==3?3.28f:3.72f)+(a.deckID==2?.68f:a.deckID==3?.32f:0.f)+giant*.24f;
        }
        if(mode==2)h+=1.46f;
        range=mixf(range,3.54f,a.inside);h=mixf(h,1.28f,a.inside);

        float recovering=smooth(.34f,1.13f,a.crash)*(1-smooth(.22f,1,a.climb));
        rot=mixf(rot,.37f,recovering);
        if(!a.crash&&a.passing())rot=mixf(rot,.01f,smooth(15,9,a.line())*smooth(-19,-8,a.line()));
        if(!a.crash&&!a.passing()&&a.phase<=Catch){
            float approach=smooth(10.f,6.45f,a.normalized());
            rot-=approach*.55f;range-=.82f*giant*approach;
        }
        range=mixf(range,3.55f,recovering);h=mixf(h,1.23f,recovering);
        freeLook=follow(freeLook,look?1:0,9,dt);
        rot-=freeLook*2.7f;
        if(snap){camYaw=rot;camY=a.y+h;}
        camYaw=follow(camYaw,rot,5,dt);
        V d=V{cos(camYaw),0,sin(camYaw)};
        V at=V{0,a.y,a.z}+a.separation*(.44f*recovering),eye=at-d*range;
        float floor=a.sea.height(eye.x+a.x,eye.z);
        camY=follow(camY,std::max(a.y+h,floor+.53f),7,dt);
        eye.y=std::max(camY,floor+.29f);
        V aim=at+d*.64f+up*(title?.88f:mixf(.60f,.76f,p));
        aim+=up*(a.inside*.39f);
        aim-=up*(.29f*recovering);
        if(gear)aim=at+d*.46f+up*(menu.angle==3?.32f:.495f)-cross3(d,up)*(.35f*range+.12f);
        else if(title)aim-=up*(.32f-.16f*giant)+cross3(d,up)*(1.37f+.34f*giant);
        V forward=unit(aim-eye);
        float roll=title?0:-.07f*a.bank;
        if(mode==1&&!a.crash){
            eye=body.eye+body.sight*.134f+up*.032f;eye.y=std::max(a.y+.26f,eye.y);
            forward=unit(blend(body.sight,V{.998f,.106f,.092f},a.inside)-up*(.205f+.038f*p)+Z*(.035f*sin(a.stroke)*(1-p)));
            if(look)forward=-forward;
            roll=-.24f*a.bank+.047f*cos(a.stroke)*(1-p);
        }
        if(a.crash){
            V waterEye=V{-.55f,0,a.z+.87f};
            waterEye.y=a.sea.height(a.x+waterEye.x,waterEye.z)-.56f;
            eye=blend(eye,waterEye,fall);
            forward=unit(blend(forward,V{.88f,.28f,-.36f},fall));
            roll+=fall*.53f;
        }
        camRoll=follow(camRoll,roll,8,dt);
        V right=unit(cross3(forward,up));right=right*cos(camRoll)+cross3(right,forward)*sin(camRoll);
        V vert=cross3(right,forward);
        float fov=title?51:mode==1?74:55+a.speed*.76f;
        float focus=1/tanf(PI_F*fov/360.f);
        snap=false;
        auto waveInfo=[](Sea::Profile w)->C4{return {w.amplitude,w.width,w.boost,w.period};};
        return {v4(eye),v4(right,focus/aspect),v4(vert,focus),v4(forward),
            {a.sea.t,a.x,a.sea.wave.amplitude,a.sea.travel}, {0,a.y,a.z,a.yaw},
            {sat(a.speed*.11f),a.air||a.crash?0.f:sat(a.speed*.58f),a.bank,a.inside},
            v4(unit(V{.969f,.166f,.123f})),
            waveInfo(a.sea.wave),waveInfo(Sea::shape(a.sea.index-1)),waveInfo(Sea::shape(a.sea.index+1)),
            {a.sea.origin,a.sea.prevOrigin,a.sea.wave.curlFactor,giant}};
    }
};
struct Engine{
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> sky,solid,spray,water;
    id<MTLDepthStencilState> write,read;
    id<MTLTexture> tex,depth,photo,froth,shadow,local[3],frothField[3],hdr,bloom;
    id<MTLRenderPipelineState> bright,post;
    id<MTLRenderPipelineState> cast;
    Mesh ocean,actors[3],foam[3];
    id<MTLBuffer> sections[3];
    std::vector<float> columns;
    int frame=0;
    std::atomic<double> gpuMillis{0.};
    dispatch_semaphore_t slots=dispatch_semaphore_create(3);
    Batch actor,effects;
    Game g;
    Engine(id<MTLDevice> gpu):device(gpu){
        queue=[device newCommandQueue];
        NSError *err=nil;
        NSString* path=[[NSBundle mainBundle]pathForResource:@"Ocean" ofType:@"metal"]?:@"Ocean.metal";
        NSString* src=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:&err];
        NSString *header=[[NSBundle mainBundle]pathForResource:@"Barrel" ofType:@"h"]?:@"Barrel.h";
        NSString *curve=[NSString stringWithContentsOfFile:header encoding:NSUTF8StringEncoding error:&err];
        if(!curve||!src){NSLog(@"%@",err);exit(2);}
        src=[src stringByReplacingOccurrencesOfString:@"#include \"Barrel.h\"" withString:curve];
        id<MTLLibrary> lib=[device newLibraryWithSource:src options:nil error:&err];
        if(!lib){NSLog(@"%@",err);exit(2);}
        auto pipeline=[&](NSString *vs,NSString *fs,bool blend=false){
            MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];
            d.vertexFunction=[lib newFunctionWithName:vs];d.fragmentFunction=[lib newFunctionWithName:fs];
            auto c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA16Float;
            if(blend){c.blendingEnabled=YES;c.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;c.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}
            d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
            NSError *error=nil;
            auto p=[device newRenderPipelineStateWithDescriptor:d error:&error];
            if(!p){NSLog(@"%@",error);exit(2);}return p;
        };
        sky=pipeline(@"skyVertex",@"skyFrag");solid=pipeline(@"solidVertex",@"solidFrag");
        water=pipeline(@"waterVertex",@"waterFrag");spray=pipeline(@"solidVertex",@"sprayFrag",true);
        auto colorPass=[&](NSString *name,MTLPixelFormat fmt){
            auto desc=[MTLRenderPipelineDescriptor new];
            desc.vertexFunction=[lib newFunctionWithName:@"quadVertex"];desc.fragmentFunction=[lib newFunctionWithName:name];
            desc.colorAttachments[0].pixelFormat=fmt;
            NSError *error=nil;
            auto p=[device newRenderPipelineStateWithDescriptor:desc error:&error];
            if(!p){NSLog(@"%@",error);exit(3);}return p;
        };
        bright=colorPass(@"extract",MTLPixelFormatRGBA16Float);
        post=colorPass(@"resolve",MTLPixelFormatBGRA8Unorm);
        auto rd=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR32Float width:Ripple::N height:Ripple::N mipmapped:NO];
        rd.storageMode=MTLStorageModeShared;rd.usage=MTLTextureUsageShaderRead;
        for(int i=0;i<3;i++){local[i]=[device newTextureWithDescriptor:rd];frothField[i]=[device newTextureWithDescriptor:rd];}
        auto sh=[MTLRenderPipelineDescriptor new];
        sh.vertexFunction=[lib newFunctionWithName:@"shadowVertex"];
        sh.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        cast=[device newRenderPipelineStateWithDescriptor:sh error:&err];
        auto st=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:1024 height:1024 mipmapped:NO];
        st.storageMode=MTLStorageModePrivate;st.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        shadow=[device newTextureWithDescriptor:st];
        auto loader=[[MTKTextureLoader alloc]initWithDevice:device];
        NSString *cove=[[NSBundle mainBundle]pathForResource:@"Cove" ofType:@"png"]?:@"Cove.png";
        photo=[loader newTextureWithContentsOfURL:[NSURL fileURLWithPath:cove] options:@{MTKTextureLoaderOptionSRGB:@NO,MTKTextureLoaderOptionGenerateMipmaps:@YES} error:&err];
        NSString *frothPath=[[NSBundle mainBundle]pathForResource:@"Foam" ofType:@"png"]?:@"Foam.png";
        froth=[loader newTextureWithContentsOfURL:[NSURL fileURLWithPath:frothPath] options:@{MTKTextureLoaderOptionSRGB:@NO,MTKTextureLoaderOptionGenerateMipmaps:@YES} error:&err];
        if(!froth)exit(2);
        if(!photo){NSLog(@"%@",err);exit(2);}
        MTLDepthStencilDescriptor *ds=[MTLDepthStencilDescriptor new];
        ds.depthCompareFunction=MTLCompareFunctionLessEqual;ds.depthWriteEnabled=YES;write=[device newDepthStencilStateWithDescriptor:ds];
        ds.depthWriteEnabled=NO;read=[device newDepthStencilStateWithDescriptor:ds];
        auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:256 height:256 mipmapped:YES];
        tex=[device newTextureWithDescriptor:td];
        std::mt19937 rand(18);std::vector<uint32_t> vals(65536);
        for(auto& n:vals)n=rand();
        [tex replaceRegion:MTLRegionMake2D(0,0,256,256) mipmapLevel:0 withBytes:vals.data() bytesPerRow:1024];
        auto cb=[queue commandBuffer];auto blit=[cb blitCommandEncoder];[blit generateMipmapsForTexture:tex];[blit endEncoding];[cb commit];
        Batch grid;
        // A single mesh traverses the back, rounded rim, underside and face.
        // Extra rows at the crest retain detail without a separate overlapping sheet.
        constexpr int W=518, left=152, arch=130, H=left+arch+406;
        for(int i=0;i<W;i++){
            float x=(i-145)*.069f;
            x+=.000028f*powf(std::max(i-268,0),2.97f);
            if(i<65)x-=.00046f*powf(65-i,3.21f);
            columns.push_back(x);
            for(int j=0;j<H;j++){
                float q=std::clamp(1.f-(j-left)/float(arch),0.f,1.f);
                int tail=std::max(0,j-left-arch);
                float dz=tail*.079f+.00018f*powf(std::max(0,tail-279),3.03f);
                if(j<left)dz=(j-left)*.133f-.00028f*powf(std::max(90-j,0),3.18f);
                grid.pt(V{x,q,dz},V{float(i),0,0},X);
                if(i)grid.strip((i-1)*H,j,H);
            }
        }
        ocean.upload(device,grid);
        for(int i=0;i<3;i++)sections[i]=[device newBufferWithLength:columns.size()*sizeof(Barrel) options:MTLResourceStorageModeShared];
    }
    void render(id<MTLTexture> target,id<CAMetalDrawable> drawable,float dt,bool look=false){
        dispatch_semaphore_wait(slots,DISPATCH_TIME_FOREVER);
        int k=(frame++)%3;
        auto &rip=g.ripple;
        MTLRegion region=MTLRegionMake2D(0,0,rip.N,rip.N);
        [local[k] replaceRegion:region mipmapLevel:0 withBytes:rip.h.data() bytesPerRow:rip.N*sizeof(float)];
        [frothField[k] replaceRegion:region mipmapLevel:0 withBytes:rip.foam.data() bytesPerRow:rip.N*sizeof(float)];
        actor.clear();effects.clear();
        g.body.build(actor,g.a,!g.title&&g.camera==1,g.title&&g.menu.panel==Panel::Gear);
        auto s=g.view(float(target.width)/target.height,dt,look);
        s.eye.w=(g.a.x/rip.dx-rip.ox+.5f)/rip.N;
        s.forward.w=(g.a.sea.travel/rip.dx-rip.oz+.5f)/rip.N;
        s.light.w=g.a.depth();
        g.fx.draw(effects,actor,g.a,s);
        actors[k].upload(device,actor);foam[k].upload(device,effects);
        if(!depth||target.width!=depth.width||target.height!=depth.height){
            auto td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatDepth32Float width:target.width height:target.height mipmapped:NO];
            td.usage=MTLTextureUsageRenderTarget;td.storageMode=MTLStorageModePrivate;depth=[device newTextureWithDescriptor:td];
            td.pixelFormat=MTLPixelFormatRGBA16Float;td.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
            hdr=[device newTextureWithDescriptor:td];td.width=std::max<NSUInteger>(1,td.width/4);td.height=std::max<NSUInteger>(1,td.height/4);bloom=[device newTextureWithDescriptor:td];
        }
        auto rp=[MTLRenderPassDescriptor renderPassDescriptor];auto c=rp.colorAttachments[0];c.texture=hdr;c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionStore;
        rp.depthAttachment.texture=depth;rp.depthAttachment.loadAction=MTLLoadActionClear;rp.depthAttachment.clearDepth=1;
        auto cb=[queue commandBuffer];
        auto sp=[MTLRenderPassDescriptor renderPassDescriptor];
        sp.depthAttachment.texture=shadow;sp.depthAttachment.loadAction=MTLLoadActionClear;sp.depthAttachment.storeAction=MTLStoreActionStore;sp.depthAttachment.clearDepth=1;
        auto shadowPass=[cb renderCommandEncoderWithDescriptor:sp];
        [shadowPass setVertexBytes:&s length:sizeof(s) atIndex:1];[shadowPass setDepthStencilState:write];
        actors[k].render(shadowPass,cast);[shadowPass endEncoding];
        auto enc=[cb renderCommandEncoderWithDescriptor:rp];
        [enc setVertexBytes:&s length:sizeof(s) atIndex:1];[enc setFragmentBytes:&s length:sizeof(s) atIndex:1];[enc setFragmentTexture:tex atIndex:0];[enc setFragmentTexture:photo atIndex:1];[enc setFragmentTexture:shadow atIndex:2];[enc setFragmentTexture:froth atIndex:3];
        [enc setDepthStencilState:read];[enc setRenderPipelineState:sky];[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [enc setVertexTexture:local[k] atIndex:0];[enc setFragmentTexture:frothField[k] atIndex:4];[enc setDepthStencilState:write];
        auto *slice=(Barrel*)sections[k].contents;
        for(size_t j=0;j<columns.size();j++){
            auto b=g.a.sea.barrel(g.a.x+columns[j]);
            b.fold*=smooth(186,126,abs(columns[j]))*smooth(23,14,abs(g.a.z));
            slice[j]=b;
        }
        [enc setVertexBuffer:sections[k] offset:0 atIndex:2];
        ocean.render(enc,water);actors[k].render(enc,solid);
        [enc setDepthStencilState:read];foam[k].render(enc,spray);[enc endEncoding];
        for(int j=0;j<2;j++){
            auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
            pass.colorAttachments[0].texture=j?target:bloom;
            pass.colorAttachments[0].loadAction=MTLLoadActionDontCare;
            pass.colorAttachments[0].storeAction=MTLStoreActionStore;
            auto proc=[cb renderCommandEncoderWithDescriptor:pass];
            [proc setRenderPipelineState:j?post:bright];[proc setFragmentTexture:hdr atIndex:0];
            if(j)[proc setFragmentTexture:bloom atIndex:1];
            [proc setFragmentBytes:&s length:sizeof(s) atIndex:1];
            [proc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[proc endEncoding];
        }
        if(drawable)[cb presentDrawable:drawable];
        dispatch_semaphore_t sem=slots;auto elapsed=&gpuMillis;
        [cb addCompletedHandler:^(id<MTLCommandBuffer> finished){elapsed->store(1000*(finished.GPUEndTime-finished.GPUStartTime));if(finished.error)NSLog(@"%@",finished.error);dispatch_semaphore_signal(sem);}];
        [cb commit];if(!drawable)[cb waitUntilCompleted];
    }
};
