#include "../Game.hpp"
#include <cstdint>
static Game game;
static Batch actor,spray;
static Scene scene;
static Barrel sections[512];
static float state[40];
static unsigned streams[10];
static_assert(sizeof(Vertex)==48 && sizeof(Barrel)==48);
#define API(name) extern "C" __attribute__((export_name(#name)))
API(command) void command(int id,int value){
    auto &g=game;
    switch(id){
        case 0:g.reset();break;
        case 1:g.choose(value); break;
        case 2:g.a.suitID=value;break;
        case 3:g.a.deckID=value;break;
        case 4:g.camera=value;g.snap=true;break;
        case 5:g.a.assist=value;break;
        case 6:g.paused=value;break;
        case 7:g.act(Action::Home);break;
        case 8:g.act(value?Action::Gear:Action::Back);break;
        case 9:g.menu.angle=value;g.snap=true;break;
    }
}
API(stepGame) void stepGame(float turn,float weight,int keys,int count){
    for(int i=0;i<count;i++)game.tick({turn,weight,bool(keys&1),bool(keys&2),bool(keys&4),bool(keys&8),bool(keys&16)});
}
API(message) const char *message(int n){return n?game.a.reason:game.a.move;}
API(status) float* status(){
    auto &a=game.a;
    float values[]={float(a.phase),float(a.recovery),a.speed,a.distance,a.total,a.peak,float(a.points),float(a.sea.index),float(a.skip),a.ready,a.crash,a.submersion,a.boardGap,a.climb,a.tube,a.air,a.show,a.normalized(),a.inside,a.sea.t,a.bank,a.power,a.stroke,a.impact,a.slap,a.lean,game.best,a.line(),a.sea.wave.width,a.grab,a.rear,float(a.kick),a.sea.segment(a.x),a.z,a.sea.c()};
    std::copy_n(values,sizeof(values)/sizeof(float),state);
    return state;
}
API(draw) unsigned* draw(float aspect,float dt,int look){
    Game& g=game;auto &a=g.a;
    actor.clear();spray.clear();
    g.body.build(actor,a,!g.title&&g.camera==1,g.title&&g.menu.panel==Panel::Gear);
    scene=g.view(aspect,dt,look);
    if(aspect<1.38f){
        float factor=std::max(.60f,aspect/1.38f);
        scene.right.w*=factor;scene.up.w*=factor;
    }
    auto &r=g.ripple;
    scene.eye.w=(a.x/r.dx-r.ox+.5f)/r.N;
    scene.forward.w=(a.sea.travel/r.dx-r.oz+.5f)/r.N;
    scene.light.w=a.depth();
    g.fx.draw(spray,actor,a,scene);
    unsigned out[]={uintptr_t(&scene),uintptr_t(actor.verts.data()),actor.count(),uintptr_t(actor.idx.data()),unsigned(actor.idx.size()),uintptr_t(spray.verts.data()),spray.count(),uintptr_t(spray.idx.data()),unsigned(spray.idx.size())};
    std::copy_n(out,9,streams);
    return streams;
}
API(sectionData) Barrel* sectionData(int count,float dx,int centre){
    auto &a=game.a;
    for(int i=0;i<std::min(count,512);i++){
        float x=(i-centre)*dx;
        if(x>9)x+=.000085f*powf((x-9.f)/dx,2.88f);
        if(x< -5)x-=.00068f*powf((-5-x)/dx,3.3f);
        auto b=a.sea.barrel(a.x+x);
        b.fold*=smooth(115,59,abs(x))*smooth(23,14,abs(a.z));
        sections[i]=b;
    }
    return sections;
}
API(field) float* field(int foam){return foam?game.ripple.foam.data():game.ripple.h.data();}
