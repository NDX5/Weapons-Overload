#pragma once
#include <allegro5/allegro_audio.h>
#include "world.hpp"
namespace wo {
enum class Track {Menu,Select,Map,GameOver,Dojo,Inn,Store,Level,Blacksmith,Silent};
struct Audio {
    static constexpr int rate=22050;
    static constexpr array<const char*,int(Track::Silent)> files{
        "assets/music/mainmenu.mp3","assets/music/select character.mp3",
        "assets/music/map.mp3","assets/music/gameover.mp3",
        "assets/music/dojo.mp3","assets/music/inn.mp3",
        "assets/music/store.mp3","assets/music/level.mp3",
        "assets/music/blacksmith.mp3"
    };
    enum Cue {Click,Draw,Defeat,Clear,Chime,Transition,Step,EnemyStep,Hit,Blocked,Partial,Miss,Count};
    array<vector<short>,Count> pcm;
    array<ALLEGRO_SAMPLE*,Count> samples{};
    struct Song {
        vector<short> pcm;
        ALLEGRO_SAMPLE* sample=nullptr;
    };
    array<Song,files.size()> songs;
    ALLEGRO_SAMPLE_INSTANCE* song=nullptr;
    Track current=Track::Silent;
    int musicVolume=0;
    float envelope=1;
    // Short, deterministic one-shots. Noise and pitch variation are independent
    // of the combat RNG, and the mixer only needs to play a finished sample.
    void generateCombat(){
        std::mt19937 rng(81643);
        auto wave=[](double cycles){return sin(2*pi*cycles);};
        auto pulse=[](double t,double attack,double decay){
            return t<=0?0.:(1-exp(-t/attack))*exp(-t/decay);
        };
        auto synthesize=[&](Cue cue,double seconds,double level,auto synth){
            auto& out=pcm[cue];out.resize(size_t(seconds*rate));
            double low=0,mid=0,high=0;
            for(size_t i=0;i<out.size();++i){
                double t=i/double(rate),white=(rng()/double(rng.max()))*2-1;
                low+=.07*(white-low);mid+=.31*(white-mid);high+=.81*(white-high);
                double value=synth(t,low,mid-low,high-mid);
                out[i]=short(level*tanh(value)*min(1.,(seconds-t)*180));
            }
        };
        // Heel, sole and a little grit on the stone floor.
        for(Cue cue:{Step,EnemyStep}){
            bool heavy=cue==EnemyStep;
            synthesize(cue,heavy?.164:.132,heavy?18400:16300,[&](double t,double lo,double body,double grit){
                double f=heavy?79:116;
                double heel=pulse(t,.001,.024)*(wave(f*t+1.85*(1-exp(-89*t)))+.55*wave(f*1.67*t)+1.52*lo);
                double sole=pulse(t-.034,.002,.024)*(.52*wave(f*1.19*t)+1.18*body+.32*grit);
                double scuff=pulse(t,.003,.039)*(.65*grit+.54*body);
                return heel+sole+scuff+(heavy?.22*wave(620*t)*pulse(t-.012,.001,.047):0.);
            });
        }
        // A brief crack followed by a descending, low impact.
        synthesize(Hit,.252,29100,[&](double t,double lo,double body,double grit){
            double thump=wave(74*t+3.55*(1-exp(-73*t)))+.47*wave(142*t+.65*(1-exp(-68*t)));
            return pulse(t,.0006,.055)*(thump+.92*lo)
                 + pulse(t,.0003,.014)*(2.2*body+2.1*grit)
                 + pulse(t-.022,.0015,.036)*(1.1*body+.38*wave(317*t));
        });
        // Inharmonic ringing modes keep shield contact distinct from a hit.
        synthesize(Blocked,.44,25500,[&](double t,double,double body,double grit){
            double ring=.52*wave(927*t)+.36*wave(1429*t)+.26*wave(2123*t)
                       +.13*wave(3187*t)+.12*wave(933*t);
            return pulse(t,.00045,.098)*ring
                 + pulse(t,.00025,.014)*(2*grit+.9*body+.6*wave(4330*t))
                 + pulse(t,.001,.049)*.69*wave(263*t);
        });
        pcm[Partial]=pcm[Blocked];
        for(size_t i=0;i<pcm[Partial].size();i++)
            pcm[Partial][i]=short(.54*pcm[Blocked][i]+(i<pcm[Hit].size()?.56*pcm[Hit][i]:0));
        // Wind, without a contact transient.
        synthesize(Miss,.235,26000,[&](double t,double lo,double body,double grit){
            double u=t/.235,swell=wave(.5*u);
            return swell*swell*(1.1*lo+(.98-.7*u)*body+.33*(1-u)*grit
                                +.066*wave(630*t-905*t*t));
        });
    }
    void generate(){
        generateCombat();
        std::mt19937 rng(783);
        constexpr double secs[]={.08,.21,.18,.75,.36,.48};
        constexpr double freq[]={702,370,195,523,784,110};
        for(int k=Click;k<=Transition;k++){
            for(int i=0;i<int(rate*secs[k]);i++){
                double t=i/double(rate),u=t/secs[k],w=2*pi*freq[k]*t;
                double n=double(rng()%2000)/1000-1;
                double v=sin(w)+.28*sin(w*2.01);
                if(k==Draw||k==Defeat)v=.5*sin(w*(1.4-.5*u))+.2*n;
                if(k==Clear||k==Chime)v=(sin(w)+sin(w*1.25)+sin(w*1.5))*.4;
                v*=min(1.,t*500)*exp(-5*u);
                if(k==Transition){
                    // A low strike, then a brighter metal ring as the scene closes.
                    const double age=max(0.,t-.073);
                    double body=(.72*sin(w*(1.55-.76*u))+.24*sin(w*2.04))*exp(-10*t);
                    double ring=(.39*sin(2*pi*660*age)+.25*sin(2*pi*990*age)+.11*sin(2*pi*1584*age))
                                *min(1.,age*170)*exp(-8*age);
                    v=(body+ring+.16*n*exp(-45*t))*min(1.,t*310)*min(1.,(1-u)*12);
                }
                pcm[k].push_back(short(15500*v));
            }
        }
    }
    template<class Decoder>bool init(int gain,Decoder& decoder){
        if(!al_install_audio()||!al_reserve_samples(12))return false;
        generate();
        for(int k=0;k<Count;k++){
            samples[k]=al_create_sample(pcm[k].data(),pcm[k].size(),rate,ALLEGRO_AUDIO_DEPTH_INT16,ALLEGRO_CHANNEL_CONF_1,false);
            if(!samples[k])return false;
        }
        // Keep decoded stereo data resident so no file IO interrupts the fade.
        bool complete=true;
        for(size_t k=0;k<songs.size();++k){
            auto& s=songs[k];unsigned hz,channels;
            if(decoder.read(files[k],s.pcm,hz,channels)){
                s.pcm.shrink_to_fit();
                s.sample=al_create_sample(s.pcm.data(),s.pcm.size()/channels,hz,ALLEGRO_AUDIO_DEPTH_INT16,
                                          channels==1?ALLEGRO_CHANNEL_CONF_1:ALLEGRO_CHANNEL_CONF_2,false);
            }
            if(!s.sample){std::cerr<<"Cannot decode "<<files[k]<<"\n";complete=false;}
        }
        volume(gain);
        return play(Track::Menu)&&complete;
    }
    float gain()const{return musicVolume*.009f*envelope;}
    void volume(int value){
        if(musicVolume==value)return;
        musicVolume=clamp(value,0,100);
        if(song)al_set_sample_instance_gain(song,gain());
    }
    void fade(float scale){
        envelope=clamp(scale,0.f,1.f);
        if(song)al_set_sample_instance_gain(song,gain());
    }
    bool play(Track next){
        if(next==current){fade(1);return next==Track::Silent||song;}
        if(song){al_destroy_sample_instance(song);song=nullptr;}
        current=next;envelope=1;
        if(next==Track::Silent)return true;
        auto* sample=songs[int(next)].sample;
        if(!sample)return false;
        song=al_create_sample_instance(sample);
        if(!song||!al_attach_sample_instance_to_mixer(song,al_get_default_mixer()))return false;
        al_set_sample_instance_playmode(song,next==Track::GameOver?ALLEGRO_PLAYMODE_ONCE:ALLEGRO_PLAYMODE_LOOP);
        al_set_sample_instance_gain(song,gain());
        return al_play_sample_instance(song);
    }
    void cue(Cue c,int v,float speed=1,float pan=0){
        if(v>0&&samples[c])al_play_sample(samples[c],v*.008f,pan,speed,ALLEGRO_PLAYMODE_ONCE,nullptr);
    }
    ~Audio(){
        if(song)al_destroy_sample_instance(song);
        if(al_is_audio_installed())al_stop_samples();
        for(auto p:samples)if(p)al_destroy_sample(p);
        for(auto& s:songs)if(s.sample)al_destroy_sample(s.sample);
        if(al_is_audio_installed())al_uninstall_audio();
    }
};
} // namespace wo
