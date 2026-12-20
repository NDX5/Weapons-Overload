// Offline importer for the three 3-view character sheets and a 4x4 material sheet.
// From the game directory: atlas.exe <folder containing gen0.png ... gen3.png>
#include <allegro5/allegro.h>
#include <allegro5/allegro_image.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <stdexcept>
using namespace std;
using Pixel=ALLEGRO_COLOR;
using Tile=array<array<Pixel,64>,64>;
constexpr int poses=14;
ALLEGRO_BITMAP *load(string path){
    auto bmp=al_load_bitmap(path.c_str());
    if(!bmp)throw runtime_error("Unable to load "+path);
    return bmp;
}
Pixel sample(ALLEGRO_BITMAP* src,float x,float y,float dx,float dy){
    // Area samples preserve thin bright seams on the original armour.
    Pixel p{};
    for(int i=0;i<5;i++)for(int j=0;j<5;j++){
        auto q=al_get_pixel(src,int(x+dx*(i+.5f)/5),int(y+dy*(j+.5f)/5));
        p.r+=q.r;p.g+=q.g;p.b+=q.b;p.a+=q.a;
    }
    if(p.a<11)return {};
    auto scale=[&](float v){return clamp((v/p.a-.16f)*1.14f+.16f,0.f,1.f);};
    return al_map_rgb_f(scale(p.r),scale(p.g),scale(p.b));
}
Tile extract(ALLEGRO_BITMAP* src,int id,int view){
    int row=id%4,top=1448,bottom=0,left=1086,right=0;
    int cut[3][5]={{0,356,717,1060,1448},{0,355,720,1084,1448},{0,362,721,1085,1448}};
    for(int y=cut[id/4][row];y<cut[id/4][row+1];y++)
        for(int x=view*362;x<(view+1)*362;x++)
            if(al_get_pixel(src,x,y).a>.8f){
                top=min(top,y);left=min(left,x);right=max(right,x);bottom=max(bottom,y);
            }
    if(bottom-top<200||right-left<75)throw runtime_error("Invalid cell");
    int height[]={53,50,48,51,54,46,52,51,51,49,54,48};
    float step=float(bottom-top+1)/height[id];
    int width=lround((right-left+1)/step);
    int anchor=32-width/2;
    if(view==1&&id==0)anchor-=3; // the plume trails behind the helmet
    Tile a{};
    for(int y=0;y<height[id];y++)for(int x=0;x<width;x++)
        a[57-height[id]+y][anchor+x]=sample(src,left+x*step,top+y*step,step,step);
    return a;
}
Pixel shade(Pixel c,float f){
    return al_map_rgb_f(c.r*f,c.g*f,c.b*f);
}
// Poses 0 rest, 1-8 stride, 9 draw back, 10 extension, 11 follow through,
// 12 flinch, 13 low thrust. Draw legs behind the coat, then arms over it.
Tile frame(const Tile& a,int id,int view,int pose){
    bool side=view==1,walking=pose>=1&&pose<=8;
    bool wind=pose==9,swipe=pose==10,follow=pose==11,hit=pose==12,thrust=pose==13;
    int step=walking?pose-1:0;
    constexpr int reach[]={0,3,5,3,0,-3,-5,-3},lift[]={3,2,0,0,0,0,0,2};
    int stride=walking?reach[step]:swipe||thrust?4:wind||follow?2:0;
    int bob=walking?-(step%4==0?2:step%2):hit?3:wind?2:swipe?-1:thrust?1:0;
    int lean=side?(wind?-3:hit?-4:swipe||thrust?4:follow?2:walking?1:0):
             (hit?-2:wind?2:swipe?-2:walking?stride/4:0);
    int boot=id==7||id==3?52:id==0||id==6?46:49;
    Tile out{};
    auto set=[&](int x,int y,Pixel c){if(x>=0&&x<64&&y>=0&&y<64&&c.a>.5f)out[y][x]=c;};
    for(int leg=0;leg<2;leg++){
        int high=walking?lift[(step+leg*4)%8]:0;
        int fwd=leg?stride:-stride;
        int dx=side?fwd:0;
        int dy=side?-high:(view==2?-fwd:fwd)/3-high;
        // In profile the rear foot is normally occluded by the near boot.
        for(int y=boot-3;y<57;y++)for(int x=0;x<64;x++){
            if(!side&&int(x>=32)!=leg)continue;
            Pixel c=a[y][x];if(!c.a)continue;
            if(side&&leg==0)c=shade(c,.53f);
            set(x+dx,y+dy,c);
        }
    }
    // Rigid overlapping upper body, hip and coat layers keep the pixel grid.
    for(int y=0;y<boot;y++)for(int x=0;x<64;x++){
        int sx=lean,sy=bob;
        if(y>=40){sx=lean/2;sy=max(-1,bob);}
        if(y>=boot-2)sx=0;
        if(side&&walking&&x<27&&y>32)sx-=1+abs(stride)/3;
        if(!side&&walking&&abs(x-32)>=9&&y>=31&&y<=42)
            sy+=(x>32?stride:-stride)/3;
        set(x+sx,y+sy,a[y][x]);
    }
    if(side&&walking&&stride){
        // Near sleeve swings opposite the near leg.
        for(int y=31;y<=41;y++)for(int x=29;x<=36;x++)
            set(x+lean-stride/2,y+bob,a[y][x]);
    }
    if((wind||swipe||follow||thrust||hit)&&view!=2){
        // Jointed bracer. Its distal segment meets the weapon at the grip.
        int sx=side?33:41,sy=30,ex=side?36:44,ey=35;
        int hx=side?47:45,hy=thrust?34:30;
        if(wind){ex=side?27:43;ey=28;hx=side?25:44;hy=20;}
        if(follow){hx=side?44:27;hy=39;ex=side?40:39;}
        if(hit){hx=side?37:34;hy=33;}
        auto joint=[&](int x,int y,int r,Pixel color){
            for(int k=-r;k<=r;k++)for(int j=-r;j<=r;j++)
                if(abs(k)+abs(j)<=r+1)set(x+j,y+k,color);
        };
        Pixel edge=al_map_rgb(15,12,20),metal=al_map_rgb(146,141,151);
        for(int r:{4,3}){
            for(int k=0;k<=10;k++){
                joint(sx+(ex-sx)*k/10,sy+(ey-sy)*k/10,r,r==4?edge:shade(metal,.52f));
                joint(ex+(hx-ex)*k/10,ey+(hy-ey)*k/10,r,r==4?edge:metal);
            }
        }
        joint(hx,hy,3,edge);joint(hx,hy-1,2,al_map_rgb(219,212,215));
        set(hx-1,hy-2,al_map_rgb(255,248,233));
    }
    // Close single-pixel seams, then keyline the silhouette.
    Tile ink=out;
    for(int y=1;y<63;y++)for(int x=1;x<63;x++)if(!out[y][x].a){
        if(out[y][x-1].a||out[y][x+1].a||out[y-1][x].a||out[y+1][x].a)
            ink[y][x]=al_map_rgb(12,9,16);
    }
    return ink;
}
int main(int argc,char** argv){
    if(argc!=2||!al_init()||!al_init_image_addon())return 1;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    string base=string(argv[1])+"/gen";
    auto sprites=al_create_bitmap(64*poses*2,64*18);
    al_set_target_bitmap(sprites);al_clear_to_color(al_map_rgba(0,0,0,0));
    for(int sheet=0;sheet<3;sheet++){
        auto src=load(base+to_string(sheet)+".png");
        for(int n=0;n<12;n++){
            int id=sheet*4+n/3,view=n%3,row=id*3+view;
            Tile body=extract(src,id,view);
            for(int pose=0;pose<poses;pose++){
                Tile result=frame(body,id,view,pose);
                for(int y=0;y<64;y++)for(int x=0;x<64;x++)
                    if(result[y][x].a)al_put_pixel((pose+row/18*poses)*64+x,row%18*64+y,result[y][x]);
            }
        }
        al_destroy_bitmap(src);
    }
    if(!al_save_bitmap("assets/actors.png",sprites))return 2;
    al_destroy_bitmap(sprites);
    auto src=load(base+"3.png");
    auto floor=al_create_bitmap(512,512);al_set_target_bitmap(floor);
    float span=al_get_bitmap_width(src)/4.f;
    for(int y=0;y<512;y++)for(int x=0;x<512;x++){
        float s=(span-6)/128;
        al_put_pixel(x,y,sample(src,span*(x/128)+3+(x%128)*s,span*(y/128)+3+(y%128)*s,s,s));
    }
    if(!al_save_bitmap("assets/terrain.png",floor))return 3;
    al_destroy_bitmap(src);al_destroy_bitmap(floor);
}
