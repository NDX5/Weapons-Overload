#include "../game.hpp"
#include <chrono>
#include <set>
using namespace wo;
namespace fs=std::filesystem;
static int copies(const vector<Item>& items,int id,int slot){
    return std::count_if(items.begin(),items.end(),[&](const Item& i){return i.id==id&&i.slot==slot;});
}
static void click(Game& g,V p){g.mouse=p;g.down(1);g.up(1);assert(!g.saveError);}
static void drag(Game& g,V from,V to){
    g.mouse=from;g.down(1);assert(g.drag>=0);
    g.mouse=to;g.up(1);assert(!g.saveError&&g.drag<0);
}
static void reload(Game& g){
    g.save();assert(!g.saveError);g.active=g.page=Title;g.b.bag.items.clear();g.nextGear.clear();
    g.b.foes.clear();g.market={};g.loadProfile();g.page=g.active;assert(!g.saveError);
}
static void snap(Game& g,const fs::path& dir,const string& name){
    auto profile=fs::current_path();
    fs::current_path(dir.parent_path());g.draw();fs::current_path(profile);
    if(!al_save_bitmap((dir/(name+".png")).string().c_str(),al_get_target_bitmap()))
        throw std::runtime_error("Screenshot failed");
}
static void grants(Game& g,const fs::path& out){
    auto& b=g.b;
    g.persistent=true;g.setDeveloper(true);click(g,g.mainBtn(1).center());
    g.wheel(-3);click(g,g.tile(25).center());assert(g.focus==100);
    snap(g,out,"GrantCodex");
    click(g,g.grantBtn.center());assert(g.page==Grant);
    click(g,g.nextBtn.center());assert(g.page==Grant&&g.nextGear.empty());
    drag(g,g.handBox(Left).center(),g.draft.area.corners()[0]);assert(!g.grantFits());
    drag(g,g.handBox(Left).center(),g.draft.area.center());assert(g.grantFits());
    click(g,g.nextBtn.center());assert(g.page==Codex&&g.nextGear.size()==1);
    g.setDeveloper(false);reload(g);assert(g.page==Title&&!b.dev&&g.nextGear[0].id==100);
    g.classLocked=true;g.drawChoices();g.choices={1,2,3,4};
    click(g,g.slot(0).center());click(g,g.slot(1).center());click(g,g.nextBtn.center());
    assert(g.page==Route&&g.nextGear.empty()&&b.bag.items.size()==3);
    assert(copies(b.bag.items,100,Bag)==1);
    click(g,g.mapHome.center());click(g,g.mainBtn(1).center());
    click(g,g.grantBtn.center());assert(g.page==Codex);
    g.setDeveloper(true);g.focus=17;click(g,g.grantBtn.center());assert(g.page==Grant);
    drag(g,g.handBox(Left).center(),g.draft.area.center());assert(!g.grantFits());
    click(g,{830,658});assert(g.page==Codex&&b.bag.items.size()==3);
    g.beginJourney({2,3});g.sync();b.start(0);g.page=Fight;g.sync();
    assert(b.bag.equip(0,Right));b.pl.guards.push_back({Right,0,5});
    int ap=b.pl.ap,gold=b.pl.gold;click(g,g.homeBtn.center());click(g,g.mainBtn(1).center());
    g.wheel(-3);click(g,g.tile(6).center());assert(g.focus==81);
    click(g,g.grantBtn.center());snap(g,out,"GrantPack");
    drag(g,g.handBox(Left).center(),{574,412});assert(g.grantFits());
    click(g,g.nextBtn.center());g.setDeveloper(false);reload(g);
    assert(!b.dev&&g.page==Fight&&b.bag.items.size()==3&&b.bag.items.back().id==81);
    assert(b.pl.guards.front().index==0&&b.bag.weapon(Right).id==2&&b.pl.ap==ap&&b.pl.gold==gold);
    g.resetProfile();g.persistent=g.classLocked=true;
    std::cout<<"Codex placement, overlap, cancellation, pre-run and live grants, guards and disabling developer mode OK\n";
}
static void checkout(Game& g,const fs::path& out){
    auto& b=g.b;auto& m=g.market;
    for(int role:{Hero,Merchant})for(int id:{17,16,66,81}){
        b.chosen=role;b.growth={4,70,90,180,1};g.beginJourney({});
        m.refresh(b);m.stock={17,16,66,81};g.page=Shop;
        int slot=int(std::find(m.stock.begin(),m.stock.end(),id)-m.stock.begin());
        int price=id==17?(role==Merchant?9:12):b.pl.price(b.c[id].price);
        b.pl.gold=price-1;click(g,g.buyButton(slot).center());assert(g.page==Shop);
        b.pl.gold=price;click(g,g.buyButton(slot).center());assert(g.page==Purchase);
        assert(int(b.bag.items.size())==offerCount(id));
        drag(g,g.groundBtn(0).center(),startingPosition(0));
        if(id==arrowId){
            assert(m.packed(b)&&b.bag.arrows()==1&&b.c[arrowId].life==7);
            click(g,g.nextBtn.center());assert(g.page==Shop&&!b.pl.gold&&m.sold[slot]);
            continue;
        }
        click(g,g.nextBtn.center());assert(g.page==Purchase&&!m.packed(b)&&b.pl.gold==price);
        if(id==16&&role==Hero)snap(g,out,"BowPack");
        reload(g);assert(g.page==Purchase&&!m.packed(b));
        for(int i=1;i<offerCount(id);i++)drag(g,g.groundBtn(0).center(),startingPosition(i));
        assert(m.packed(b));click(g,g.nextBtn.center());
        assert(g.page==Shop&&!b.pl.gold&&m.sold[slot]&&b.bag.arrows()==1);
        assert(b.bag.items[0].id==id);
    }
    b.chosen=Hero;g.beginJourney({1});g.page=Shop;b.pl.gold=150;
    m.refresh(b);m.stock={17,16,66,81};
    for(int k=1;k<int(g.route.stops.size());++k)if(g.route.stops[k].type==Room::Shop){g.route.trail.push_back(k);break;}
    g.mouse=g.offer(0).center();snap(g,out,"ArrowShop");
    click(g,g.buyButton(3).center());assert(g.page==Purchase);
    click(g,g.homeBtn.center());g.setDeveloper(true);click(g,g.mainBtn(1).center());
    g.focus=100;click(g,g.grantBtn.center());
    drag(g,g.handBox(Left).center(),{698,406});assert(g.grantFits());
    click(g,g.nextBtn.center());g.setDeveloper(false);reload(g);
    assert(g.page==Purchase&&b.bag.items.size()==4&&m.original.size()==2);
    click(g,{825,660});assert(g.page==Shop&&b.pl.gold==150&&b.bag.items.size()==2);
    assert(!m.sold[3]&&b.bag.items[1].id==100&&b.bag.arrows()==0);
    std::cout<<"Single arrow price, 3 bow bundles, discounts, partial-payment rejection, save and rollback OK\n";
}
static void starter(Game& g,const fs::path& out){
    auto& b=g.b;
    for(int wins=0;wins<=4;wins++){
        b.growth={wins,55,61,116,1};
        std::set<int> offered;
        for(int i=0;i<250;++i){
            g.drawChoices();
            for(int id:g.choices)offered.insert(id);
        }
        assert(offered.count(17)&&offered.count(16));
        assert(bool(offered.count(66))==(wins>=2)&&bool(offered.count(81))==(wins>=3));
    }
    for(int id:{16,66,81}){
        g.drawChoices();g.choices={17,id,2,3};click(g,g.slot(0).center());click(g,g.slot(1).center());
        if(id==16)snap(g,out,"ArrowChoices");
        reload(g);assert(g.page==Starter);click(g,g.nextBtn.center());
        assert(g.page==Route&&!b.pl.gold&&b.bag.arrows()==2&&copies(b.bag.items,id,Bag)==1);
        for(int i=0;i<int(b.bag.items.size());++i)assert(b.bag.fits(b.bag.items[i],i));
    }
    g.drawChoices();g.choices={17,16,66,81};click(g,g.slot(0).center());click(g,g.slot(0).center());
    click(g,g.slot(2).center());click(g,g.slot(3).center());click(g,g.nextBtn.center());
    assert(g.page==Route&&!b.pl.gold&&b.bag.arrows()==2);
    std::cout<<"Starter draws, offer stacks, arrow + bow, double bow and reload OK\n";
}
static void encounters(Game& g,const fs::path& out){
    auto& b=g.b;g.beginJourney({});g.page=Fight;
    for(int id:{16,66,81}){
        b.reset({id,arrowId},0);b.foes.resize(1);b.dev=true;
        assert(b.bag.equip(0,Right));
        auto& target=b.foes.front();target.p={275,319};target.hp=target.maxhp=10000;
        target.weapon=id;target.life=b.c[id].life;target.supplyArrows(b.c);target.plan={Hit};
        for(int j=0;j<b.c[arrowId].life;++j){
            assert(b.attack(Right,0,Strike));
            assert(b.bag.items[1].life==b.c[arrowId].life-j-1);
        }
        assert(!b.bag.arrows()&&!b.attack(Right,0,Strike));b.dev=false;
        for(int killed:{0,1}){
            b.reset({},0);b.foes.resize(1);
            auto& e=b.foes[0];e.p={275,319};e.weapon=id;e.life=b.c[id].life;e.supplyArrows(b.c);
            assert(e.arrows()==2&&e.shots()==14);b.pl.hp=10000;
            b.growth.wins=500;b.act(e,Hit);assert(e.arrows()==2&&e.shots()==13&&b.pl.hp<10000);
            e.status.blind=1;b.act(e,Hit);assert(e.arrows()==1&&e.fallenArrows==vector<int>{5});
            e.status.blind=0;b.act(e,Hit);assert(e.arrows()==1&&e.shots()==6);
            b.growth.wins=4;
            if(id==16&&!killed){
                g.route.trail.push_back(1);b.pl.hp=b.pl.maxhp-15;
                g.mouse=e.p;b.update(1);snap(g,out,"ArrowEnemy");
            }
            reload(g);assert(g.page==Fight);
            auto& archer=b.foes.front();
            assert(archer.shots()==6&&archer.fallenArrows==vector<int>{5});
            if(killed)archer.hp=0;else archer.fled=true;
            b.check();assert(b.won);b.loot();
            assert(copies(b.bag.items,17,Ground)==1+killed&&copies(b.bag.items,id,Ground)==killed);
            vector<int> lives;
            for(auto& item:b.bag.items)if(item.id==17)lives.push_back(item.life);
            assert(lives.front()==5&&(!killed||lives.back()==6));
        }
        b.reset({},0);b.foes.resize(1);
        auto& e=b.foes[0];e.weapon=id;e.life=b.c[id].life;e.supplyArrows(b.c);e.p={158,319};
        for(int i=0;i<2;i++)b.act(e,Hit);
        assert(!e.arrows()&&e.equipped()==0&&e.fallenArrows==vector<int>({6,6}));
        int old=b.pl.hp;b.act(e,Hit);assert(b.pl.hp<old&&!b.fx.weapon&&e.fallenArrows.size()==2);
        e.hp=0;b.loot();assert(copies(b.bag.items,id,Ground)==1&&copies(b.bag.items,17,Ground)==2);
        b.reset({},0);b.foes.resize(1);auto& fresh=b.foes.front();
        fresh.weapon=id;fresh.life=b.c[id].life;fresh.supplyArrows(b.c);fresh.hp=0;b.loot();
        assert(copies(b.bag.items,17,Ground)==2);
        Enemy quiver;quiver.weapon=id;quiver.supplyArrows(b.c);
        for(int k=0;k<13;++k)quiver.fireArrow(StrikeResult::Hit);
        assert(quiver.shots()==1&&quiver.arrows()==1);
        quiver.fireArrow(StrikeResult::Blocked);assert(!quiver.shots()&&quiver.fallenArrows.empty());
    }
    b.reset({},0);b.foes.resize(1);
    auto& shield=b.foes[0];shield.weapon=16;shield.life=10;shield.supplyArrows(b.c);shield.p={274,319};
    b.growth.wins=200;b.pl.guards.push_back({Left,-1,9999});int before=b.pl.hp;b.act(shield,Hit);
    assert(b.pl.hp==before&&shield.fallenArrows==vector<int>{6}&&shield.shots()==7);
    b.pl.guards.push_back({Right,-1,1});b.pl.hp=1000;b.act(shield,Hit);
    assert(b.pl.hp<1000&&shield.fallenArrows.size()==1&&shield.shots()==6);
    b.dev=true;before=b.pl.hp;b.act(shield,Hit);b.dev=false;
    assert(b.pl.hp==before&&shield.fallenArrows.size()==1&&shield.shots()==5);
    shield.fled=true;b.loot();assert(copies(b.bag.items,17,Ground)==1&&b.bag.items[0].life==6);
    b.growth.wins=4;
    // Pre-v11 purchase saves contain only the primary item.
    g.beginJourney({});g.page=Shop;g.market.refresh(b);
    g.market.stock={66,1,2,3};b.pl.gold=100;assert(g.market.reserve(b,0));b.bag.items.pop_back();
    g.page=Purchase;g.sync();
    {
        std::ofstream f(g.location);f<<"WO7 ";Archive<std::ofstream> old{f,7};g.transfer(old);f<<"END\n";
    }
    g.loadProfile();assert(!g.saveError&&g.active==Purchase&&b.bag.items.size()==2);
    assert(b.bag.items[1].id==17&&b.bag.items[1].slot==Ground&&!g.market.packed(b));
    std::cout<<"Enemy hits, failed shots, empty bow, recovery, escape, full guard, WO7 purchase migration OK\n";
}
int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    Bitmap screen(al_create_bitmap(1280,720),al_destroy_bitmap);al_set_target_bitmap(screen.get());
    Game g;g.b.rng.seed(2092);
    auto root=fs::current_path(),out=root/"build";fs::create_directories(out);
    auto dir=out/("arrows-"+to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(dir))return 3;
    fs::current_path(dir);grants(g,out);checkout(g,out);starter(g,out);encounters(g,out);g.resetProfile();
    fs::current_path(root);fs::remove(dir);
}
