#include "../game.hpp"
#include <chrono>
using namespace wo;
namespace fs=std::filesystem;
static void verify(Game& game) {
    auto& b=game.b;
    auto click=[&](V pos){game.mouse=pos;game.down(1);game.up(1);assert(!game.saveError);};
    auto reload=[&](){
        game.page=Title;game.active=Title;game.loadProfile();
        assert(!game.saveError);
        click(game.mainBtn(0).center());
    };
    std::ofstream("mirror.dat")<<"103 8 180 33 50 0 3 0.57\n";
    game.loadProfile();assert(!b.mirror.first&&b.mirror.role==Hero&&b.mirror.hp==103);
    click(game.mainBtn(3).center());click(game.railBox(0).center());click({279,418});
    assert(game.music==50&&b.dev);
    click(game.backBtn.center());click(game.mainBtn(0).center());
    click(game.affinity(true).center());click(game.nextBtn.center());
    for(int i=0;i<Merchant;++i)game.wheel(-1);
    click(game.nextBtn.center());assert(game.page==Starter&&game.classLocked);
    vector<int> ids(baseWeaponCount);std::iota(ids.begin(),ids.end(),1);
    std::stable_sort(ids.begin(),ids.end(),[&](int x,int y){return b.c[x].price<b.c[y].price;});
    ids.resize(15);ids.push_back(16);
    for(int i=0;i<500;++i){
        game.drawChoices();
        for(int id:game.choices){
            assert(std::find(ids.begin(),ids.end(),id)!=ids.end());
            assert(std::count(game.choices.begin(),game.choices.end(),id)==1);
        }
    }
    click(game.slot(1).center());auto opts=game.choices;
    game.music=7;b.dev=false;game.choices={};game.picks.clear();b.found.fill(false);
    reload();
    assert(game.page==Starter&&game.music==50&&b.dev&&game.classLocked&&b.chosen==Merchant&&b.shell);
    assert(game.choices==opts&&game.picks.size()==1&&game.picks[0]==opts[1]&&b.found[opts[2]]);
    click(game.slot(2).center());click(game.nextBtn.center());
    size_t count=offerCount(opts[1])+offerCount(opts[2]);
    assert(game.page==Route&&b.bag.items.size()==count&&b.pl.role==Merchant&&b.pl.shell);
    auto trail=game.route.trail;
    click(game.mapHome.center());assert(game.page==Title&&game.active==Route);
    reload();assert(game.page==Route&&game.route.trail==trail&&b.dev&&game.revealedCount()==weaponCount);
    auto next=game.route.here().next[0];game.route={};reload();
    assert(game.page==Route&&game.route.trail==trail);
    click(game.spot(next));assert(game.page==Fight);
    b.bag.items[0].angle=.32f;b.bag.items[0].flip=true;
    b.pl.gold=230;b.pl.hp=45;b.pl.skill[Right]=66;b.pl.status.burn=1;
    b.foes[0].plan={Hit,Block};b.foes[0].status.slow=2;
    b.pl.pose.direction=Facing::Right;b.foes.front().pose.direction=Facing::Back;
    b.walking={{b.pl.p,b.pl.p+V{7,0}},7};b.walked=2;
    click(game.homeBtn.center());auto rng=b.rng;
    b.foes.clear();b.walking={};b.pl=Player{};b.bag.items.clear();b.rng.seed(12);reload();
    assert(game.page==Fight&&b.pl.hp==45&&b.pl.gold==230&&b.pl.skill[Right]==66&&b.pl.status.burn==1);
    assert(b.walking.nodes.size()==2&&b.walked==2&&b.rng==rng&&b.foes[0].plan.size()==2&&b.foes[0].status.slow==2);
    assert(b.pl.pose.direction==Facing::Right&&b.foes.front().pose.direction==Facing::Back);
    assert(b.bag.items[0].angle==.32f&&b.bag.items[0].flip&&b.bag.area.w>bagArea.w);
    game.update(.1f);assert(!b.busy());
    b.foes.front().aware=b.foes.front().search=false;
    b.foes.front().status={};b.foes.front().plan={Idle};
    b.endTurn();game.save();b.resting=false;reload();
    assert(game.page==Fight&&b.resting&&b.foes.front().plan==vector<Intent>{Patrol});
    b.start(0);
    game.page=Shop;game.market.refresh(b);
    click(game.buyButton(0).center());assert(game.page==Purchase);
    int offer=game.market.stock[0];game.market={};b.bag.items.clear();
    reload();assert(game.page==Purchase&&b.bag.items.size()==count+offerCount(offer)&&game.market.pending==0&&b.found[offer]);
    click({825,661});assert(game.page==Shop&&b.bag.items.size()==count&&b.pl.gold==230);
    b.start(4,true,4,10);game.page=Fight;b.foes[0].hp=0;b.check();game.update(.1f);
    assert(game.page==Victory&&Mirror::load().role==Merchant&&Mirror::load().shell);
    reload();assert(game.page==Starter&&b.chosen==Merchant&&game.classLocked);
    click(game.homeBtn.center());click(game.mainBtn(3).center());click(game.restart.center());
    click({400,440});assert(game.classLocked&&fs::exists("mirror.dat"));
    click(game.restart.center());click({730,440});
    assert(!game.classLocked&&!fs::exists("mirror.dat")&&game.music==45&&!b.dev);
    reload();assert(game.page==Affinity&&b.mirror.first);
    for(bool known:b.found)assert(!known);
    std::cout<<"Legacy mirror, autosave, reroll protection, movement, shop rollback, victory, reset OK\n";
}
static void freeChoice(Game& g){
    auto& route=g.route;
    auto click=[&](V p){g.mouse=p;g.down(1);g.up(1);assert(!g.saveError);};
    auto toggle=[&](){
        bool old=g.b.dev;
        click(g.homeBtn.center());click(g.mainBtn(3).center());
        assert(g.page==Settings);click({279,418});assert(g.b.dev!=old);
        click(g.backBtn.center());click(g.mainBtn(0).center());
    };
    auto reload=[&](){
        g.save();route={};g.page=g.active=Title;g.loadProfile();
        assert(!g.saveError);click(g.mainBtn(0).center());
    };
    auto clearFight=[&](){
        assert(g.page==Fight);
        for(auto& e:g.b.foes)e.hp=0;
        g.b.check();g.update(.1f);assert(g.page==Loot);
        click(g.nextBtn.center());assert(g.page==Route);
    };
    g.classLocked=true;g.b.rng.seed(112);g.beginJourney({1,2});
    auto column=[&](int depth){
        vector<int> nodes;
        for(int i=0;i<int(route.stops.size());i++)if(route.stops[i].depth==depth)nodes.push_back(i);
        return nodes;
    };
    int a=column(7)[0],z=column(7)[1],early=column(1)[1],boss=column(10).front();
    click(g.spot(boss));assert(g.page==Route&&route.current()==0);
    toggle();assert(g.page==Route&&g.b.dev);
    click(g.spot(0));assert(g.page==Route);
    for(int stop:{a,z,a,a,early}){
        click(g.spot(stop));assert(g.page==Fight&&route.current()==stop);
        clearFight();
    }
    assert(route.resumePoint()==a&&route.current()==early);
    reload();assert(g.b.dev&&route.current()==early&&route.resumePoint()==a);
    toggle();assert(!g.b.dev&&route.current()==a&&g.page==Route);
    reload();assert(route.current()==a&&route.freeProgress<0);
    click(g.spot(z));assert(g.page==Route&&route.current()==a);
    click(g.spot(route.here().next.front()));assert(g.page!=Route&&route.here().depth==8);

    g.beginJourney({1,2});toggle();
    a=column(7).front();early=column(1).front();
    click(g.spot(a));clearFight();click(g.spot(early));assert(g.page==Fight);
    // Disable from a paused earlier battle. Preserve its state until the map returns.
    g.b.pl.pose.direction=Facing::Back;
    toggle();reload();
    assert(!g.b.dev&&g.page==Fight&&route.current()==early&&g.b.pl.pose.direction==Facing::Back);
    clearFight();assert(route.current()==a&&route.freeProgress<0);
    toggle();
    boss=column(10).front();
    click(g.overviewBtn.center());g.wheel(-30);
    click(g.spot(boss));assert(g.page==Fight&&route.current()==boss&&g.b.bossStage);
    reload();assert(g.b.bossStage&&route.current()==boss&&g.b.foes.front().boss);
    toggle();assert(g.page==Fight&&route.here().type==Room::Boss);
    std::cout<<"Free map clicks, resume/reload, disabled mid-battle and direct boss OK\n";
}
// Optional argument: check an existing WO4–8 save exclusively on a disposable copy.
static void migration(Game& g,const fs::path& path){
    fs::copy_file(path,"expedition.dat");
    std::ifstream in("expedition.dat");string header;in>>header;assert(header=="WO4"||header=="WO5"||header=="WO6"||header=="WO7"||header=="WO8");
    Archive<std::ifstream> ar{in,header.back()-'0'};g.transfer(ar);in.close();
    auto old=g.b.bag.items;auto trail=g.route.trail;auto found=g.b.found;auto page=g.active;
    g.loadProfile();
    for(int pass=0;pass<2;++pass){
        auto& pack=g.b.bag;
        assert(!g.saveError&&g.active==page&&g.route.trail==trail&&g.b.found==found);
        assert(pack.items.size()==old.size());
        int moved=0;
        for(size_t i=0;i<old.size();++i){
            auto& item=pack.items[i];
            assert(item.id==old[i].id&&item.slot==old[i].slot);
            assert(item.life==min(old[i].life,g.cat[item.id].life));
            if(item.slot==Bag)assert(pack.fits(item,i));
            if(dist(item.p,old[i].p)>.01f)++moved;
        }
        std::cout<<header<<" compatibility: "<<old.size()<<" items preserved, "<<moved<<" moved, "<<pack.area.w<<" x "<<pack.area.h<<"\n";
        if(!pass){g.save();g.loadProfile();}
    }
}
int main(int argc,char** argv){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    Game g;
    auto base=fs::current_path();
    auto source=argc>1?fs::absolute(argv[1]):fs::path{};
    auto isolated=base/"build"/("profile-"+to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(base/"build");
    if(!fs::create_directory(isolated))return 3;
    fs::current_path(isolated);
    if(source.empty()){verify(g);freeChoice(g);}else migration(g,source);
    fs::remove("expedition.dat");fs::current_path(base);fs::remove(isolated);
}
