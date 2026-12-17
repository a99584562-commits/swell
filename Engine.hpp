#pragma once
#import <Cocoa/Cocoa.h>
#import <MetalKit/MetalKit.h>
#include "Game.hpp"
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
