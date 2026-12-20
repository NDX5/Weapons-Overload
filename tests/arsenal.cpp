#include "../game.hpp"
#include <chrono>
#include <set>
using namespace wo;
namespace fs=std::filesystem;

static void pools(Game& game){
    auto& b=game.b;
    const int limits[]={50,62,75,87,100,100};
    for(int wins=0;wins<=5;wins++){
        b.growth={wins,60,72,124,1};
        const int limit=limits[wins];
        assert(availableWeapons(wins)==limit);
        auto checkWeights=[&](const vector<int>& ids,bool shop){
            array<int,5> weights{},counts{};
            for(int id:ids){
                int rank=int(b.c[id].grade);
                ++counts[rank];weights[rank]+=b.c[id].weight();
            }
            for(int k=1;k<=4;++k){
                assert(!weights[k]||weights[k]<weights[k-1]);
                if(shop)assert(counts[k]<counts[k-1]);
            }
        };
        vector<int> offers(limit);std::iota(offers.begin(),offers.end(),1);
        checkWeights(offers,true);
        for(int tier=0;tier<=4;++tier)checkWeights(b.enemyPool(tier),false);
        std::set<int> stock,arms;
        int count=0,late=0;
        array<int,5> marketRanks{},enemyRanks{};
        for(int i=0;i<6000;++i){
            b.prepareRun({});int unique=0;
            b.dev=(i%2)==1;
            if(i<80){
                game.drawChoices();
                for(int id:game.choices)assert(id<=50||(isBow(id)&&id<=limit));
            }
            game.market.refresh(b);
            auto items=game.market.stock;
            assert(std::set<int>(items.begin(),items.end()).size()==4);
            for(int id:items){
                assert(id>0&&id<=limit);stock.insert(id);
                ++marketRanks[int(b.c[id].grade)];unique+=b.c[id].unique();
            }
            b.start(i%20,false,i%5);
            for(auto& e:b.foes){
                assert(e.weapon>0&&e.weapon<=limit&&e.life==b.c[e.weapon].life);
                ++count;late+=e.weapon>50;arms.insert(e.weapon);
                ++enemyRanks[int(b.c[e.weapon].grade)];unique+=b.c[e.weapon].unique();
            }
            assert(unique<=1&&b.uniqueOffered==bool(unique));
        }
        for(int id=1;id<=weaponCount;id++){
            assert(bool(stock.count(id))==(id<=limit));
            assert(bool(arms.count(id))==(id<=limit));
            assert((requiredWins(id)<=wins)==(id<=limit));
        }
        for(int k=1;k<=4;k++){
            assert(marketRanks[k]<marketRanks[k-1]);
            assert(enemyRanks[k]<enemyRanks[k-1]);
        }
        for(int k=0;k<5;++k)std::cout<<marketRanks[k]<<"/"<<enemyRanks[k]<<" ";
        std::cout<<wins<<" wins: "<<stock.size()<<" shop IDs, "<<arms.size()
                 <<" enemy IDs, "<<late<<"/"<<count<<" new enemy weapons\n";
    }
    b.growth={};b.dev=false;
}
static void equipment(Game& game){
    auto& b=game.b;
    std::set<string> names;
    for(int id=1;id<=weaponCount;id++)assert(names.insert(b.c[id].name).second);
    for(int id=51;id<=100;id++){
        const auto& w=b.c[id];
        assert(w.has("丟擲")==bool(w.thi)&&!(w.thi&&w.has("蓄力")));
        assert(w.has("搭配")==Fighters::bow(id));
        assert(int(w.has("失明"))+w.has("遲緩")+w.has("燃燒")<=1);
        assert(w.size>0&&w.shape.size()>3&&w.cost>0&&w.cost<=35);
        assert(al_get_text_width(game.font(17),w.tags.c_str())<276);
        assert(al_get_text_width(game.font(20),w.desc.c_str())<865);
        for(Action mode:{Strike,Toss,Charge}){
            if((mode==Toss&&!w.thi)||(mode==Charge&&!w.has("蓄力")))continue;
            b.reset({id},0);b.foes.resize(1);assert(b.bag.equip(0,Right));
            auto& e=b.foes.front();e.hp=e.maxhp=1000;e.plan.clear();
            float range=mode==Toss?(w.tlo+w.thi)*.5f:(w.lo+w.hi)*.5f;
            e.p=b.pl.p+V{range,0};
            b.pl.skill[Left]=b.pl.skill[Right]=250;
            if(w.has("搭配")){
                assert(!b.attack(Right,0,mode)&&b.pl.pose.direction==Facing::Front);
                b.bag.items.push_back({17,b.c[17].life,startingPosition(0)});
            }
            auto dmg=b.damage(w,mode,e,true);
            assert(b.attack(Right,0,mode)&&e.hp==1000-dmg);
            assert(b.pl.pose.direction==Facing::Right&&b.pl.energy==100-w.cost);
            assert(b.bag.items[0].life==w.life-1&&b.pl.ap==(mode==Charge?1:2));
            if(w.has("搭配"))assert(b.bag.items[1].life==b.c[17].life-1);
            if(mode==Toss)assert(b.bag.items[0].slot==Thrown);
            assert(e.status.burn==2*w.has("燃燒")&&e.status.slow==2*w.has("遲緩")&&e.status.blind==2*w.has("失明"));
        }
        b.reset({},0);b.foes.resize(1);
        auto& e=b.foes.front();e.weapon=id;e.life=w.life-1;e.hp=0;e.quiver.fill(0);e.fallenArrows.clear();
        b.check();assert(b.won);b.loot();
        assert(b.bag.items.size()==1&&b.bag.items[0].slot==Ground);
        assert(b.bag.items[0].id==id&&b.bag.items[0].life==w.life-1);
        assert(b.bag.stow(0,startingPosition(0)));b.keepPacked();
        assert(b.bag.equip(0,Right)&&b.bag.weapon(Right).id==id);
    }
    std::cout<<"50 weapons: names, tags, attacks, ammo, throwing, charge, loot and equipment OK\n";
}
static void saves(Game& game){
    auto& b=game.b;
    // All writes happen in a disposable profile directory, including mirror.dat.
    auto root=fs::current_path();
    auto temp=root/"build"/("arsenal-"+to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!fs::create_directory(temp))throw std::runtime_error("Cannot isolate test profile");
    fs::current_path(temp);
    game.persistent=game.classLocked=true;
    b.dev=false;b.chosen=Hero;
    for(int ver:{4,5,6,7,8}){
        b.growth={2,55,61,116,2};
        game.beginJourney({3,50});b.start(0);game.page=Fight;
        game.market={};for(auto& e:b.foes){e.weapon=1;e.life=b.c[1].life;}
        b.pl.damage[Left][50]=81;b.pl.damage[Right][3]=12;
        game.sync();
        {
            std::ofstream f("expedition.dat");f<<"WO"<<ver<<' '<<std::setprecision(9);
            Archive<std::ofstream> old{f,ver};game.transfer(old);
            f<<"END\nFACING 3 "<<(ver<7?"0 160 319 ":"")<<"1 2 3\n";
        }
        b.found.fill(true);b.pl={};b.growth={};game.loadProfile();
        assert(!game.saveError&&game.active==Fight&&b.growth.wins==(ver>=6?2:0));
        assert(b.found[50]&&!b.found[51]&&!b.found[100]&&b.pl.damage[Left][50]==81);
        assert(b.pl.damage[Right][3]==12&&b.pl.damage[Right][100]==0);
        assert(b.pl.pose.direction==Facing::Left&&b.foes[0].pose.direction==Facing::Right);
        assert(b.foes[1].pose.direction==Facing::Back&&b.foes[2].pose.direction==Facing::Left);
        assert(b.bag.items[1].id==50);
    }
    b.growth={4,89,103,132,3};
    game.beginJourney({});game.page=Shop;
    game.market.refresh(b);game.market.stock={51,74,85,100};b.uniqueOffered=true;
    auto& w=b.c[100];b.pl.gold=w.price;game.save();game.market={};game.loadProfile();
    assert(!game.saveError&&game.active==Shop&&b.found[100]&&game.market.stock[3]==100);
    assert(game.market.reserve(b,3)&&b.bag.stow(0,startingPosition(0))&&game.market.pay(b));
    assert(!b.pl.gold&&b.bag.equip(0,Right));
    b.start(4,true);game.page=Fight;b.pl.pose.direction=Facing::Back;
    b.pl.damage[Right][100]=107;b.pl.damage[Left][100]=107;
    b.mirror=b.pl.successor(b.bag);b.mirror.write();game.save();
    b.pl={};b.bag.items.clear();b.found.fill(false);b.mirror={};game.loadProfile();
    assert(!game.saveError&&game.active==Fight&&b.pl.pose.direction==Facing::Back);
    assert(b.growth.wins==4&&b.found[100]&&b.pl.damage[Right][100]==107&&b.pl.damage[Left][100]==107);
    assert(b.bag.weapon(Left).id==100&&b.bag.weapon(Right).id==100);
    b.start(4,true);assert(b.foes.front().weapon==100&&b.mirror.arms[Left]==100);
    game.resetProfile();game.persistent=false;
    fs::current_path(root);fs::remove(temp);
    std::cout<<"WO4/5/6/7/8 migration, WO9, directions, #100 purchase, two hands and mirror OK\n";
}

