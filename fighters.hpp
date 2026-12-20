#pragma once
#include "terrain.hpp"
#include "lobby.hpp"
namespace wo {
struct Fighters {
    Bitmap sheet=atlas("assets/actors.png",1792,1152);
    static constexpr int cultist=9,knight=10,raven=11;
    static int kind(const Battle& b,int index){
        if(index<0)return b.pl.role;
        const auto& e=b.foes[index];
        if(e.boss)return b.mirror.role;
        return e.armored?knight:((index+b.stage)%2?raven:cultist);
    }
    static V origin(V p){
        return {roundf(clamp(p.x,arena.x+19,arena.x+arena.w-19)),roundf(clamp(p.y,arena.y+39,arena.y+arena.h-16))};
    }
    static int tone(const Enemy& e){return e.boss?goldInk:e.armored?shellInk:red;}
    static bool visible(const Battle& b,const Enemy& e){
        return !e.fled&&(e.active()||e.pose.hurt>0)&&b.world().sees(b.pl.p,e.p,b.sight());
    }
    static float hurtAge(const Pose& pose){return Pose::hitTime-pose.hurt;}
    static bool bow(int w){return isBow(w);}
    static bool ranged(int w){
        return bow(w)||w==24||w==42||w==45||w==59||w==71||w==84||w==95;
    }
    static bool thrust(int id,int w){
        return ranged(w)||w==8||w==9||w==20||w==22||w==39||
               w==52||w==56||w==70||w==74||w==78||w==92||w==94||
               (!w&&(id==Rogue||id==Swordsman||id==Ranger||id==Elf));
    }
    static int frameFor(int id,const Pose& pose,const Effect* strike,float distance){
        float age=hurtAge(pose);
        if(age>=0&&age<.15f)return 12;
        if(strike){
            float t=strike->progress();
            if(t<.23f)return 9;
            if(t<.49f)return thrust(id,strike->weapon)?13:10;
            if(t<.78f)return 11;
        }
        if(distance>=0)return 1+int(distance/Pose::frameDistance)%8;
        return 0;
    }
    void blit(int id,Facing dir,int frame,V p,ALLEGRO_COLOR tint){
        int view=dir==Facing::Left?1:int(dir),row=id*3+view;
        al_draw_tinted_bitmap_region(sheet.get(),tint,64*(frame+row/18*14),64*(row%18),
            64,64,roundf(p.x)-32,roundf(p.y)-42,dir==Facing::Left?ALLEGRO_FLIP_HORIZONTAL:0);
    }
    static void mirror(V p,float clock){
        p.y-=10;
        for(int k=0;k<12;++k){
            V q=p+V{21,0}.rotate(k*pi/6);q.y=p.y+1.45f*(q.y-p.y);
            diamond(q,k%3?3:6,0x9b6744);diamond(q,k%3?2:4,goldInk);
        }
        for(int i=-18;i<=18;i++){
            float y=roundf(sqrtf(1-i*i/324.f)*25);
            fill({p.x+i,p.y-y,1,2*y+1},0x99603d);
            if(y>3)fill({p.x+i,p.y-y+2,1,2*y-3},0x282034);
            if(y>7)fill({p.x+i,p.y-y+5,1,2*y-9},0x523d61);
        }
        line(p+V{-12,6},p+V{5,-19},0xdad2ea,3);line(p+V{-8,9},p+V{9,-16},0xaaa1bf);
        diamond(p+V{0,-25},6,goldInk);diamond(p+V{0,-25},4,ruby);
        diamond(p+V{8,-4},3+sinf(clock*3),white);
    }
    static void impact(V p,float age,int col){
        float t=age/.19f;if(t<0||t>=1)return;
        for(int k=0;k<9;++k){
            V d=V{1,0}.rotate(k*2*pi/9+.23f);
            V q=p+d*(7+t*(k%2?26:19)),n={-d.y,d.x};
            float r=(1-t)*3;
            tri(q+n*r,q-n*r,q+d*(r*4),k%2?col:white);
        }
    }
    void body(const Battle& b,int index,float clock){
        bool player=index<0;
        const Enemy* e=player?nullptr:&b.foes[index];
        int id=kind(b,index),col=player?white:tone(*e);
        V base=origin(player?b.pl.p:e->p);
        const Pose& pose=player?b.pl.pose:e->pose;
        bool walking=player?!b.walking.nodes.empty():b.movingFoe.index==index;
        float distance=walking?(player?b.walked:b.movingFoe.travelled):-1;
        Facing dir=pose.direction;
        if(!walking&&e&&e->aware)dir=facing(b.pl.p-e->p,dir);
        const auto& fx=b.fx;
        const Effect* attack=fx.left>0&&fx.attacker==index?&fx:nullptr;
        auto frame=frameFor(id,pose,attack,distance);
        V p=base;
        if(attack){
            float t=fx.progress();
            V d=fx.b-fx.a;
            dir=facing(d,dir);
            static constexpr float stride[]={10,12,7,8,6,13,14,8,11,8,7,12};
            float force=stride[id];
            if(fx.mode==Charge)force+=4;
            float drive=t<.22f?-4*sinf(t*pi/.44f):t<.36f?-4+(force+4)*(t-.22f)/.14f:
                force*max(0.f,1-(t-.36f)/.43f);
            p=p+d*(drive/max(1.f,d.norm()));
            if((id==Wolf||id==raven||id==Rogue)&&t<.59f)p.y-=5*sinf(t*pi/.59f);
        }
        float age=hurtAge(pose);
        bool hurt=age>=0&&pose.hurt>0;
        if(hurt)p=p+pose.recoil*(sinf(age*pi/Pose::hitTime)*9);
        float fade=!player&&e->hp<=0?clamp(pose.hurt/.12f,0.f,1.f):1.f;
        V foot=base+V{0,13};
        al_draw_filled_ellipse(foot.x,foot.y,19,6,alphaInk(0x080510,.86f*fade));
        al_draw_ellipse(foot.x,foot.y,18,5,alphaInk(col,.88f*fade),2);
        if(player){
            V mark=p+V{0,-46+roundf(sinf(clock*3))};
            if(mark.y<arena.y+7)mark=foot+V{0,10};
            diamond(mark,7,ink);diamond(mark,5,white);diamond(mark,2,ruby);
        }
        if(e&&e->boss&&b.mirror.first){
            mirror(p,clock);if(hurt)impact(p,age,goldInk);return;
        }
        bool hovering=id==Vampire||id==Elf;
        if(!walking&&!hurt&&!attack&&hovering)p.y-=1+roundf(1.5f*sinf(clock*3+id));
        int tint=e&&e->boss?0xffc388:0xffffff;
        if(hurt&&age<.13f)tint=0xff504e;
        blit(id,dir,frame,p,alphaInk(tint,fade));
        if(hurt){
            if(age<.07f){
                al_set_blender(ALLEGRO_ADD,ALLEGRO_ONE,ALLEGRO_ONE);
                blit(id,dir,frame,p,alphaInk(0xffc9b4,.8f));
                al_set_blender(ALLEGRO_ADD,ALLEGRO_ONE,ALLEGRO_INVERSE_ALPHA);
            }
            impact(p+V{0,-8},age,red);
        }
        if((e&&e->guard>0)||(player&&!b.pl.guards.empty())){
            V g=base+V{-16,4};
            diamond(g,9,ink);diamond(g,7,goldInk);diamond(g,5,0x583d27);
            fill({g.x-1,g.y-4,2,8},goldInk);fill({g.x-3,g.y-2,6,2},goldInk);
        }
    }
    void action(Canvas& c,const Battle& b){
        const Effect& fx=b.fx;
        if(fx.left<=0||!b.world().sees(b.pl.p,fx.a,b.sight()))return;
        V a=origin(fx.a)+V{0,-10},q=origin(fx.b)+V{0,-10},d=q-a;
        float length=max(1.f,d.norm()),angle=atan2f(d.y,d.x);
        V dir=d*(1/length),n={-dir.y,dir.x};
        int id=kind(b,fx.attacker),w=fx.weapon;
        int col=fx.foe?0xff6254:id==Elf?0x8bffff:id==Vampire?0xff3354:id==Merchant?goldInk:0xffecd2;
        int side=fx.hand==Left?-1:1;
        float age=fx.duration()-fx.left,contact=Effect::impact;
        float swing=clamp((age-.062f)/.15f,0.f,1.f);
        bool shot=fx.mode==Toss||ranged(w);
        if(shot){
            float f=clamp((age-.055f)/.1f,0.f,1.f);
            V tip=a+d*f;
            if(fx.mode!=Toss&&age<.29f)c.sprite(w,a+dir*17,31,angle+.78f);
            if(f<1){
                if(f>0)line(tip-dir*min(26.f,length*f),tip,col,3);
                if(fx.mode==Toss)c.sprite(w,tip,32,angle+8*f);
                else if(bow(w))c.sprite(17,tip,26,angle+.78f);
                else{diamond(tip,9,col);diamond(tip,5,white);}
            }
        }else if(age<.31f){
            bool stab=thrust(id,w);
            float spin=stab?0:side*(-1.44f+2.35f*swing);
            V axis=dir.rotate(spin);
            V grip=a+axis*(11+11*sinf(swing*pi))+n*(side*3.f);
            if(w)c.sprite(w,grip+axis*11,b.c[w].two()?45:33,angle+spin+pi/4);
            if(age>.087f&&age<.25f){
                if(stab){
                    V tip=a+d*min(1.f,(age-.087f)/.068f);
                    tri(a+n*3,a-n*3,tip,col);line(a,tip,white,1);
                }else{
                    int streaks=id==Wolf||id==raven?3:id==Swordsman||id==Rogue?2:1;
                    for(int k=0;k<streaks;k++){
                        float r=max(18.f,length-6*k);
                        for(int j=0;j<15;++j){
                            float f=j/15.f;
                            V l=dir.rotate(spin-side*(1-f)*1.5f);
                            V next=dir.rotate(spin-side*(1-f-1/15.f)*1.5f);
                            V u=a+l*r,v=a+next*r;
                            line(u,v,f>.55f?white:col,1+(streaks>1?1:4)*sinf(f*pi));
                        }
                    }
                }
            }
        }
        if(age>=contact){
            float t=(age-contact)/(fx.duration()-contact);
            V label=fx.label=="閃過"?origin(b.pl.p):q;
            // Leave the intention strip, head and health bar legible at impact.
            float x=clamp(label.x,85.f,1195.f);
            float y=label.y>=195?max(92.f,label.y-85-t*24):label.y+73+t*16;
            float w=al_get_text_width(c.font(23),fx.label.c_str())+10.f;
            shadeRect({x-w/2,y-2,w,27},ink,.79f);
            c.mid(x,y,23,fx.label,fx.foe?light:white);
        }
    }
    vector<int> drawActors(Canvas& c,const Battle& b,float clock){
        vector<int> order{-1};
        for(int i=0;i<int(b.foes.size());++i)if(visible(b,b.foes[i]))order.push_back(i);
        auto centre=[&](int i){return i<0?b.pl.p:b.foes[i].p;};
        std::stable_sort(order.begin(),order.end(),[&](int a,int z){return centre(a).y<centre(z).y;});
        for(int i:order)body(b,i,clock);
        action(c,b);
        return order;
    }
    static Box weaponBadge(V p,const vector<Box>& occupied){
        // Check both sides first, then shift vertically in a crowd. Stay inside the arena.
        constexpr float size=44;
        Box best{};float least=size*size+1;
        for(float dy:{0.f,48.f,-48.f,76.f,-76.f})for(float dx:{29.f,-29.f-size}){
            Box r{p.x+dx,clamp(p.y-33+dy,arena.y+4,arena.y+arena.h-size-4),size,size};
            if(r.x<arena.x+4||r.x+size>arena.x+arena.w-4)continue;
            float blocked=0;
            for(auto o:occupied){
                float w=min(r.x+size,o.x+o.w)-max(r.x,o.x);
                float h=min(r.y+size,o.y+o.h)-max(r.y,o.y);
                if(w>0&&h>0)blocked+=w*h;
            }
            if(!blocked)return r;
            if(!best.w||blocked<least){best=r;least=blocked;}
        }
        return best;
    }
    // Only actors admitted by the original visibility check receive HUD labels.
    void drawLabels(Canvas& c,const Battle& b,vector<int> order,int hover,bool dragging=false){
        if(hover>=0){
            auto it=std::find(order.begin(),order.end(),hover);
            if(it!=order.end())std::rotate(it,it+1,order.end());
            else hover=-1;
        }
        vector<Box> occupied;
        for(int i:order){
            V p=origin(i<0?b.pl.p:b.foes[i].p);occupied.push_back({p.x-18,p.y-39,36,59});
        }
        for(int i:order)if(i>=0&&b.foes[i].active()){
            const auto& e=b.foes[i];V p=origin(e.p);int col=tone(e);
            if(hover==i)corners({p.x-22,p.y-40,44,59},0xffb064,8);
            float bar=min(540.f,p.y+21);
            fill({p.x-22,bar-1,44,6},ink);c.meter(p.x-21,bar,42,4,float(e.hp)/max(1,e.maxhp),col);
            string label;
            for(auto x:e.plan){if(!label.empty())label+=" › ";label+=intentNames[x];}
            if(e.status.burn)label+="  炎";
            if(e.status.blind)label+="  盲";
            if(e.stun)label="暈眩";
            if(e.escaping)label="即將逃脫";
            if(e.status.slow)label+=label.empty()?"遲緩":"  遲緩";
            if(label.empty())label=e.boss&&b.mirror.first?"鏡子":"待機";
            float w=al_get_text_width(c.font(17),label.c_str())+18.f;
            float x=clamp(p.x-w/2,36.f,1244-w);
            Box tag{x,clamp(p.y-68,92.f,517.f),w,24};
            for(float y:{p.y-68,p.y+29,p.y-96,p.y+57,p.y-124,p.y+85}){
                if(y<90||y>521)continue;
                auto overlap=[&](Box o){return x<o.x+o.w&&x+w>o.x&&y<o.y+o.h&&y+24>o.y;};
                if(std::none_of(occupied.begin(),occupied.end(),overlap)){tag.y=y;break;}
            }
            occupied.push_back(tag.pad(2));
            shadeRect(tag,ink,.94f);fill({tag.x,tag.y,3,24},col);
            c.mid(tag.x+w/2+1,tag.y+3,17,label,e.boss?goldInk:e.armored?0xa4d9ff:light);
        }
        if(hover<0)return;
        const auto& e=b.foes[hover];
        int id=e.equipped();
        if(!id||(e.boss&&b.mirror.first))return;
        if(dragging)occupied.push_back({c.mouse.x+12,c.mouse.y-29,36,36});
        Box r=weaponBadge(origin(e.p),occupied);
        shadeRect(r,ink,.95f);frame(r,0x514750);corners(r,b.c[id].color(),5);
        c.sprite(id,r.center(),36);
    }
    static void damageFrame(const Player& pl){
        float age=hurtAge(pl.pose);if(age<0||pl.pose.hurt<=0)return;
        float power=.8f*powf(1-age/Pose::hitTime,1.4f);
        // One decaying pulse. Four disjoint strips keep the corners even.
        for(int i=0;i<20;i++){
            float k=4.f*i,a=power*(1-i/20.f)*(1-i/20.f);
            for(float y:{k,716-k})shadeRect({k,y,1280-2*k,4},0xff102e,a);
            for(float x:{k,1276-k})shadeRect({x,k+4,4,712-2*k},0xff102e,a);
        }
    }
};
} // namespace wo
