#include "../game.hpp"
#include <set>
using namespace wo;

static void snap(const string& name){
    if(!al_save_bitmap(("build/"+name+".png").c_str(),al_get_target_bitmap()))
        throw std::runtime_error("Cannot write "+name);
}
static int pixel(int x,int y){
    unsigned char r,g,b;
    al_unmap_rgb(al_get_pixel(al_get_target_bitmap(),x,y),&r,&g,&b);
    return (r<<16)|(g<<8)|b;
}
static void fog(Game& g){
    auto& b=g.b;
    g.beginJourney({});g.page=Fight;b.start(0);b.foes.clear();
    g.mouse={0,0};g.draw();
    // A large section of sky and the moon used to show through this wall.
    for(int y=119;y<514;y+=17)for(int x=954;x<1220;x+=13)
        assert(pixel(x,y)==0);
    for(bool dark:{true,false}){
        b.start(dark?17:0);b.foes.resize(1);
        if(!dark)b.pl.status.blind=2;
        else b.pl.p={124,420};
        auto& e=b.foes[0];e.p=b.pl.p+V{0,-b.sight()+4};
        e.weapon=3;e.status.blind=2;e.plan={Hit,Chase,Block};e.armored=false;
        g.mouse=e.p;
        assert(g.enemyAt(g.mouse)==0&&b.seen(e));
        g.draw();snap(dark?"ShadowEdge":"BlindEdge");
        // This whole label sits outside the visible circle. Its text must still be bright.
        int lit=0;
        for(int y=int(e.p.y)-65;y<int(e.p.y)-44;y++)
            for(int x=int(e.p.x)-58;x<int(e.p.x)+58;x++)lit+=(pixel(x,y)>>16)>140;
        assert(lit>50);
        e.p.y-=8;g.mouse=e.p;assert(g.enemyAt(g.mouse)==-1&&!b.seen(e));
        g.draw();
        for(int y=102;y<int(e.p.y)-3;y+=2)for(int x=64;x<181;x+=2)assert(pixel(x,y)==0);
    }
    std::cout<<"Black wall mask, dark/limited sight, visible labels and invisible enemy filtering OK\n";
}
static void inspectEnemy(Game& g){
    auto& b=g.b;b.chosen=Hero;b.growth={2,51,68,116,1};
    g.beginJourney({3});g.page=Fight;b.start(0,false,3,7);
    for(int i=0;i<int(g.route.stops.size());++i)if(g.route.stops[i].depth==7){g.route.trail.push_back(i);break;}
    b.pl.p={540,319};b.pl.pose.direction=Facing::Right;
    assert(b.bag.equip(0,Right));b.foes.resize(3);
    auto& e=b.foes[0];e.weapon=67;e.life=b.c[e.weapon].life;e.p={623,319};
    e.armored=e.aware=true;e.status.blind=1;e.plan={Hit,Block,Hit};
    b.foes[1].p={731,420};b.foes[1].plan={Chase};b.foes[1].armored=false;
    b.foes[2].p={558,176};b.foes[2].plan={Patrol};b.foes[2].armored=false;
    g.mouse=e.p;assert(g.enemyAt(g.mouse)==0);
    auto state=b.rng;g.draw();assert(state==b.rng);snap("EnemyInspect");
    // With the pointer stationary, only the intended checks enter the second row.
    auto rateColors=[](){
        int attack=0,block=0;
        for(int y=37;y<=61;++y)for(int x=650;x<=1010;++x){
            int col=pixel(x,y);attack+=col==light;block+=col==0xa4d9ff;
        }
        return (attack?1:0)+(block?2:0);
    };
    assert(rateColors()==3);
    e.plan={Hit};g.draw();assert(rateColors()==1);
    e.plan={Block};g.draw();assert(rateColors()==2);
    e.plan={Chase};g.draw();assert(rateColors()==0);
    e.plan={Hit,Block};g.mouse={0,0};g.draw();assert(rateColors()==0);
    for(float x:{48.f,640.f,1232.f})for(float y:{104.f,318.f,532.f}){
        V p=Fighters::origin({x,y});
        auto icon=Fighters::weaponBadge(p,{});
        for(auto v:icon.corners())assert(arena.has(v));
        assert(!icon.has(p)&&icon.w==44);
    }
    auto normal=Fighters::weaponBadge(e.p,{});
    auto shifted=Fighters::weaponBadge(e.p,{normal});
    assert(!shifted.has(normal.center()));
    std::cout<<"Enemy hover, intent-specific rate colors, combat RNG, badge edges and overlap OK\n";
}
static void eventArt(Game& g){
    auto& b=g.b;
    auto enter=[&](Room room){
        int i=0;
        while(i<int(g.route.stops.size())&&g.route.stops[i].type!=room)++i;
        assert(i<int(g.route.stops.size()));
        g.route.trail.resize(1);g.route.trail.push_back(i);g.page=Service;
        g.visit.enter(room,b.pl);g.mouse={0,0};
    };
    auto click=[&](Box r){g.mouse=r.center();g.down(1);g.up(1);};
    Bitmap overview(al_create_bitmap(1640,1680),al_destroy_bitmap);
    auto screen=al_get_target_bitmap();
    al_set_target_bitmap(overview.get());al_clear_to_color(color(ink));
    fill({0,0,1640,5},ruby);g.txt(32,24,39,"血月遠征",white);
    g.txt(209,34,24,"旅店與道場",light);
    g.end(1608,30,26,"WEAPONS OVERLOAD    /    VII",dust,2);
    al_set_target_bitmap(screen);
    std::set<unsigned long long> unique;
    for(int i=0;i<20;++i){
        int id=i/2;
        Room room=id==9?(i==18?Room::Forge:Room::Shop):(i%2?Room::Dojo:Room::Inn);
        b.chosen=id==9?Hero:id;g.beginJourney({2,3});b.pl.hp=27;
        auto type=room==Room::Inn?"旅店":room==Room::Dojo?"道場":room==Room::Forge?"鐵匠鋪":"商店";
        if(room==Room::Shop){
            g.page=Shop;g.market.refresh(b);g.draw();
        }else{
            enter(room);
            if(room==Room::Forge){
                b.bag.items[0].life=1;
                click(g.forgeButton(1));assert(!g.visit.used);
                click(g.forgeButton(0));assert(g.visit.used&&b.bag.items[0].life==g.cat[2].life);
                assert(RoomArt::panel(room,Hero)==RoomArt::panel(room,Elf));
            }
            g.draw();
            if(id==Vampire)snap(i%2?"VampireDojo":"VampireInn");
            if(room==Room::Inn)assert(b.pl.hp==(id==Vampire?27:27+(b.pl.maxhp+1)/2));
            if(room==Room::Dojo){
                int before=b.pl.skill[Right],other=b.pl.skill[Left];
                click(g.training(Right));click(g.training(Left));
                assert(g.visit.used&&b.pl.skill[Right]==before+8&&b.pl.skill[Left]==other);
            }
        }
        // Check the actual in-game CG, independent of the overlaid role and room labels.
        unsigned long long hash=0;
        for(int y=117;y<600;y+=11)for(int x=41;x<796;x+=11)hash=hash*131+pixel(x,y);
        assert(unique.insert(hash).second);
        al_set_target_bitmap(overview.get());
        float x=32+398*(i%4),y=88+315*(i/4);
        g.roomArt.draw(room,b.pl.role,{x,y,382,255});
        frame({x-1,y-1,384,257},rail);
        int accent=roomTone[int(room)];
        diamond({x+7,y+279},5,accent);
        string title=id==9?string(i==18?"鐵匠修復武器":"武器鋪"):roster[id].name;
        g.txt(x+23,y+264,24,title);g.end(x+381,y+266,21,type,accent);
        al_set_target_bitmap(screen);
    }
    al_set_target_bitmap(overview.get());snap("EventGallery");al_set_target_bitmap(screen);
    std::cout<<"Nine distinct inn and dojo pairs, vampire exception, single training, forge and shop OK\n";
}
int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    std::filesystem::create_directories("build");
    Bitmap screen(al_create_bitmap(1280,720),al_destroy_bitmap);al_set_target_bitmap(screen.get());
    Game g;g.b.rng.seed(336);
    fog(g);eventArt(g);inspectEnemy(g);
}