// Render a balance reference directly from the live catalog and sprites.
static void gallery(Game& game){
    Bitmap sheet(al_create_bitmap(1700,2200),al_destroy_bitmap);
    al_set_target_bitmap(sheet.get());al_clear_to_color(color(ink));
    fill({0,0,1700,6},ruby);fill({0,6,1700,105},0x18151b);
    game.txt(37,20,27,"WEAPONS  OVERLOAD     /     10",light,0,2);
    game.txt(36,51,42,"血月遠征    通關武器圖鑑",white);
    game.end(1660,30,26,"第 51 至 100 號武器",white);
    game.end(1660,66,21,"每次通關擴充商店與敵人的武器選擇，原有武器繼續出現。",dust);
    const int colors[]={0x82c6fd,0xffbf69,0xcf9aff,0xff757b};
    for(int win=1;win<=4;++win){
        float x=36+(win>2?826:0),y=136+(win%2==0?970:0);
        int accent=colors[win-1],first=availableWeapons(win-1)+1,last=availableWeapons(win);
        fill({x,y,802,56},0x24212a);fill({x,y,5,56},accent);
        game.txt(x+18,y+10,29,"通關 "+to_string(win)+" 次",accent);
        game.txt(x+171,y+15,21,"新增 "+to_string(last-first+1)+" 把",steel);
        game.end(x+784,y+14,23,"商店累計 "+to_string(last)+" 把",white);
        y+=68;
        game.txt(x+12,y,18,"編號",dust);game.txt(x+128,y,18,"武器／特性",dust);
        for(int j=0;j<5;j++)game.mid(x+460+74*j,y,18,array<string,5>{"難度","體力","傷害","格擋","金幣"}[j],j==2?accent:j==4?goldInk:dust);
        y+=31;
        for(int id=first;id<=last;id++,y+=70){
            auto& w=game.cat[id];
            fill({x,y,802,69},(id-first)%2?0x141318:slab);
            game.mid(x+30,y+22,23,num(id),dust,1);
            game.sprite(id,{x+87,y+35},60);
            game.txt(x+129,y+5,25,w.name,white);
            game.txt(x+129,y+38,18,w.tags,steel);
            int values[]={w.diff,w.cost,w.dmg,w.guard,w.price};
            for(int j=0;j<5;j++)game.mid(x+460+74*j,y+20,26,to_string(values[j]),j==2?accent:j==4?goldInk:white,1);
        }
    }
    line({36,2137},{1664,2137},rail);
    game.txt(36,2151,20,"表列基礎傷害與原價。商人購買武器享七五折，金額無條件進位。",dust);
    game.end(1664,2151,20,"齒輪勁弩與冥鴉長弓需搭配緋羽箭。",steel);
    if(!al_save_bitmap("build/Arsenal.png",sheet.get()))throw std::runtime_error("Gallery write failed");
    al_set_target_bitmap(nullptr);
}
int main(){
    if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())return 2;
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    fs::create_directories("build");
    Game game;game.b.rng.seed(315128);
    pools(game);equipment(game);saves(game);gallery(game);
}
