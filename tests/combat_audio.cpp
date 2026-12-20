#include "../game.hpp"
using namespace wo;

struct Sound {
    Audio::Cue cue;
    int volume;
    float pitch,pan;
};

int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    Game g;auto& b=g.b;b.rng.seed(70136);
    g.audio.generate();
    for(int i=Audio::Step;i<Audio::Count;++i){
        auto& sample=g.audio.pcm[i];
        assert(!sample.empty()&&sample[0]==0);
        int peak=0;
        for(auto x:sample)peak=max(peak,abs(int(x)));
        assert(peak>3000&&peak<32767);
        for(int j=i+1;j<Audio::Count;++j)assert(sample!=g.audio.pcm[j]);
        std::cout<<"Cue "<<i<<" peak "<<peak<<" duration "<<float(sample.size())/Audio::rate<<"\n";
    }
    vector<Sound> sounds;
    auto update=[&](float dt){
        g.advanceCombat(dt,[&](Audio::Cue c,int volume,float speed,float pan){
            sounds.push_back({c,volume,speed,pan});
        });
    };
    auto setup=[&](int weapon=0)->Enemy&{
        sounds.clear();g.page=Fight;b.dev=false;
        b.reset(weapon?vector<int>{weapon}:vector<int>{},0);
        if(weapon)assert(b.bag.equip(0,Right));
        b.foes.resize(1);auto& e=b.foes.front();e={};
        e.hp=e.maxhp=300;e.p={166,319};e.aware=true;e.last=b.pl.p;
        return e;
    };
    auto expect=[&](Audio::Cue cue){
        update(.15f);assert(sounds.empty());
        update(.01f);assert(sounds.size()==1&&sounds.front().cue==cue&&sounds.front().volume==g.sound);
        update(.5f);assert(sounds.size()==1);
    };
    auto& walker=setup();walker.p={360,319};b.beginMove({248,319});
    for(int i=0;i<40;++i)update(1.f/60);
    assert(sounds.size()==3&&sounds[0].pitch!=sounds[1].pitch);
    for(auto s:sounds)assert(s.cue==Audio::Step&&s.volume==g.sound);
    sounds.clear();b.beginMove(b.pl.p);update(.05f);assert(sounds.empty());
    b.beginMove({1120,319});update(.1f);assert(sounds.empty());
    for(Intent intent:{Chase,Retreat,Patrol}){
        auto& e=setup();e.p={308,319};b.act(e,intent);
        assert(b.movingFoe.active());
        for(int i=0;i<60;++i)update(1.f/60);
        assert(!sounds.empty()&&!b.movingFoe.active());
        for(auto s:sounds)assert(s.cue==Audio::EnemyStep&&s.volume>0&&s.volume<g.sound);
        auto count=sounds.size();update(.4f);assert(sounds.size()==count);
    }
    auto& invalid=setup();invalid.p={400,319};
    assert(!b.attack(Right,0,Strike));update(.5f);assert(sounds.empty());
    for(int guard:{0,2,1000}){
        auto cue=guard==0?Audio::Hit:guard==2?Audio::Partial:Audio::Blocked;
        auto& e=setup();e.guard=guard;assert(b.attack(Right,0,Strike));expect(cue);
        auto& foe=setup();if(guard)b.pl.guards.push_back({Left,-1,guard});
        b.act(foe,Hit);expect(cue);
    }
    setup(3);b.pl.skill[Right]=-200;assert(b.attack(Right,0,Strike));expect(Audio::Miss);
    auto& missed=setup();missed.p={300,319};b.act(missed,Hit);expect(Audio::Miss);
    auto& fail=setup();fail.weapon=100;fail.life=7;fail.p={210,319};fail.status.blind=1;
    b.act(fail,Hit);expect(Audio::Miss);
    auto& pierce=setup(21);pierce.guard=200;b.pl.skill[Right]=200;
    assert(b.attack(Right,0,Strike)&&pierce.guard==200);expect(Audio::Hit);
    setup(4);b.foes.resize(2);b.foes[0].guard=200;b.foes[1].p={170,350};b.pl.skill[Right]=200;
    assert(b.attack(Right,0,Strike));expect(Audio::Partial);
    auto& last=setup();last.hp=1;g.sound=32;
    assert(b.attack(Right,0,Strike)&&b.won);expect(Audio::Hit);
    setup();g.sound=0;assert(b.attack(Right,0,Strike));expect(Audio::Hit);
    std::cout<<"Distance-based steps, impact timing, both sides, block, partial, miss, piercing, area and final blow OK\n";
}
