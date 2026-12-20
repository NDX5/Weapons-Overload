#pragma once
#include "canvas.hpp"
#include "expedition.hpp"
#include <memory>
namespace wo {
// Each sheet holds four independent 3:2 CGs. Keep just the current one resident.
struct RoomArt {
    std::unique_ptr<ALLEGRO_BITMAP,decltype(&al_destroy_bitmap)> image{nullptr,al_destroy_bitmap};
    int loaded=-1;
    static int panel(Room room,int role){
        if(room==Room::Forge)return 18;
        if(room==Room::Shop)return 19;
        if(role==Vampire)return room==Room::Inn?16:17;
        return (room==Room::Inn?0:8)+role;
    }
    void draw(Room room,int role,Box dest,int tint=255){
        const int id=panel(room,role),sheet=id/4,cell=id%4;
        if(loaded!=sheet){
            static constexpr const char* files[]={"inn-1","inn-2","dojo-1","dojo-2","workshops"};
            string path="assets/events/"+string(files[sheet])+".png";
            image.reset(al_load_bitmap(path.c_str()));
            if(!image)throw std::runtime_error("Cannot load "+path);
            loaded=sheet;
        }
        const int w=al_get_bitmap_width(image.get())/2,h=al_get_bitmap_height(image.get())/2;
        // Trim the contact edge and centre-crop the wide shop background.
        float sw=min(float(w-8),(h-8)*dest.w/dest.h);
        float sh=sw*dest.h/dest.w;
        float sx=(cell%2)*w+(w-sw)/2,sy=(cell/2)*h+(h-sh)/2;
        al_draw_tinted_scaled_bitmap(image.get(),al_map_rgb(tint,tint,tint),sx,sy,sw,sh,
                                     dest.x,dest.y,dest.w,dest.h,0);
    }
};
} // namespace wo
