#include "../game.hpp"
using namespace wo;
namespace fs=std::filesystem;
static void checkFrames(Game& g){
    auto& b=g.b;
    for(int role=0;role<RoleCount;++role){
        b.chosen=role;b.reset({},0);b.foes.resize(1);
        auto& e=b.foes[0];e.p={200,319};e.weapon=0;
        V start=b.pl.p;
        for(int k=0;k<4;++k){
            V d=array<V,4>{{{0,1},{1,0},{0,-1},{-1,0}}}[k];
            b.dev=true;b.beginMove(start+d*42);b.update(.03f);
            assert(b.pl.pose.direction==Facing(k));
            assert(Fighters::frameFor(role,b.pl.pose,nullptr,b.walked)>0);
            b.update(1);assert(b.pl.pose.direction==Facing(k));
            b.beginMove(start);b.update(1);
        }
        b.dev=false;e.p={163,319};e.hp=100;
        assert(b.attack(Right,0,Strike)&&b.pl.pose.direction==Facing::Right);
        b.update(.05f);assert(Fighters::frameFor(role,b.pl.pose,&b.fx,-1)==9);
        b.update(.12f);assert(Fighters::frameFor(role,e.pose,nullptr,-1)==12);
        assert(!b.pl.pose.hurt);b.update(.5f);
        b.beginMove({124,249});b.update(.04f);
        assert(b.pl.pose.direction==Facing::Back);
        b.update(.5f);assert(b.pl.pose.direction==Facing::Back);
        e.p={83,249};assert(b.pl.pose.direction==Facing::Back);
        b.act(e,Hit);assert(e.pose.direction==Facing::Right&&b.pl.pose.hurt>0);
        b.update(.17f);assert(Fighters::frameFor(role,b.pl.pose,nullptr,-1)==12);
        b.update(.5f);assert(!b.finishingAnimation());
        b.pl.guards.push_back({Left,-1,999});b.act(e,Hit);
        assert(!b.pl.pose.hurt);
        assert(b.pl.pose.direction==Facing::Back);
        b.update(.6f);b.dev=true;e.hp=100;
        assert(b.attack(Right,0,Strike)&&b.pl.pose.direction==Facing::Left);
        e.p={210,249};b.update(.6f);assert(b.pl.pose.direction==Facing::Left);
        b.start(0);assert(b.pl.pose.direction==Facing::Front);
    }
    b.chosen=Hero;b.reset({4},0);b.dev=true;
    assert(b.bag.equip(0,Right));b.foes.resize(2);
    b.foes[0].p={178,319};b.foes[1].p={178,360};
    assert(b.attack(Right,0,Strike)&&b.foes[0].pose.hurt&&b.foes[1].pose.hurt);
    b.dev=false;b.start(14);b.endTurn();assert(b.pl.pose.hurt>0);
    b.start(0);b.foes.resize(1);b.foes[0].status.burn=1;
    b.foes[0].plan={Idle};b.foes[0].aware=true;b.endTurn();
    for(int n=0;n<50&&b.step>=0;++n)b.update(.02f);
    assert(b.foes[0].pose.hurt>0);
    b.reset({},0);b.foes.resize(1);auto& victim=b.foes.front();
    victim.hp=1;victim.p={164,319};g.page=Fight;
    assert(b.attack(Right,0,Strike)&&b.won);g.update(.18f);
    assert(g.page==Fight&&Fighters::visible(b,victim));g.draw();
    g.update(.4f);assert(g.page==Loot);
    b.reset({},0);b.pl.hp=1;b.foes.resize(1);g.page=Fight;
    b.foes[0].p={164,319};b.foes[0].weapon=0;b.foes[0].plan={Hit};b.foes[0].aware=true;
    b.endTurn();g.update(.13f);g.update(.17f);
    assert(b.dead&&g.page==Fight);g.draw();
    assert(al_get_pixel(al_get_target_bitmap(),1,340).r>.5f);
    g.update(.5f);assert(g.page==Defeat);
}
static void snap(Game& g,string name){
    g.draw();if(!al_save_bitmap(("build/"+name+".png").c_str(),al_get_target_bitmap()))
        throw std::runtime_error("Cannot save animation test");
}
static void scenes(Game& g,bool record){
    auto& b=g.b;g.mouse={0,0};
    for(int k=0;k<=20;k++){
        b.chosen=k%RoleCount;g.beginJourney({3});g.page=Fight;
        b.start(k==20?4:k,k==20);
        if(k==20){
            g.route.trail.push_back(int(g.route.stops.size())-1);
            b.pl.p={1145,233};snap(g,"Mirror");
            assert(b.seen(b.foes.front()));
            b.mirror.first=false;b.mirror.role=Vampire;b.mirror.hp=125;
            b.mirror.arms[Right]=3;b.start(4,true);b.pl.p={1145,233};
            assert(Fighters::kind(b,0)==Vampire);snap(g,"Successor");
        }
        auto rng=b.rng;g.draw();assert(b.rng==rng);
    }
    int count=0;
    if(record)fs::create_directories("build/reel");
    for(int k=0;k<3;++k){
        b.chosen=array<int,3>{Hero,Wolf,Elf}[k];
        g.beginJourney({3});g.page=Fight;g.route.trail.push_back(g.route.here().next.front());
        b.start(array<int,3>{0,11,14}[k]);b.foes.resize(1);
        bool cold=k==1,hot=k==2;
        float x=cold?80:hot?129:525,y=hot?202:319;
        b.pl.p={x,y};b.pl.skill[Right]=100;
        assert(b.bag.equip(0,Right));
        auto& e=b.foes[0];e.p={x+(cold?149:209),y};
        e.aware=true;e.last=b.pl.p;e.plan={Chase,Hit};e.weapon=2;e.life=10;
        e.maxhp=e.hp=70;e.armored=k==0;
        auto run=[&](int frames){
            for(int j=0;j<frames;++j){
                if(record)snap(g,"reel/f"+to_string(1000+count++));
                for(int step=0;step<3;++step)g.update(1.f/60);
            }
        };
        b.log="";run(5);
        b.beginMove({e.p.x-73,y});assert(b.busy());run(10);
        assert(b.attack(Right,0,Strike));run(4);
        if(!k)snap(g,"Strike");
        run(8);
        // Script one pursuit and hit for a reproducible rendering sample.
        e.plan={Chase,Hit};e.last=b.pl.p;b.endTurn();
        run(3);assert(b.movingFoe.active());
        run(4);assert(e.pose.direction==Facing::Left);
        run(4);
        if(!k)snap(g,"Impact");
        run(15);
        assert(b.step<0);
    }
}
int main(int argc,char** argv){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    fs::create_directories("build");
    Bitmap screen(al_create_bitmap(1280,720),al_destroy_bitmap);
    al_set_target_bitmap(screen.get());
    Game g;g.b.rng.seed(763);g.beginJourney({});
    checkFrames(g);scenes(g,argc>1&&string(argv[1])=="--reel");
    std::cout<<"9 roles, 4 directions, persistent last action facing, strikes, guards, DOT, final hits, 20 maps and mirror OK\n";
}
