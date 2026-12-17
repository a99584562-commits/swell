#pragma once
#import <AVFoundation/AVFoundation.h>
#include <atomic>
// Broadband surf and individual splashes, generated without samples.
struct Sound{
    AVAudioEngine *engine=nil;
    std::atomic<float> wash{0},edge{0},under{0},volume{0},pan{0};
    struct Channel {
        unsigned rng=427119;
        float low=0,slow=0,hiss=0,foam=0,gain=0;
        float next(float sea,float spray,float deep,float vol,float rate){
            rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
            float w=float(int32_t(rng))*4.65661287e-10f;
            low+=(w-low)*(.028f*rate);slow+=(low-slow)*(.003f*rate);
            hiss+=(w-hiss)*(.51f*rate);foam+=(hiss-foam)*(.143f*rate);
            gain+=(vol-gain)*.001f;
            return gain*((low-slow)*sea+.15f*spray*(hiss-foam)*(1-deep)+slow*deep*2);
        }
    } ch[2];
    void start(){
        engine=[AVAudioEngine new];
        AVAudioFormat *format=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:48000 channels:2];
        ch[1].rng=62877;
        Sound *sound=this;
        AVAudioSourceNode *src=[[AVAudioSourceNode alloc]initWithFormat:format renderBlock:^OSStatus(BOOL *,const AudioTimeStamp *,AVAudioFrameCount frames,AudioBufferList *out){
            float wash=sound->wash.load(),edge=sound->edge.load(),pan=sound->pan.load(),gain=sound->volume.load(),deep=sound->under.load();
            for(unsigned c=0;c<out->mNumberBuffers;c++){
                auto buf=(float*)out->mBuffers[c].mData;
                float mix=edge*(1+(c?pan:-pan));
                for(unsigned i=0;i<frames;i++)buf[i]=sound->ch[c%2].next(wash,mix,deep,gain,1);
            }
            return noErr;
        }];
        [engine attachNode:src];[engine connect:src to:engine.mainMixerNode format:format];
        NSError *err=nil;if(![engine startAndReturnError:&err])NSLog(@"Аудио недоступно: %@",err);
    }
    void sync(const Game& g){
        auto &a=g.a;float t=a.sea.t;
        float paddle=a.phase<=Catch?a.power:0;
        float speed=sat(a.speed*.11f);
        volume=(g.muted||g.paused)?0.f:(g.title?.14f:.37f)*g.menu.level/7.f;
        wash=.56f+.19f*sin(t*1.7f)+.55f*smooth(10,0,a.line())+.6f*a.impact+.39f*a.inside+.32f*(a.sea.wave.width-1.f);
        edge=(a.air?.05f:speed*(.48f+1.23f*abs(a.bank)+.52f*a.slap))+.56f*paddle*powf(abs(sin(a.stroke)),5)+1.4f*a.impact;
        under=a.depth();
        pan=-.5f*a.lean-.68f*paddle*sin(a.stroke)+.24f*a.inside;
    }
};
