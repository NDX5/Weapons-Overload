#pragma once
#include "canvas.hpp"
#include <memory>
namespace wo {
using Bitmap=std::unique_ptr<ALLEGRO_BITMAP,decltype(&al_destroy_bitmap)>;
inline Bitmap atlas(const char* name,int width,int height){
    Bitmap bmp(al_load_bitmap(name),al_destroy_bitmap);
    if(!bmp||al_get_bitmap_width(bmp.get())!=width||al_get_bitmap_height(bmp.get())!=height)
        throw std::runtime_error(string("Invalid battle atlas: ")+name);
    return bmp;
}
inline ALLEGRO_COLOR alphaInk(int rgb,float a){
    auto c=color(rgb);return al_premul_rgba_f(c.r,c.g,c.b,clamp(a,0.f,1.f));
}
inline void shadeRect(Box r,int rgb,float a){
    al_draw_filled_rectangle(r.x,r.y,r.x+r.w,r.y+r.h,alphaInk(rgb,a));
}
struct Battlefield {
    Bitmap materials=atlas("assets/terrain.png",512,512);
    Bitmap floor{nullptr,al_destroy_bitmap};
    int lastStage=-1;
    struct Style {
        int base,side,stone,accent,light;
        float brightness;
        int width;
    };
    static Style style(const Battle& b){
        // Floor, inlaid border, masonry, trim colour, lamp colour, light, carpet width.
        static constexpr Style rooms[]={
            {0,13,0,0xb28972,0xff7d37,.76f,80},  // 灰燼迴廊
            {1,5,0,0xa49a7c,0xffb153,.82f,0},
            {2,13,2,0xb99263,0xffcc73,.47f,114},
            {11,3,7,0xb17451,0xfc5c32,.78f,0},
            {13,2,0,0xae8767,0xff5752,.59f,86},
            {5,4,5,0x98aaa0,0x56d2ea,.81f,0},
            {12,0,13,0x978188,0xa597ff,.86f,64},
            {6,4,6,0x6da7c3,0x53d6ff,.85f,0},
            {4,5,11,0xbe946b,0x46d1c4,.72f,0},
            {13,15,12,0xb5a27b,0xffcd87,.57f,0},
            {7,0,7,0xc08866,0xff843d,.76f,56},
            {8,9,8,0xa4d8ff,0x8ffcff,.50f,0},
            {5,8,8,0x86bed9,0xa4efff,.78f,68},
            {9,13,8,0xd5ecff,0x83deff,.58f,0},
            {11,10,7,0xd68758,0xff7618,.82f,0},
            {10,7,10,0xe18c59,0xff5a18,.76f,0},
            {15,10,11,0xdf7645,0xff4d1c,.99f,90},
            {12,1,0,0x9682b7,0x76e5cc,.67f,0},
            {5,12,1,0x757eab,0x588aff,.65f,0},
            {15,12,13,0xb7a5db,0xc68dfa,.91f,0},
            {15,13,2,0xffc177,0xff3046,1.f,118} // 血月鏡室
        };
        return rooms[b.bossStage?20:b.stage];
    }
    void pave(Box area,int id,float brightness,int size=128){
        int v=int(255*brightness);
        auto tint=al_map_rgb(v,v,v);
        int row=0;
        for(float y=area.y;y<area.y+area.h;y+=size,++row){
            int col=0;
            for(float x=area.x;x<area.x+area.w;x+=size,++col){
                float w=min(float(size),area.x+area.w-x),h=min(float(size),area.y+area.h-y);
                float sw=w*128/size,sh=h*128/size;
                al_draw_tinted_scaled_bitmap(materials.get(),tint,(id%4)*128+(col%2?128-sw:0),
                    (id/4)*128+(row%2?128-sh:0),sw,sh,x,y,w,h,
                    (col%2?ALLEGRO_FLIP_HORIZONTAL:0)|(row%2?ALLEGRO_FLIP_VERTICAL:0));
            }
        }
    }
    void layFloor(const Battle& b,Style s){
        // Cached once per room. Neither decoration nor particles use gameplay RNG.
        if(!floor)floor.reset(al_create_bitmap(1280,720));
        if(!floor)throw std::runtime_error("Cannot create battlefield");
        auto prev=al_get_target_bitmap();al_set_target_bitmap(floor.get());
        al_clear_to_color(color(0x0f0c15));
        pave(arena,s.base,s.brightness,144);
        for(float y:{88.f,504.f})pave({32,y,1216,44},s.side,.62f);
        for(float x:{32.f,1204.f})pave({x,88,44,460},s.side,.58f);
        frame(arena.pad(-43),0x110e15,5);
        frame(arena.pad(-44),s.accent);
        for(int i=0;i<=14;i++)for(float y:{132.f,504.f}){
            V p{80.f+80*i,y};diamond(p,6,ink);diamond(p,4,s.accent);diamond(p,2,slab);
        }
        if(s.width){
            // Rotate the runner so its embroidered edges follow the corridor.
            float w=float(s.width);
            for(int i=0;i<20;i++){
                float x=32+w/2+i*w;if(x-w/2>=1248)break;
                al_draw_tinted_scaled_rotated_bitmap_region(materials.get(),256,384,128,128,
                    al_map_rgb(155,150,152),64,64,x,318,w/128,w/128,pi*.5f,i%2?ALLEGRO_FLIP_VERTICAL:0);
            }
            for(float y:{317-w/2,318+w/2}){
                fill({32,y,1216,2},0x221015);fill({32,y+2,1216,1},s.accent);
            }
        }
        if(b.stage==4||b.bossStage){
            for(int i=0;i<6;i++)for(float x:{205.f+14*i,1075.f-14*i}){
                shadeRect({x,238,10,160},0x16111d,.29f);
                shadeRect({x,238,2,160},s.accent,.49f);
            }
        }
        if(b.stage==7||b.stage==14){
            for(int i=0;i<38;i++)fill({40.f+32*i,294,7,48},0x251714);
            for(float y:{304.f,332.f}){fill({32,y,1216,5},ink);fill({32,y,1216,2},0x79655b);}
        }
        if(b.stage==2||b.stage==16||b.stage==13||b.bossStage){
            V p=arena.center();
            for(float r:{137.f,141.f,155.f})al_draw_circle(p.x,p.y,r,alphaInk(s.accent,.6f),2);
            for(int k=0;k<24;k++){
                V d=V{1,0}.rotate(k*pi/12);
                auto q=p+d*148;diamond(q,k%3?3:6,s.accent);
                if(k%3==0)line(p+d*137,p+d.rotate(3*pi/4)*137,s.accent);
            }
        }
        for(int i=0;i<8;++i){
            float d=i*6.f;
            for(float y:{88+d,542-d})shadeRect({32,y,1216,6},0x0c0912,.52f-.06f*i);
            for(float x:{32+d,1242-d})shadeRect({x,88+d,6,460},0x0c0912,.52f-.06f*i);
        }
        for(auto wall:b.world().walls){
            for(int i=1;i<=6;i++)shadeRect(wall.pad(3.f*i),0x080610,.115f);
            shadeRect({wall.x+8,wall.y+13,wall.w,wall.h},0x090810,.43f);
        }
        al_set_target_bitmap(prev);
        lastStage=b.bossStage?20:b.stage;
    }
    void ground(const Battle& b,float clock){
        auto s=style(b);
        if(lastStage!=(b.bossStage?20:b.stage))layFloor(b,s);
        al_draw_bitmap(floor.get(),0,0,0);
        bool cold=b.world().climate==Cold,hot=b.world().climate==Hot;
        for(int i=0;i<(cold||hot?100:35);i++){
            float y=fmodf(i*131.f+clock*(12+i%34),460.f);
            float x=32+fmodf(i*137.f+18*sinf(i+clock)+66,1216.f);
            int tone=cold?0xcde8ff:hot?0xff9039:s.light;
            float sz=i%3?1.f:2.f;
            shadeRect({roundf(x),roundf(cold?88+y:548-y),sz,sz},tone,.4f+.24f*sinf(clock*3+i));
        }
    }
    void lamp(V p,Style s,float clock){
        float pulse=sinf(clock*7+p.x)+sinf(clock*12+p.y);
        for(int i=1;i<=6;i++)al_draw_filled_circle(p.x,p.y,5*i+pulse,alphaInk(s.light,.072f));
        diamond(p,12,ink);diamond(p,10,s.accent);diamond(p,8,slab);
        fill({p.x-3,p.y,6,8},0x47332e);
        fill({p.x-6,p.y,12,3},s.accent);
        for(int j=-2;j<=2;++j){
            float h=roundf(11-abs(j)*3+2*sinf(clock*9+p.x+j)+pulse);
            fill({p.x+j*2-1,p.y-h,2,h},s.light);
        }
        fill({p.x-2,p.y-6,4,6},0xfff1cb);
        fill({p.x+1,p.y-17-pulse,2,3},s.light);
    }
    void wall(Box w,Style s,int stage,float clock){
        bool tall=w.h>w.w;
        fill(w,0x0b0910);pave(w.pad(-3),s.stone,.96f,96);
        shadeRect({w.x+2,w.y+w.h-12,w.w-4,10},0x0b0811,.66f);
        frame({w.x+2,w.y+2,w.w-4,w.h-13},s.accent,2);
        frame({w.x+5,w.y+5,w.w-10,w.h-19},0x221d25,2);
        for(float k=32;k<(tall?w.h:w.w)-16;k+=32){
            if(tall)shadeRect({w.x+4,w.y+k,w.w-8,2},ink,.74f);
            else shadeRect({w.x+k,w.y+4,2,w.h-16},ink,.74f);
        }
        for(float x:{w.x+7,w.x+w.w-7})for(float y:{w.y+7,w.y+w.h-15}){
            diamond({x,y},4,ink);diamond({x,y},2,s.accent);
        }
        V p=w.center()+V{0,-4};
        if((stage==9||stage==17)&&tall){
            fill({p.x-4,p.y-25,8,54},ink);fill({p.x-13,p.y-13,26,8},ink);
            fill({p.x-2,p.y-23,4,50},s.accent);fill({p.x-11,p.y-11,22,4},s.accent);
            diamond(p+V{0,-9},5,slab);diamond(p+V{0,-9},3,s.light);
        }else if(stage==7){
            for(int j=-1;j<=1;++j){
                V a=p+V{float(j*9),10.f};
                V tip=a+V{float(j*6),j?-22.f:-34.f};
                tri(a-V{6,0},a+V{6,0},tip,0x236193);
                tri(a-V{6,0},a,tip,0x87e4ff);
            }
        }else if(max(w.w,w.h)>134){
            V off=tall?V{0,w.h*.31f}:V{w.w*.31f,0};
            lamp(p-off,s,clock);lamp(p+off,s,clock);
            diamond(p,10,ink);diamond(p,8,s.accent);diamond(p,5,slab);
        }else lamp(p,s,clock);
    }
    void occlude(const Battle& b,float clock){
        // Fog is opaque. No world-map texture or path preview belongs behind a wall.
        V eye=b.pl.p;const auto& m=b.world();auto rays=m.visible(eye);
        for(size_t i=0;i<rays.size();++i){
            V p=rays[i],q=rays[(i+1)%rays.size()];
            V u=eye+(p-eye)*(3000/dist(eye,p)),v=eye+(q-eye)*(3000/dist(eye,q));
            tri(p,q,u,0);tri(q,u,v,0);
        }
        for(auto w:m.walls){
            if(std::any_of(rays.begin(),rays.end(),[&](V p){return w.pad(.1f).has(p);}))
                wall(w,style(b),b.stage,clock);
        }
        frame(arena,rail);corners(arena,style(b).accent,14);
    }
};
} // namespace wo
