#include "../game.hpp"
#include <chrono>
using namespace wo;
namespace fs=std::filesystem;

static void scaling(const Catalog& catalog){
    Battle b(catalog,472);
    b.reset({},0);
    auto& p=b.pl;
    for(int depth=1;depth<=9;depth++){
        vector<int> previous;
        float oldScale=0;
        for(int wins=0;wins<6;wins++){
            b.growth.wins=wins;b.rng.seed(476);
            b.start(0,false,(depth-1)/2,depth);
            assert(b.enemyScale()>oldScale);
            oldScale=b.enemyScale();
            vector<int> current;
            for(auto& e:b.foes){
                assert(e.maxhp==e.hp);
                if(wins)assert(e.maxhp>previous.at(current.size()));
                current.push_back(e.hp);
                assert(b.enemySkill(e)==39+(depth-1)*5/2+wins+(catalog[e.weapon].two()?30:0));
            }
            previous=current;
        }
    }
    b.mirror.hp=200;b.mirror.first=false;b.mirror.skill[Right]=71;b.start(4,true);
    assert(b.foes[0].hp==200&&b.enemySkill(b.foes[0])==71);
    b.start(0);p.status.burn=2;int hp=p.hp;
    b.endTurn();assert(p.hp==hp-4);
    b.growth={};
    b.reset({},0);b.foes.resize(1);auto& e=b.foes.front();
    e.status.burn=1;e.hp=5;e.plan.clear();e.aware=true;b.endTurn();b.update(1.f);
    assert(e.hp==1&&!b.won);
}
static void capacity(Game& g){
    auto& b=g.b;
    for(int role:{Hero,Merchant}){
        b.chosen=role;g.beginJourney({1,2});g.market.refresh(b);
        auto stock=g.market.stock;
        auto& p=b.pl;auto& bag=b.bag;
        auto at=bag.items[0].p;
        for(int k=0;k<4;++k){
            auto before=bag.area;
            int price=45+25*k;
            if(role==Merchant)price=(3*price+3)/4;
            p.gold=price-1;
            assert(!g.market.upgrade(b)&&p.gold==price-1&&p.bagLevel==k);
            p.gold++;assert(g.market.upgrade(b)&&p.gold==0&&p.bagLevel==k+1);
            assert(g.market.stock==stock&&bag.area.w==before.w+24&&bag.area.h==before.h+12);
            assert(bag.fits(bag.items[0],0)&&!dist(bag.items[0].p,at));
        }
        p.gold=500;assert(!g.market.upgrade(b)&&p.gold==500);
        assert(bag.area.x>401&&bag.area.x+bag.area.w<879&&bag.area.y>151&&bag.area.y+bag.area.h<560);
    }
    g.page=Inventory;g.draw();assert(al_save_bitmap("MaxPack.png",al_get_target_bitmap()));
}
static void runs(Game& g){
    auto& b=g.b;auto& p=b.pl;
    g.persistent=g.classLocked=true;b.chosen=Hero;b.dev=false;
    auto reload=[&](){
        g.save();assert(!g.saveError);
        b.growth={};b.pl={};g.route={};g.active=g.page=Title;
        g.loadProfile();assert(!g.saveError);g.page=g.active;
    };
    auto fight=[&](bool boss,bool success){
        g.route.trail.push_back(boss?int(g.route.stops.size())-1:1);
        b.start(boss?4:0,boss);g.page=Fight;
        if(success)b.foes[0].hp=0;else p.hp=0;
        b.check();g.update(.1f);
        assert(g.page==(success?Victory:Defeat));assert(!g.saveError);
    };
    auto improve=[&](){
        g.visit.enter(Room::Inn,p);
        g.visit.enter(Room::Dojo,p);assert(g.visit.train(p,Left));
        ++p.skill[Right];p.gold=500;assert(g.market.upgrade(b));
    };
    // Simulate a pre-upgrade WO5 in the middle of a run.
    g.beginJourney({1,2});g.sync();p.skill[Left]+=3;p.hp=52;
    {
        std::ofstream f("expedition.dat");f<<"WO5 "<<std::setprecision(9);
        Archive<std::ofstream> old{f,5};g.transfer(old);f<<"END\n";
    }
    b.pl={};g.active=g.page=Title;g.loadProfile();g.page=g.active;
    assert(!g.saveError&&g.page==Route&&p.hp==52&&p.maxhp==100&&p.skill[Left]==32&&!p.bagLevel);
    reload();assert(!b.growth.wins&&p.hp==52&&p.skill[Left]==32);
    g.beginJourney({1,2});improve();fight(false,false);reload();
    g.beginJourney({1,2});assert(!b.growth.wins&&p.maxhp==100&&p.skill[Left]==29&&p.bagLevel==0);
    improve();
    // Use the added strip. A reload must restore capacity before repacking.
    auto& item=b.bag.items[0];
    float minX=10000;
    for(auto v:item.polygon(g.cat))minX=min(minX,v.x);
    item.p.x+=b.bag.area.x+1-minX;V placement=item.p;assert(b.bag.fits(item,0));
    p.hp=65;reload();assert(!b.growth.wins&&p.hp==65&&p.maxhp==108&&p.bagLevel==1);
    assert(b.bag.area.w==344&&dist(b.bag.items.front().p,placement)<.01f);
    g.market.refresh(b);assert(g.market.reserve(b,0));g.page=Purchase;
    assert(!g.market.upgrade(b));reload();g.market.cancel(b);
    assert(b.bag.items.size()==2&&b.bag.area.w==344&&dist(b.bag.items[0].p,placement)<.01f);
    fight(true,true);assert(b.growth.wins==1);
    g.draw();assert(al_save_bitmap("Inheritance.png",al_get_target_bitmap()));
    reload();assert(g.active==Title&&b.growth.wins==1);
    g.drawChoices();reload();assert(g.active==Starter&&b.growth.wins==1);
    g.draw();assert(al_save_bitmap("NextRun.png",al_get_target_bitmap()));
    g.beginJourney({3,4});assert(p.hp==108&&p.maxhp==108&&p.skill[Left]==37&&p.skill[Right]==45);
    assert(p.bagLevel==1&&!p.gold&&b.bag.items.size()==2&&b.bag.items[0].id==3);
    improve();reload();assert(b.growth.maxhp==108&&p.maxhp==116&&p.bagLevel==2);
    fight(true,false);reload();g.beginJourney({1,2});
    assert(b.growth.wins==1&&p.maxhp==108&&p.skill[Left]==37&&p.skill[Right]==45&&p.bagLevel==1);
    improve();fight(true,true);reload();g.beginJourney({1,2});
    assert(b.growth.wins==2&&p.hp==116&&p.skill[Left]==45&&p.skill[Right]==46&&p.bagLevel==2);
    g.resetProfile();assert(!b.growth.wins&&p.maxhp==100&&p.bagLevel==0);
}
int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    Bitmap screen(al_create_bitmap(1280,720),al_destroy_bitmap);al_set_target_bitmap(screen.get());
    Game g;g.b.rng.seed(92);scaling(g.cat);
    auto base=fs::current_path();
    auto dir=base/"build"/("growth-"+to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directories(dir))return 3;
    fs::current_path(dir);capacity(g);runs(g);fs::current_path(base);
    for(auto name:{"MaxPack.png","Inheritance.png","NextRun.png"}){
        fs::copy_file(dir/name,base/"build"/name,fs::copy_options::overwrite_existing);
        fs::remove(dir/name);
    }
    fs::remove(dir);
    std::cout<<"Growth OK: 9 depths, burn, 4 tiers, discount, reload, death, two wins and reset\n";
}
