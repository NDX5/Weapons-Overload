#pragma once
#include "journey.hpp"
#include "audio.hpp"

namespace wo {
// Temporary panels belong to their parent scene. Opening the combat pack,
// for example, must not restart a track or delay the player's next action.
constexpr Page sceneFor(Page page){
    switch(page){
        case Inventory:return Fight;
        case Purchase:return Shop;
        case Grant:return Codex;
        case ResetPrompt:return Settings;
        default:return page;
    }
}
constexpr Track trackFor(Page page,Room room){
    switch(sceneFor(page)){
        case Title:case Settings:case Rules:case Codex:return Track::Menu;
        case Affinity:case ChooseRole:case Starter:return Track::Select;
        case Route:return Track::Map;
        case Shop:return Track::Store;
        case Fight:return Track::Level;
        case Service:
            if(room==Room::Dojo)return Track::Dojo;
            if(room==Room::Inn)return Track::Inn;
            if(room==Room::Forge)return Track::Blacksmith;
            return Track::Silent;
        case Defeat:return Track::GameOver;
        default:return Track::Silent; // post-battle loot and victory
    }
}
constexpr Audio::Cue navigationCue(Page from,Page to){
    if(sceneFor(from)!=sceneFor(to))return Audio::Transition;
    return from==to?Audio::Click:Audio::Draw;
}

// The displayed frame stays intact while the underlying game switches pages.
// The title, combat state and inventory therefore never have to be rolled back.
struct SceneFade {
    enum Phase {Idle,Out,Black,In};
    static constexpr float outSeconds=.30f,inSeconds=.25f;
    static constexpr double musicDelay=.5;
    std::optional<double> musicStart;
    Phase phase=Idle;
    Page destination=Title;
    Track nextTrack=Track::Menu;
    float elapsed=0,brightness=1;
    bool busy()const{return phase!=Idle;}
    bool outgoing()const{return phase==Out;}
    void observe(const Journey& game){
        Page next=sceneFor(game.page);
        Track music=trackFor(game.page,game.visit.type);
        if(next==destination&&music==nextTrack)return;
        // Leaving before the delay expires cancels that song. Shared music
        // keeps its original start time, even during a second page change.
        if(music!=nextTrack)musicStart.reset();
        destination=next;nextTrack=music;phase=Out;elapsed=0;brightness=1;
    }
    static float smooth(float t){return t*t*(3-2*t);}
    void tick(float dt,Audio& audio){
        elapsed+=dt;
        if(phase==Out){
            float t=min(1.f,elapsed/outSeconds);
            brightness=1-smooth(t);
            if(audio.current!=nextTrack)audio.fade(brightness);
            if(t>=1)phase=Black;
        }else if(phase==In){
            float t=min(1.f,elapsed/inSeconds);
            brightness=smooth(t);
            if(t>=1)phase=Idle;
        }
    }
    void present(ALLEGRO_BITMAP* frame,const Viewport& view)const{
        al_clear_to_color(color(0));
        const auto tint=al_map_rgba_f(brightness,brightness,brightness,1);
        al_draw_tinted_scaled_bitmap(frame,tint,0,0,1280,720,view.dx,view.dy,1280*view.scale,720*view.scale,0);
    }
    void presented(Audio& audio,double now=al_get_time()){
        // Start the clock on the displayed black frame. The screen can
        // brighten and controls unlock independently of the music delay.
        if(phase==Black){
            if(audio.current!=nextTrack&&!musicStart){
                audio.play(Track::Silent);
                if(nextTrack!=Track::Silent)musicStart=now+musicDelay;
            }
            elapsed=0;phase=In;
        }
        if(musicStart&&now>=*musicStart){
            musicStart.reset();
            audio.play(nextTrack);
        }
    }
};
} // namespace wo
