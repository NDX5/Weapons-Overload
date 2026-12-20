#include "../game.hpp"
#include "../mp3.hpp"
#include <atomic>

using namespace wo;
// Measure only the game's own float mixer, then silence the test output.
static std::atomic<int> peak{0};
static void meterOutput(void* buf,unsigned frames,void*){
    float* data=static_cast<float*>(buf);
    float v=0;
    for(unsigned i=0;i<2*frames;++i){v=max(v,fabsf(data[i]));data[i]=0;}
    peak.store(max(peak.load(),int(v*32767)));
}
static void audible(bool expected){
    al_rest(.07);peak.store(0);al_rest(.22);
    std::cout<<"Mixer peak "<<peak.load()<<std::endl;
    assert(expected?peak.load()>0:peak.load()==0);
}
static void fades(Game& g,SceneFade& fade,ALLEGRO_BITMAP* screen){
    auto& a=g.audio;
    const Track old=a.current,next=trackFor(g.page,g.visit.type);
    auto* previous=a.song;
    bool black=false;
    float last=1;
    int frames=0;
    while(fade.busy()){
        assert(++frames<42);
        fade.tick(1.f/60,a);
        if(!black){
            assert(a.current==old&&a.song==previous&&fade.brightness<=last);
            if(a.song){
                const float expected=g.music*.009f*(old==next?1:fade.brightness);
                assert(fabsf(al_get_sample_instance_gain(a.song)-expected)<.0001f);
            }
        }else{
            assert(fade.brightness>=last);
            if(old!=next)assert(a.current==Track::Silent&&!a.song);
        }
        last=fade.brightness;
        fade.present(screen,Viewport(320,180));
        const auto p=al_get_pixel(al_get_target_bitmap(),160,90);
        assert(fabsf(p.r-fade.brightness)<.01f);
        if(fade.phase==SceneFade::Black){
            assert(!black&&!p.r&&!p.g&&!p.b);
            fade.tick(.2f,a);assert(fade.phase==SceneFade::Black);
            fade.presented(a,100.0);black=true;
            if(next==old)assert(a.song==previous&&!fade.musicStart);
            else assert(!a.song&&a.current==Track::Silent);
        }else if(black){
            fade.presented(a,100.0+fade.elapsed);
        }
    }
    assert(black&&fade.brightness==1&&frames>=32);
    fade.presented(a,100.499);
    if(next!=old)assert(!a.song);
    fade.presented(a,100.500);
    assert(a.current==next&&!fade.musicStart);
    if(next==old)assert(a.song==previous);
    if(next==Track::Silent)assert(!a.song);
    else{
        assert(a.song&&al_get_sample_instance_playing(a.song));
        assert(al_get_sample_instance_gain(a.song)==g.music*.009f);
        assert(al_get_sample_data(al_get_sample(a.song))==a.songs[int(next)].pcm.data());
        assert(al_get_sample_instance_playmode(a.song)==(next==Track::GameOver?ALLEGRO_PLAYMODE_ONCE:ALLEGRO_PLAYMODE_LOOP));
    }
}
static void quickChanges(Game& g){
    auto& a=g.audio;
    SceneFade f;
    auto change=[&](Page p,double at){
        g.page=p;f.observe(g);f.tick(.30f,a);
        assert(f.phase==SceneFade::Black);f.presented(a,at);
        f.tick(.25f,a);assert(!f.busy());
    };
    g.visit.type=Room::Forge;change(Service,0);
    assert(f.musicStart==.5&&!a.song);
    g.page=Route;f.observe(g);f.presented(a,.51);assert(!a.song&&!f.musicStart);
    f.tick(.30f,a);f.presented(a,.55);f.tick(.25f,a);
    f.presented(a,1.049);assert(!a.song);
    f.presented(a,1.05);assert(a.current==Track::Map);
    change(Affinity,2);
    g.page=ChooseRole;f.observe(g);f.tick(.25f,a);f.presented(a,2.5);
    assert(a.current==Track::Select);
    auto* song=a.song;f.tick(.06f,a);f.presented(a,2.56);
    assert(a.song==song&&!f.musicStart);
}
int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    Bitmap source(al_create_bitmap(1280,720),al_destroy_bitmap),target(al_create_bitmap(320,180),al_destroy_bitmap);
    al_set_target_bitmap(source.get());al_clear_to_color(al_map_rgb(255,255,255));
    al_set_target_bitmap(target.get());
    Game g;g.b.rng.seed(336);auto& a=g.audio;SceneFade fade;
    {Mp3Reader reader;if(!a.init(0,reader))return 3;}
    auto* mixer=al_get_default_mixer();
    assert(al_get_mixer_depth(mixer)==ALLEGRO_AUDIO_DEPTH_FLOAT32&&al_get_mixer_channels(mixer)==ALLEGRO_CHANNEL_CONF_2);
    if(!al_set_mixer_postprocess_callback(mixer,meterOutput,nullptr))return 4;
    assert(a.current==Track::Menu&&a.pcm[Audio::Transition]!=a.pcm[Audio::Click]);
    assert(a.songs.size()==9);
    for(size_t i=0;i<a.songs.size();++i){
        auto* s=a.songs[i].sample;
        assert(s&&al_get_sample_length(s)>al_get_sample_frequency(s));
        std::cout<<Audio::files[i]<<" "<<al_get_sample_length(s)/double(al_get_sample_frequency(s))<<" s\n";
    }
    audible(false);a.volume(g.music);audible(true);
    auto press=[&](V p){
        Page old=g.page;g.mouse=p;g.down(1);fade.observe(g);
        if(fade.busy()){
            assert(navigationCue(old,g.page)==Audio::Transition);
            fades(g,fade,source.get());
        }else g.up(1);
    };
    g.sound=0;
    press(g.mainBtn(3).center());assert(g.page==Settings);
    auto rail=g.railBox(0);
    press({rail.x,rail.center().y});assert(!g.music);audible(false);
    press(rail.center());assert(g.music==50);audible(true);
    press(g.backBtn.center());
    press(g.mainBtn(0).center());assert(g.page==Affinity&&a.current==Track::Select);audible(true);
    auto* song=a.song;auto pos=al_get_sample_instance_position(song);
    press(g.nextBtn.center());assert(g.page==ChooseRole);
    press(g.nextBtn.center());assert(g.page==Starter&&song==a.song&&al_get_sample_instance_position(song)>=pos);
    press(g.slot(0).center());press(g.slot(1).center());
    press(g.nextBtn.center());assert(g.page==Route&&a.current==Track::Map);audible(true);
    g.setDeveloper(true);
    auto enter=[&](Room room,Track track){
        assert(g.page==Route&&a.current==Track::Map);
        auto& stops=g.route.stops;
        auto it=std::find_if(stops.begin(),stops.end(),[&](const Stop& s){return s.type==room;});
        assert(it!=stops.end());press(g.spot(int(it-stops.begin())));
        assert(g.route.here().type==room&&a.current==track);
        if(a.song)al_set_sample_instance_position(a.song,al_get_sample_instance_frequency(a.song));
        audible(track!=Track::Silent);
    };
    enter(Room::Inn,Track::Inn);
    press(g.homeBtn.center());assert(a.current==Track::Menu);
    press(g.mainBtn(0).center());assert(g.page==Service&&a.current==Track::Inn);
    press(g.leaveBtn.center());
    enter(Room::Dojo,Track::Dojo);
    song=a.song;press(g.training(Left).center());assert(g.visit.used&&song==a.song);
    press(g.leaveBtn.center());
    enter(Room::Forge,Track::Blacksmith);
    song=a.song;pos=al_get_sample_instance_position(song);
    auto& item=g.b.bag.items.front();item.life=1;
    press(g.forgeButton(0).center());
    assert(g.visit.used&&item.life==g.cat[item.id].life);
    assert(a.current==Track::Blacksmith&&a.song==song&&al_get_sample_instance_position(song)>=pos);
    press(g.leaveBtn.center());
    enter(Room::Shop,Track::Store);
    g.b.pl.gold=200;g.market.stock[0]=17;
    song=a.song;pos=al_get_sample_instance_position(song);
    press(g.buyButton(0).center());assert(g.page==Purchase&&a.song==song);
    g.mouse=g.groundBtn(0).center();g.down(1);assert(g.drag>=0);
    g.mouse=startingPosition(3);g.up(1);assert(g.market.packed(g.b));
    press(g.nextBtn.center());assert(g.page==Shop&&g.market.sold[0]);
    press(g.sellBtn.center());assert(g.selling);press(g.leaveBtn.center());
    assert(!g.selling&&a.current==Track::Store&&a.song==song&&al_get_sample_instance_position(song)>=pos);
    press(g.leaveBtn.center());
    enter(Room::Combat,Track::Level);assert(g.page==Fight);
    song=a.song;pos=al_get_sample_instance_position(song);
    press(g.backpack.center());assert(g.page==Inventory&&a.current==Track::Level);
    press(g.nextBtn.center());assert(g.page==Fight&&a.song==song&&al_get_sample_instance_position(song)>=pos);
    for(auto& enemy:g.b.foes)enemy.hp=0;
    g.b.check();g.update(.1f);assert(g.page==Loot);fade.observe(g);fades(g,fade,source.get());
    assert(a.current==Track::Silent);press(g.nextBtn.center());
    enter(Room::Boss,Track::Level);assert(g.b.bossStage);
    g.setDeveloper(false);
    // Isolate the effects on the mixer, then restore the slider for the death transition.
    int music=g.music;g.music=0;a.volume(0);audible(false);
    peak.store(0);a.cue(Audio::Transition,60);al_rest(.15);assert(peak.load()>0);
    al_rest(.5);
    for(auto cue:{Audio::Step,Audio::EnemyStep,Audio::Hit,Audio::Blocked,Audio::Partial,Audio::Miss}){
        peak.store(0);a.cue(cue,60);al_rest(.22);assert(peak.load()>0);
        al_rest(.30);
    }
    g.b.reset({},0);g.b.foes.resize(1);g.b.foes.front().p={164,319};
    peak.store(0);assert(g.b.attack(Right,0,Strike));g.update(.17f);
    al_rest(.28);assert(!peak.load());
    g.sound=60;g.update(.4f);assert(g.b.attack(Right,0,Strike));g.update(.17f);
    al_rest(.30);assert(peak.load()>0);g.sound=0;
    g.music=music;a.volume(music);audible(true);
    auto& b=g.b;b.start(0);b.pl.hp=1;b.foes.resize(1);
    auto& e=b.foes[0];e.p={164,319};e.weapon=0;e.aware=true;e.plan={Hit};
    b.endTurn();
    for(int i=0;i<150&&g.page==Fight;i++)g.update(1.f/60);
    assert(g.page==Defeat);
    fade.observe(g);fades(g,fade,source.get());
    assert(a.current==Track::GameOver);audible(true);
    press(g.nextBtn.center());assert(g.page==Title&&a.current==Track::Menu);
    assert(trackFor(Purchase,Room::Inn)==Track::Store&&trackFor(Victory,Room::Dojo)==Track::Silent);
    for(int p=Title;p<=Grant;p++)assert((trackFor(Page(p),Room::Inn)==Track::Map)==(p==Route));
    assert(sceneFor(Inventory)==Fight&&sceneFor(ResetPrompt)==Settings&&sceneFor(Grant)==Codex);
    assert(navigationCue(Route,Route)==Audio::Click&&navigationCue(Affinity,ChooseRole)==Audio::Transition);
    assert(navigationCue(ChooseRole,Starter)==Audio::Transition&&navigationCue(Route,Service)==Audio::Transition);
    quickChanges(g);
    std::cout<<"9 MP3s, forge repair, store, combat, boss, SFX, slider, fades, 500 ms delay, cancellation and resume OK\n";
}
