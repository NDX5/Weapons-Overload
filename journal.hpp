#pragma once
#include "journey.hpp"
#include <type_traits>
namespace wo {
// The save file contains values only, never resource pointers or transient UI handles.
template<class Stream> struct Archive {
    Stream& stream;
    int version=9;
    static constexpr bool reading=std::is_base_of_v<std::istream,Stream>;
    static void require(bool yes){if(!yes)throw std::runtime_error("Invalid save");}
    template<class T>void value(T& v){
        if constexpr(std::is_enum_v<T>){
            int n=0;if constexpr(!reading)n=int(v);
            value(n);if constexpr(reading)v=T(n);
        }else if constexpr(std::is_same_v<T,string>){
            if constexpr(reading)stream>>std::quoted(v);else stream<<std::quoted(v)<<' ';
        }else if constexpr(std::is_same_v<T,V>){value(v.x);value(v.y);}
        else if constexpr(std::is_same_v<T,Conditions>){value(v.burn);value(v.slow);value(v.blind);}
        else {
            if constexpr(reading)stream>>v;else stream<<v<<' ';
        }
        require(bool(stream));
    }
    template<class... Ts>void operator()(Ts&... fields){(value(fields),...);}
    template<class T,class F>void list(T& items,int maxSize,F fn){
        int n=int(items.size());value(n);require(n>=0&&n<=maxSize);
        if constexpr(reading)items.resize(n);
        for(auto& item:items)fn(item);
    }
    template<class T>void series(T& v,int maxSize){list(v,maxSize,[&](auto& i){value(i);});}
    void inventory(vector<Item>& v){
        list(v,4096,[&](Item& i){
            (*this)(i.id,i.life,i.p,i.angle,i.flip,i.slot);
            require(i.id>=1&&i.id<=weaponCount&&i.slot>=0&&i.slot<=Thrown);
        });
    }
    void path(Path& p){series(p.nodes,200);value(p.length);}
};

struct Journal:Journey {
    bool persistent=false,classLocked=false,saveError=false;
    Page active=Title;
    int music=45,sound=60;
    array<int,4> choices{};
    vector<int> picks;
    int groundPage=0;
    string location="expedition.dat";
    void setDeveloper(bool enabled){
        b.dev=enabled;
        // A paused battle or purchase still owns its current room. In that
        // case toRoute() applies the checkpoint after the player finishes it.
        if(!enabled&&active==Route&&route.freeProgress>=0){
            route.resumeRoute();locate();tip.clear();
        }
    }
    void drawChoices(){
        vector<int> ids(baseWeaponCount);std::iota(ids.begin(),ids.end(),1);
        std::stable_sort(ids.begin(),ids.end(),[&](int i,int j){return cat[i].price<cat[j].price;});
        ids.resize(15);
        for(int id=1;id<=availableWeapons(b.growth.wins);++id)
            if(isBow(id)&&std::find(ids.begin(),ids.end(),id)==ids.end())ids.push_back(id);
        std::shuffle(ids.begin(),ids.end(),b.rng);
        std::copy_n(ids.begin(),4,choices.begin());
        for(int id:choices)b.record(id);
        picks.clear();page=active=Starter;
    }
    void noteDiscoveries(){
        if(page==Fight)for(const Enemy& e:b.foes)if(b.seen(e))b.record(e.weapon);
        if(page==Shop)for(int i:market.stock)b.record(i);
        if(page==Loot||page==Inventory||page==Purchase)
            for(auto& item:b.bag.items)if(item.slot<=Ground)b.record(item.id);
    }
    void sync(){
        if(page>=Starter&&page<=Service)active=page;
        if(page==Victory||page==Defeat)active=Title;
        noteDiscoveries();
    }
    void restorePack(){
        // Apply the same limits to the live pack and purchase rollback snapshot.
        auto migrate=[&](vector<Item>& items){
            for(auto& item:items)item.life=min(item.life,cat[item.id].life);
            Pack tmp(cat);tmp.area=b.packArea();tmp.items.swap(items);
            bool fit=tmp.repack();
            tmp.items.swap(items);return fit;
        };
        bool fit=migrate(b.bag.items);
        bool cancelFit=migrate(market.original);
        b.bag.area=b.packArea();
        if(!fit||!cancelFit){
            // Avoid silently deleting equipment or a pending purchase.
            b.bag.area=b.pl.role==Merchant?Box{424,164,432,374}:Box{460,173,360,356};
        }
        for(auto& e:b.foes)if(e.weapon)e.life=e.boss?cat[e.weapon].life:min(e.life,cat[e.weapon].life);
    }
    template<class T>void transfer(Archive<T>& a){
        auto verify=Archive<T>::require;
        a(classLocked,b.chosen,b.shell,music,sound,b.dev,active,b.rng);
        // WO4–6 stored exactly 51 entries per table, including unarmed.
        const int lastId=a.version<7?baseWeaponCount:weaponCount;
        if constexpr(Archive<T>::reading)b.found.fill(false);
        for(int id=0;id<=lastId;++id)a(b.found[id]);
        verify(b.chosen>=0&&b.chosen<RoleCount&&music>=0&&music<=100&&sound>=0&&sound<=100);
        verify(active==Title||(active>=Starter&&active<=Service));
        // Victory returns to Title. Save the winning stats before any early return.
        auto& g=b.growth;
        if(a.version>=6){
            a(g.wins,g.left,g.right,g.maxhp,g.bagLevel);
            verify(g.wins>=0&&g.wins<=1000000&&g.bagLevel>=0&&g.bagLevel<=Player::maxBagLevel);
            verify(!g.wins||(g.maxhp>=roster[b.chosen].hp&&g.maxhp<=50000000&&
                    g.left>=0&&g.left<=50000000&&g.right>=0&&g.right<=50000000));
        }else if constexpr(Archive<T>::reading)g={};
        if(a.version>=8){
            a.inventory(nextGear);
            for(const Item& i:nextGear)verify(i.slot==Bag);
        }else if constexpr(Archive<T>::reading)nextGear.clear();
        if(active==Title)return;
        if(active==Starter){
            for(int& id:choices){a(id);verify(id>0&&id<=weaponCount);}
            a.series(picks,2);for(int id:picks)verify(std::find(choices.begin(),choices.end(),id)!=choices.end());
            return;
        }
        a.list(route.stops,64,[&](Stop& n){
            a(n.type,n.depth,n.terrain,n.pos,n.name);a.series(n.next,8);
            if(a.version>=9)a(n.saleUsed);
            else if constexpr(Archive<T>::reading)n.saleUsed=false;
            verify(int(n.type)>=0&&int(n.type)<=6&&n.depth>=0&&n.depth<=10);
            if(n.type==Room::Combat||n.type==Room::Boss)verify(n.terrain>=0&&n.terrain<int(b.maps.size()));
        });
        if(a.version>=9)a(b.uniqueOffered);
        a.series(route.trail,12);verify(!route.trail.empty());
        auto validNode=[&](int id){verify(id>=0&&id<int(route.stops.size()));};
        for(auto& node:route.stops)for(int id:node.next)validNode(id);
        for(int id:route.trail)validNode(id);
        a(overview,offset,groundPage,forgePage,visit.type,visit.used,visit.result);
        for(int& id:market.stock){a(id);verify(id>=0&&id<=weaponCount);}
        for(auto& sold:market.sold)a(sold);
        a(market.pending);verify(market.pending>=-1&&market.pending<4);
        if(active==Purchase)verify(market.pending>=0);
        a.inventory(market.original);
        Player& p=b.pl;
        if constexpr(Archive<T>::reading){
            p.choose(b.chosen,b.shell);
        }
        a(p.p,p.hp,p.energy,p.ap,p.skill[1],p.skill[2],p.gold,p.attacks,p.blocks,p.stun,p.stunned,p.status);
        if(a.version>=6){
            a(p.maxhp,p.bagLevel);
            verify(p.maxhp>=roster[b.chosen].hp&&p.maxhp<=50000000&&p.bagLevel>=0&&p.bagLevel<=Player::maxBagLevel);
        }
        for(int h:{Left,Right}){
            if(a.version<9){int oldBroken=0;a(oldBroken);}
            if constexpr(Archive<T>::reading)p.damage[h].fill(0);
            for(int id=0;id<=lastId;++id){
                a(p.damage[h][id]);verify(p.damage[h][id]>=0&&p.damage[h][id]<(1LL<<60));
            }
        }
        if constexpr(Archive<T>::reading){
            // Old saves credited both hands with the same two-handed hit.
            if(a.version<9)for(int i=1;i<=lastId;i++)if(cat[i].two()&&p.damage[Left][i]==p.damage[Right][i])
                p.damage[Right][i]=0;
        }
        a.inventory(b.bag.items);
        if(active==Purchase){
            const int id=market.stock[market.pending];
            verify(id>0);
            const size_t count=a.version<8?1:offerCount(id);
            verify(b.bag.items.size()==market.original.size()+count);
            if constexpr(Archive<T>::reading){
                if(a.version<8)b.bag.addOffer(id,1);
            }
        }
        a.list(p.guards,2,[&](Player::Guard& g){a(g.hand,g.index,g.value);verify(g.index>=-1&&g.index<int(b.bag.items.size()));});
        a(b.stage,b.difficulty,b.level,b.round,b.score,b.reward,b.paid,b.step,b.timer,b.won,b.dead,b.bossStage,b.log);
        verify(b.stage>=0&&b.stage<int(b.maps.size())&&b.difficulty>=0&&b.difficulty<=4&&b.level>=0&&b.level<=8);
        a.list(b.foes,20,[&](Enemy& e){
            a(e.p,e.last,e.status,e.hp,e.maxhp,e.weapon,e.life,e.guard,e.stun,e.hand,e.aware,e.search,e.armored,e.boss,e.fled,e.escaping);
            verify(e.weapon>=0&&e.weapon<=weaponCount&&(e.hand==Left||e.hand==Right));
            const int maxLife=cat[arrowId].life;
            if(a.version>=9){
                for(int& life:e.quiver){a(life);verify(life>=0&&life<=maxLife);}
                a.series(e.fallenArrows,3);
                for(int life:e.fallenArrows)verify(life>0&&life<=maxLife);
                a.list(e.burnSources,4096,[&](Enemy::BurnSource& s){
                    a(s.hand,s.id);verify((s.hand==Left||s.hand==Right)&&s.id>0&&s.id<=weaponCount);
                });
                verify(int(e.burnSources.size())<=e.status.burn);
            }else{
                int count=e.arrows(),fallen=int(e.fallenArrows.size());
                if(a.version==8){
                    a(count,fallen);verify(count>=0&&count<=3&&fallen>=0&&fallen<=3-count);
                }
                if constexpr(Archive<T>::reading){
                    e.supplyArrows(cat);e.burnSources.clear();
                    if(a.version==8){
                        e.quiver.fill(0);std::fill_n(e.quiver.begin(),min(enemyArrows,count),maxLife);
                        e.fallenArrows.assign(fallen,maxLife);
                    }
                }
            }
            a.series(e.plan,4);for(auto act:e.plan)verify(act>=Patrol&&act<=Warning);
        });
        if constexpr(Archive<T>::reading){
            if(a.version<9){
                // Previous versions never stored a run-level rarity flag.
                b.uniqueOffered=false;
                for(int id:market.stock)if(cat[id].unique())b.uniqueOffered=true;
                for(auto& i:b.bag.items)if(cat[i.id].unique())b.uniqueOffered=true;
                for(auto& e:b.foes)if(!e.boss&&cat[e.weapon].unique())b.uniqueOffered=true;
            }
        }
        if(a.version==4)b.spentAction=b.resting=false;
        else a(b.spentAction,b.resting);
        a.path(b.walking);a(b.walked);
        auto& m=b.movingFoe;a(m.index,m.stop,m.travelled);a.path(m.path);
        verify(!m.active()||(m.index<int(b.foes.size())&&!m.path.nodes.empty()));
        verify(b.step>=-1&&b.step<=int(b.foes.size())*4);
    }
    void save(){
        sync();if(!persistent||saveError)return;
        try{
            std::ofstream f(location+".tmp",std::ios::trunc);
            f<<"WO9 "<<std::setprecision(9);
            Archive<std::ofstream> ar{f};transfer(ar);
            // Keep the existing optional checkpoint and facing records.
            f<<"END\n";
            if(active>=Route&&active<=Service&&route.freeProgress>=0)
                f<<"DEV_PROGRESS "<<route.freeProgress<<'\n';
            if(active==Fight||active==Inventory){
                f<<"FACING "<<int(b.pl.pose.direction);
                for(auto& e:b.foes)f<<' '<<int(e.pose.direction);
                f<<'\n';
            }
            f.close();if(!f)throw std::runtime_error("Save write failed");
            std::filesystem::rename(location+".tmp",location);
        }catch(...){saveError=true;}
    }
    void loadProfile(){
        persistent=true;b.mirror=Mirror::load();
        std::ifstream f(location);if(!f)return;
        try{
            string magic;f>>magic;
            if(magic.size()!=3||magic.substr(0,2)!="WO"||magic[2]<'4'||magic[2]>'9')throw std::runtime_error("Unknown save");
            Archive<std::ifstream> ar{f,magic.back()-'0'};transfer(ar);f>>magic;
            if(magic!="END")throw std::runtime_error("Truncated save");
            route.freeProgress=-1;
            if(active>=Route&&active<=Service){
                f>>std::ws;
                if(f.peek()=='D'){
                    int id;
                    if(!(f>>magic>>id)||magic!="DEV_PROGRESS"||id<=0||!route.visited(id))
                        throw std::runtime_error("Invalid developer checkpoint");
                    route.freeProgress=id;
                    if(active==Route&&!b.dev){route.resumeRoute();locate();}
                }
            }
            b.fx={};b.pl.pose={};
            for(auto& e:b.foes){e.pose={};e.pose.direction=facing(b.pl.p-e.p);}
            if((active==Fight||active==Inventory)&&f>>magic&&magic=="FACING"){
                auto readDirection=[&](Pose& p){
                    int dir;
                    if(f>>dir&&dir>=0&&dir<4)p.direction=Facing(dir);
                };
                readDirection(b.pl.pose);
                if(ar.version<7){
                    int oldTarget;V oldAim;
                    f>>oldTarget>>oldAim.x>>oldAim.y;
                }
                for(auto& e:b.foes)readDirection(e.pose);
            }
            if(active>=Route&&active<=Service)restorePack();
        }catch(...){saveError=true;active=Title;classLocked=false;b.dev=false;b.chosen=Hero;music=45;sound=60;}
    }
    void resetProfile(){
        if(persistent){
            std::error_code err;
            for(string path:{location,location+".tmp",string("mirror.dat"),string("mirror.dat.tmp")}){
                std::filesystem::remove(path,err);
                if(err){saveError=true;page=Title;return;}
            }
        }
        b.mirror=Mirror{};b.growth={};b.chosen=Hero;b.shell=b.dev=false;classLocked=saveError=false;
        b.found.fill(false);picks.clear();nextGear.clear();choices={};b.prepareRun({});
        route={};market={};visit={};music=45;sound=60;page=active=Title;
    }
};
} // namespace wo
