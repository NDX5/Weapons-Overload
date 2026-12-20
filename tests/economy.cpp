#include "../game.hpp"
#include <chrono>
using namespace wo;
namespace fs=std::filesystem;
static void snap(Game& g,const fs::path& out,const string& name){
    auto profile=fs::current_path();
    fs::current_path(out.parent_path());g.draw();fs::current_path(profile);
    if(!al_save_bitmap((out/(name+".png")).string().c_str(),al_get_target_bitmap()))
        throw std::runtime_error("Screenshot failed");
}
static void reload(Game& g){
    g.save();assert(!g.saveError);g.page=g.active=Title;
    g.market={};g.route={};g.b.pl={};g.b.uniqueOffered=false;g.b.foes.clear();g.b.bag.items.clear();
    g.loadProfile();assert(!g.saveError);g.page=g.active;
}
static void economy(Game& g,const fs::path& out){
    auto& b=g.b;b.chosen=Elf;b.prepareRun({});
    for(int depth=1;depth<=9;depth++)for(int index=0;index<int(b.maps.size());++index){
        b.start(index,false,(depth-1)/2,depth);
        const int gold=15+3*(depth-1)+(b.world().climate==Normal?0:8);
        assert(b.goldPerKill()==gold);
        for(auto& e:b.foes)e.hp=0;
        b.foes.back().hp=10;b.foes.back().fled=true;
        int old=b.pl.gold,earned=(int(b.foes.size())-1)*gold;
        b.check();assert(b.won&&b.payout()==earned&&b.payout()==0&&b.pl.gold==old+earned);
    }
    for(int id=1;id<=weaponCount;++id){
        const auto& w=b.c[id];
        assert(Market::resale(w,0)==0&&Market::resale(w,w.life)==w.price/2);
        for(int life=1;life<=w.life;life++)
            assert(Market::resale(w,life)>=Market::resale(w,life-1));
    }
    g.persistent=g.classLocked=true;b.growth={4,78,93,148,3};
    g.setDeveloper(true);g.beginJourney({3,82,68,89,1,17});
    vector<int> shops;
    for(int i=0;i<int(g.route.stops.size());++i)if(g.route.stops[i].type==Room::Shop)shops.push_back(i);
    assert(shops.size()>=2&&g.page==Route&&g.enterStop(shops[0]));
    auto click=[&](Box r){g.mouse=r.center();g.down(1);g.up(1);assert(!g.saveError);};
    auto& bag=b.bag.items;
    b.pl.gold=162;bag[1].life=5;bag[2].life=13;bag[4].life=2;bag[5].life=4;
    if(!b.uniqueOffered)assert(b.drawWeapon({100})==100);
    g.market.stock={5,81,85,100};g.mouse=g.offer(3).center();g.setDeveloper(false);
    snap(g,out,"Shop14");
    click(g.sellBtn);click(g.sellRow(1));assert(g.selling&&g.sellItem==1);
    click(g.leaveBtn);assert(!g.selling&&!g.route.here().saleUsed&&bag.size()==6&&b.pl.gold==162);
    click(g.sellBtn);click(g.sellRow(1));snap(g,out,"Sell14");
    int price=Market::resale(b.c[82],5);
    b.pl.damage[Left][82]=173;
    click(g.sellConfirm);assert(!g.selling&&g.route.here().saleUsed&&bag.size()==5&&bag[1].id==68);
    assert(b.pl.gold==162+price);click(g.sellBtn);assert(!g.selling);
    reload(g);assert(g.page==Shop&&b.uniqueOffered&&g.route.here().saleUsed);
    assert(b.pl.gold==162+price&&bag.size()==5&&b.pl.successor(b.bag).arms[Left]==82);
    assert(!g.market.sell(b,g.route.here(),0));
    g.setDeveloper(true);click(g.leaveBtn);assert(g.enterStop(shops[0]));
    assert(g.route.here().saleUsed&&!g.market.sell(b,g.route.here(),0));
    click(g.leaveBtn);assert(g.enterStop(shops[1]));assert(!g.route.here().saleUsed);
    assert(g.market.sell(b,g.route.here(),0)&&b.pl.gold==162+price+18);
    assert(g.enterStop(shops.at(2)));g.setDeveloper(false);
    for(int i=0;i<3;++i){
        bag.push_back({17,i+1});assert(b.bag.stow(int(bag.size())-1,startingPosition(0)));
    }
    click(g.sellBtn);click(g.sellRow(0));assert(g.sellItem==0);
    g.wheel(-1);assert(g.sellPage==1&&g.sellItem==-1);
    click(g.sellRow(0));assert(g.sellItem==6&&bag[6].life==3);
    click(g.sellConfirm);assert(g.route.here().saleUsed&&bag.size()==6);
    for(int i=0;i<1000;++i){
        g.market.refresh(b);for(int id:g.market.stock)assert(!b.c[id].unique());
        b.start(0,false,4);for(auto& e:b.foes)assert(!b.c[e.weapon].unique());
    }
    g.beginJourney({});assert(!b.uniqueOffered&&b.pl.damage[Left][82]==0);
    assert(b.drawWeapon({50})==50);
    g.resetProfile();
    std::cout<<"20 terrains x 9 depths, sale cancellation, save, re-entry, separate shops and unique reset OK\n";
}
static void inheritance(Game& g,const fs::path& out){
    auto& b=g.b;auto& p=b.pl;
    g.classLocked=g.persistent=true;g.beginJourney({4});
    g.page=Fight;b.start(0);b.foes.resize(2);p.skill[Right]=250;
    assert(b.bag.equip(0,Right));b.bag.items[0].life=1;
    for(int i=0;i<2;i++){
        auto& e=b.foes[i];e.hp=5+i;e.p=p.p+V{60,float(34*i)};e.plan.clear();
    }
    assert(b.attack(Right,0,Strike)&&b.won&&p.damage[Right][4]==11);
    assert(b.bag.items.front().slot==Lost);b.keepPacked();assert(b.bag.items.empty());
    b.start(0,true);b.foes[0].p=p.p+V{60,0};b.foes[0].hp=2;
    b.bag.items.push_back({3,1,startingPosition(0)});assert(b.bag.equip(0,Right));
    assert(b.attack(Right,0,Strike)&&b.won&&p.damage[Right][3]==2);
    assert(p.successor(b.bag).arms[Right]==4&&p.successor(b.bag).arms[Left]==0);
    b.reset({36},0);b.foes.resize(1);p.skill[Left]=250;
    assert(b.bag.equip(0,Left));b.bag.items[0].life=1;
    b.foes[0].p=p.p+V{60,0};b.foes[0].hp=b.foes[0].maxhp=200;
    assert(b.attack(Left,0,Strike));long long direct=p.damage[Left][36];assert(direct==200-b.foes[0].hp&&direct>0);
    reload(g);assert(b.foes[0].burnSources.size()==2);
    for(int i=1;i<=2;++i){
        b.update(.8f);b.foes[0].plan.clear();b.endTurn();b.update(.8f);assert(p.damage[Left][36]==direct+4*i);
    }
    b.keepPacked();assert(b.bag.items.empty());
    p.damage[Left][82]=173;p.damage[Right][89]=254;
    p.damage[Left][5]=108;p.damage[Right][5]=112;
    auto check=[&](int l,int r){
        auto m=p.successor(b.bag);assert(m.arms[Left]==l&&m.arms[Right]==r);
    };
    check(82,89);p.damage[Right][5]=146;check(82,89);
    p.damage[Right][5]=147;check(5,5);
    b.mirror=p.successor(b.bag);b.start(4,true);
    auto& enemy=b.foes[0];assert(enemy.weapon==5);
    for(int i=0;i<100;i++)b.enemyWear(enemy);
    assert(enemy.life==b.c[5].life);
    p.damage[Right][5]=112;
    g.setDeveloper(true);assert(g.enterStop(int(g.route.stops.size())-1));g.setDeveloper(false);
    p.skill[Left]=78;p.skill[Right]=97;p.attacks=28;p.blocks=9;b.score=1520;
    b.growth.wins=4;
    b.foes[0].hp=0;b.check();g.update(1);
    assert(g.page==Victory&&!g.saveError);snap(g,out,"Mirror14");
    b.mirror=Mirror::load();assert(b.mirror.arms[Left]==82&&b.mirror.arms[Right]==89);
    b.start(4,true);auto& next=b.foes[0];
    assert(next.life==b.c[next.weapon].life);
    b.enemyWear(next);assert(next.life==b.c[next.weapon].life);
    g.resetProfile();
    std::cout<<"Damage across fights, AoE, overkill, broken weapons, burn, ties, two hands, boss and persisted mirror OK\n";
}
int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    Bitmap screen(al_create_bitmap(1280,720),al_destroy_bitmap);al_set_target_bitmap(screen.get());
    Game g;g.b.rng.seed(14033);
    auto root=fs::current_path(),out=root/"build";fs::create_directories(out);
    auto dir=out/("economy-"+to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(dir))return 3;
    fs::current_path(dir);economy(g,out);inheritance(g,out);fs::current_path(root);fs::remove(dir);
}
