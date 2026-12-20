#pragma once
#include "battle.hpp"
#include <numeric>
namespace wo {
enum class Room { Start, Combat, Shop, Inn, Forge, Dojo, Boss };
inline const array<string,7> roomLabel={"起點","戰鬥","商店","旅店","鐵匠鋪","道場","首領"};
struct Stop {
    Room type;
    int depth,terrain;
    V pos;
    string name;
    vector<int> next;
    bool saleUsed=false;
    const string& label()const{return roomLabel[int(type)];}
    int tier()const{return clamp((depth-1)/2,0,4);}
};

class Expedition {
    // Walk the rows in order. Each step consumes a left or right node so
    // every node is connected and branches cannot cross on the map.
    void connect(const vector<int>& a,const vector<int>& b,std::mt19937& rng){
        size_t i=0,j=0;
        for(;;){
            stops[a[i]].next.push_back(b[j]);
            if(i+1==a.size()&&j+1==b.size())break;
            if(i+1==a.size()){++j;continue;}
            if(j+1==b.size()){++i;continue;}
            float delta=float(i+1)/a.size()-float(j+1)/b.size();
            if(delta<std::uniform_real_distribution<float>(-.21f,.21f)(rng))++i;
            else ++j;
        }
    }
    static string destination(Room t,int index){
        static const string names[4][3]={
            {"赤銅貨棧","邊境集市","鴉羽商行"},
            {"暮燈客舍","遠鐘旅店","星夜驛站"},
            {"灰爐工坊","赤岩鍛坊","燼火工坊"},
            {"霜刃道場","風鳴道場","長松道場"}
        };
        return names[int(t)-int(Room::Shop)][index];
    }
public:
    static constexpr int last=10;
    static constexpr float spacing=172;
    vector<Stop> stops;
    vector<int> trail;
    // Keep the last choice in each column. The last entry is the room being
    // played, which may be left of the point where normal play should resume.
    int freeProgress=-1;
    int current()const{return trail.back();}
    int resumePoint()const{return freeProgress<0?current():freeProgress;}
    const Stop& here()const{return stops[current()];}
    Stop& here(){return stops[current()];}
    bool visited(int id)const{return std::find(trail.begin(),trail.end(),id)!=trail.end();}
    bool open(int id,bool freeChoice=false)const{
        if(trail.empty()||id<0||id>=int(stops.size())||stops[id].type==Room::Start)return false;
        if(freeChoice)return true;
        const auto& links=here().next;
        return std::find(links.begin(),links.end(),id)!=links.end();
    }
    bool travel(int id,bool freeChoice=false){
        if(!open(id,freeChoice))return false;
        if(freeChoice){
            int depth=stops[id].depth;
            if(freeProgress<0||depth>=stops[freeProgress].depth)freeProgress=id;
            // Replays must never exhaust the 12-entry save limit.
            trail.erase(std::remove_if(trail.begin(),trail.end(),
                [&](int prev){return stops[prev].depth==depth;}),trail.end());
        }
        trail.push_back(id);
        return true;
    }
    void resumeRoute(){
        if(freeProgress<0)return;
        const int depth=stops[freeProgress].depth;
        trail.erase(std::remove_if(trail.begin(),trail.end(),
            [&](int id){return stops[id].depth>depth;}),trail.end());
        std::sort(trail.begin(),trail.end(),[&](int a,int b){return stops[a].depth<stops[b].depth;});
        assert(current()==freeProgress);
        freeProgress=-1;
    }
    void generate(const vector<Map>& maps,std::mt19937& rng){
        auto random=[&](int a,int b){return std::uniform_int_distribution<int>(a,b)(rng);};
        stops.clear();trail={0};freeProgress=-1;
        stops.push_back({Room::Start,0,-1,{103,341},"餘燼營地",{}});
        vector<int> previous{0};
        // Three stretches of three nodes. Each stretch starts with combat,
        // then offers all four services across the following two layers.
        for(int section=0;section<3;section++){
            int counts[]={random(3,4),random(2,4),random(2,4)};
            vector<Room> options={Room::Shop,Room::Inn,Room::Forge,Room::Dojo};
            while(int(options.size())<counts[1]+counts[2])
                options.push_back(random(0,1)?Room::Combat:Room(random(2,5)));
            std::shuffle(options.begin(),options.end(),rng);
            if(section==0){
                auto shop=std::find(options.begin(),options.end(),Room::Shop);
                std::iter_swap(shop,options.begin()+random(0,counts[1]-1));
            }
            int option=0;
            for(int sub=0;sub<3;sub++){
                int depth=section*3+sub+1,n=counts[sub];
                vector<int> layer;
                array<bool,7> offered{};
                vector<int> terrains(maps.size());std::iota(terrains.begin(),terrains.end(),0);
                std::shuffle(terrains.begin(),terrains.end(),rng);
                for(int k=0;k<n;k++){
                    Room t=sub==0?Room::Combat:options[option++];
                    // Do not offer identical service nodes side by side.
                    if(t!=Room::Combat&&offered[int(t)])t=Room::Combat;
                    offered[int(t)]=true;
                    int terrain=t==Room::Combat?terrains[k]:-1;
                    string name=terrain>=0?maps.at(terrain).name:destination(t,section);
                    V pos{103+spacing*depth,341+(k-(n-1)*.5f)*99+random(-9,9)};
                    layer.push_back(int(stops.size()));
                    stops.push_back({t,depth,terrain,pos,name,{}});
                }
                connect(previous,layer,rng);
                previous=layer;
            }
        }
        int boss=int(stops.size());
        stops.push_back({Room::Boss,last,4,{103+last*spacing,341},"血月鏡室",{}});
        connect(previous,{boss},rng);
    }
};

struct Market {
    // Half of list price at full life. Worn equipment retains a quarter
    // of its list price plus a premium proportional to remaining durability.
    static int resale(const Weapon& w,int life){
        if(!w.id||life<=0)return 0;
        return w.price*(w.life+min(life,w.life))/(4*w.life);
    }
    bool sell(Battle& b,Stop& shop,int index){
        if(shop.type!=Room::Shop||shop.saleUsed||pending>=0||
           index<0||index>=int(b.bag.items.size()))return false;
        const auto& item=b.bag.items[index];
        if(item.slot!=Bag||item.life<=0)return false;
        b.pl.gold+=resale(b.c[item.id],item.life);
        b.bag.items.erase(b.bag.items.begin()+index);
        shop.saleUsed=true;
        return true;
    }
    static int upgradeCost(const Player& p){
        return p.price(45+25*p.bagLevel);
    }
    bool upgrade(Battle& b){
        auto& p=b.pl;
        if(pending>=0||p.bagLevel>=Player::maxBagLevel||p.gold<upgradeCost(p))return false;
        Box next=p.packSize(p.bagLevel+1);
        // A very full legacy save can temporarily require a larger bag.
        if(next.w<b.bag.area.w||next.h<b.bag.area.h)return false;
        p.gold-=upgradeCost(p);++p.bagLevel;b.bag.area=next;
        return true;
    }
    array<int,4> stock{};
    array<bool,4> sold{};
    int pending=-1;
    vector<Item> original;
    void refresh(Battle& b){
        vector<int> ids(availableWeapons(b.growth.wins));std::iota(ids.begin(),ids.end(),1);
        for(int& id:stock){
            id=b.drawWeapon(ids);
            ids.erase(std::find(ids.begin(),ids.end(),id));
        }
        sold.fill(false);pending=-1;original.clear();
    }
    bool reserve(Battle& b,int slot){
        if(pending>=0||slot<0||slot>=4||sold[slot])return false;
        const auto& w=b.c[stock[slot]];
        if(b.pl.gold<b.pl.price(w))return false;
        pending=slot;
        original=b.bag.items;
        b.bag.addOffer(w.id);
        return true;
    }
    bool packed(const Battle& b)const{
        if(pending<0)return false;
        int id=stock[pending],first=int(original.size());
        if(int(b.bag.items.size())!=first+offerCount(id))return false;
        for(int i=0;i<offerCount(id);++i){
            const Item& item=b.bag.items[first+i];
            if(item.id!=offerItem(id,i)||item.slot!=Bag||!b.bag.fits(item,first+i))return false;
        }
        return true;
    }
    bool pay(Battle& b){
        if(!packed(b))return false;
        int price=b.pl.price(b.c[stock[pending]]);
        if(b.pl.gold<price||sold[pending])return false;
        b.pl.gold-=price;sold[pending]=true;
        b.keepPacked();pending=-1;original.clear();return true;
    }
    void cancel(Battle& b){
        if(pending<0)return;
        b.bag.items=std::move(original);pending=-1;
    }
};

struct Visit {
    Room type=Room::Start;
    bool used=false;
    string result;
    void enter(Room t,Player& player){
        type=t;used=false;result.clear();
        if(t==Room::Inn){
            if(player.role==Vampire){used=true;result="吸血鬼無法在旅店回復生命";return;}
            used=true;
            if(player.hp==player.maxhp){
                player.maxhp+=8;player.hp=player.maxhp;
                result="生命上限 +8　 "+to_string(player.maxhp-8)+" → "+to_string(player.maxhp);
            }else{
                int gain=player.innHeal();player.hp+=gain;
                result="已恢復 "+to_string(gain)+" 點生命";
            }
        }
    }
    bool repair(Pack& pack,int i){
        if(type!=Room::Forge||used||i<0||i>=int(pack.items.size()))return false;
        auto& a=pack.items[i];const auto& w=pack.c[a.id];
        if(a.slot!=Bag||a.life<=0||a.life>=w.life)return false;
        result=w.name+"   "+to_string(a.life)+" → "+to_string(w.life);
        a.life=w.life;used=true;return true;
    }
    bool train(Player& p,int h){
        if(type!=Room::Dojo||used||(h!=Left&&h!=Right))return false;
        result=string(h==Left?"左手":"右手")+"熟練度  "+to_string(p.skill[h])+" → "+to_string(p.skill[h]+8);
        p.skill[h]+=8;used=true;return true;
    }
};
} // namespace wo
