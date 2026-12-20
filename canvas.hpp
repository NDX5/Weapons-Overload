#pragma once
#include "battle.hpp"
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>
namespace wo {
constexpr int ink=0x0e0d11, slab=0x19181e,rail=0x37343c,dust=0xaaa5ac,white=0xf4ece4,
              muted=0x827d88,red=0xf44851,ruby=0xb32237,dim=0x53222e,light=0xff9a96,steel=0xc1c5cd;
ALLEGRO_COLOR color(int v){return al_map_rgb((v>>16)&255,(v>>8)&255,v&255);}
void fill(Box b,int v){al_draw_filled_rectangle(b.x,b.y,b.x+b.w,b.y+b.h,color(v));}
void frame(Box b,int v,float t=1){al_draw_rectangle(b.x+.5f,b.y+.5f,b.x+b.w-.5f,b.y+b.h-.5f,color(v),t);}
void line(V a,V b,int v,float t=1){al_draw_line(a.x+.5f,a.y+.5f,b.x+.5f,b.y+.5f,color(v),t);}
void outline(const Poly& p,int v,float t=1){for(size_t i=0;i<p.size();++i)line(p[i],p[(i+1)%p.size()],v,t);}
void tri(V a,V b,V c,int col){al_draw_filled_triangle(a.x,a.y,b.x,b.y,c.x,c.y,color(col));}
void diamond(V p,float n,int col){
    tri(p+V{-n,0},p+V{n,0},p+V{0,n},col);tri(p+V{-n,0},p+V{n,0},p+V{0,-n},col);
}
void corners(Box r,int col,float n=9){
    for(auto p:r.corners()){
        line(p,p+V{p.x==r.x?n:-n,0},col,2);
        line(p,p+V{0,p.y==r.y?n:-n},col,2);
    }
}
void texture(Box r,int v,int spacing=16){
    for(float y=r.y+4;y<r.y+r.h;y+=spacing)
        for(float x=r.x+4;x<r.x+r.w;x+=spacing)fill({x,y,2,2},v);
}
string num(int n){return (n<10?"0":"")+to_string(n);}
// The render target is always 1280 x 720. Mouse hit tests use its coordinates.
struct Viewport {
    float scale,dx,dy;
    Viewport(int width,int height){
        scale=min(max(width,1)/1280.f,max(height,1)/720.f);
        dx=(width-scale*1280)*.5f;dy=(height-scale*720)*.5f;
    }
    V logical(float x,float y)const{return {(x-dx)/scale,(y-dy)/scale};}
};
struct Canvas {
    ALLEGRO_BITMAP* vista=nullptr;
    bool fullscreen=false;
    static constexpr Box screenToggle{1200,15,48,44};
    std::map<int,ALLEGRO_FONT*> fonts;
    array<ALLEGRO_BITMAP*,weaponCount+1> art{};
    V mouse{};
    Canvas(){
        vista=al_load_bitmap("assets/vista.png");
        if(!vista)throw std::runtime_error("Missing assets/vista.png");
        for(int i=1;i<=weaponCount;i++){
            art[i]=al_load_bitmap(("assets/"+num(i)+".png").c_str());
            if(!art[i])throw std::runtime_error("Cannot load sprite "+num(i));
        }
    }
    ~Canvas(){al_destroy_bitmap(vista);for(auto& f:fonts)al_destroy_font(f.second);for(auto p:art)if(p)al_destroy_bitmap(p);}
    void scenery(Box dest,float scroll=0,int tint=225){
        float w=al_get_bitmap_width(vista),h=al_get_bitmap_height(vista);
        float sourceW=min(w,h*dest.w/dest.h);
        al_draw_tinted_scaled_bitmap(vista,al_map_rgb(tint,tint,tint),
            (w-sourceW)*(.65f+.35f*scroll),0,sourceW,h,dest.x,dest.y,dest.w,dest.h,0);
    }
    void windowControl(){
        Box r=screenToggle;bool hot=r.has(mouse);
        fill(r,hot?dim:slab);frame(r,hot?red:rail);
        if(fullscreen){
            frame({1218,27,16,14},white,2);fill({1213,32,17,15},hot?dim:slab);
            frame({1213,32,17,15},white,2);
        }else corners(r.pad(-13),white,6);
        if(hot){fill({1130,61,118,31},slab);frame({1130,61,118,31},rail);
            mid(1189,66,18,fullscreen?"返回視窗":"全螢幕");}
    }
    ALLEGRO_FONT* font(int size,int face=0){
        auto& f=fonts[size*10+face];if(f)return f;
        const char* files[]={"msjhbd.ttc","consolab.ttf","impact.ttf","msjh.ttc"};
        string root=std::getenv("WINDIR")?std::getenv("WINDIR"):"C:/Windows";
        f=al_load_ttf_font((root+"/Fonts/"+files[face]).c_str(),-size,ALLEGRO_TTF_NO_KERNING);
        if(!f)f=al_load_ttf_font((root+"/Fonts/msjh.ttc").c_str(),-size,0);
        if(!f)throw std::runtime_error("Cannot open Microsoft JhengHei");
        return f;
    }
    void txt(float x,float y,int s,const string& str,int col=white,int align=0,int face=0){
        al_draw_text(font(s,face),color(col),roundf(x),roundf(y),align,str.c_str());
    }
    void mid(float x,float y,int s,const string& str,int col=white,int face=0){txt(x,y,s,str,col,ALLEGRO_ALIGN_CENTER,face);}
    void end(float x,float y,int s,const string& str,int col=white,int face=0){txt(x,y,s,str,col,ALLEGRO_ALIGN_RIGHT,face);}
    void mono(float x,float y,int s,const string& str,int col=dust){txt(x,y,s,str,col,0,1);}
    void wrap(float x,float y,int s,float width,string text,int col){
        auto f=font(s,3);string row;
        for(size_t i=0;i<text.size();){
            auto k=i+1;
            while(k<text.size()&&(text[k]&0xc0)==0x80)k++;
            string ch=text.substr(i,k-i);i=k;
            if(al_get_text_width(f,(row+ch).c_str())>width){txt(x,y,s,row,col,0,3);y+=s+5;row.clear();}
            row+=ch;
        }
        txt(x,y,s,row,col,0,3);
    }
    void sprite(int id,V p,float size,float angle=0,bool flip=false){
        if(!id)return;
        auto bitmap=art[id];
        float w=al_get_bitmap_width(bitmap),h=al_get_bitmap_height(bitmap),z=size/max(w,h);
        al_draw_scaled_rotated_bitmap(bitmap,w/2,h/2,p.x,p.y,z,z,angle,flip?ALLEGRO_FLIP_HORIZONTAL:0);
    }
    void btn(Box b,const string& str,bool primary=false,int s=21,bool active=true){
        bool over=b.has(mouse)&&active;
        fill(b,active?(primary?(over?0xe5384a:0xb51d35):(over?0x39232e:0x24232b)):0x19191d);
        frame(b,over?light:primary&&active?0xe94d5d:rail);
        if(primary&&active){
            fill({b.x+1,b.y+1,3,b.h-2},0xf4515e);
            for(int i=0;i<3;i++)line({b.x+b.w-7.f-6*i,b.y+3},{b.x+b.w-16.f-6*i,b.y+b.h-3},0x962030,2);
        }
        mid(b.center().x,b.center().y-s*.52f,s,str,active?white:muted);
    }
    void logo(){
        V p{53,37};
        for(float s:{-1.f,1.f}){
            tri(p+V{21*s,-16},p+V{4*s,-4},p+V{7*s,10},red);
            tri(p+V{22*s,-6},p+V{11*s,4},p+V{7*s,16},ruby);
        }
        diamond(p,9,ink);diamond(p,6,white);
        fill({52,47,2,9},red);fill({52,18,2,9},red);
        txt(88,14,38,"WEAPONS",white,0,2);txt(88,46,16,"‹  主 選 單",light);
    }
    void head(const string& title,const string& index){
        al_clear_to_color(color(ink));
        fill({0,0,1280,3},ruby);fill({0,3,1280,71},0x141318);
        line({0,73},{1280,73},rail);
        logo();fill({248,17,1,40},rail);
        txt(275,19,32,title);end(1176,25,21,index,dust);
    }
    void field(Box b,int v=slab){
        fill(b,v);frame(b,rail);corners(b,0x59525c,7);
    }
    void meter(float x,float y,float w,float h,float part,int v){
        fill({x,y,w,h},rail);fill({x,y,roundf(w*clamp(part,0.f,1.f)),h},v);
    }
    void rosette(V p,float r){
        for(int k=0;k<32;k++){
            float ang=k*pi/16;
            V d=V{1,0}.rotate(ang);
            line(p+d*(r-((k%4)?4:11)),p+d*r,k%4?0x60303e:0xb74253,2);
        }
        for(int k=0;k<8;k++){
            V a=p+V{r-12,0}.rotate(k*pi/4),b=p+V{r-12,0}.rotate((k+1)*pi/4);
            line(a,b,0x482631);
            line(a,p+V{r-12,0}.rotate((k+3)*pi/4),0x35222a);
            diamond(a,3,0x9e3448);
        }
        al_draw_circle(p.x,p.y,r-18,color(0x45232c),1);
        al_draw_circle(p.x,p.y,r-38,color(0x39232c),1);
    }
};
} // namespace wo
