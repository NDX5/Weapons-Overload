#include "../expedition.hpp"
#include <set>
using namespace wo;

static void checkRoutes(Battle& b){
    Expedition route;
    std::mt19937 rng(7719);
    long long totalPaths=0;
    for(int trial=0;trial<10000;++trial){
        route.generate(b.maps,rng);
        auto& nodes=route.stops;
        assert(route.current()==0&&route.here().type==Room::Start);
        assert(!route.travel(int(nodes.size())-1));
        vector<int> ways(nodes.size());
        ways[0]=1;
        std::set<Room> types;
        for(int i=0;i<(int)nodes.size();i++){
            auto& n=nodes[i];types.insert(n.type);
            assert(!n.name.empty()&&ways[i]>0);
            bool boss=n.type==Room::Boss;
            assert(boss==(i==int(nodes.size())-1));
            assert(boss==n.next.empty());
            if(n.type==Room::Combat)assert(n.terrain>=0&&n.terrain<int(b.maps.size()));
            for(int j:n.next){
                assert(j>i&&j<(int)nodes.size()&&nodes[j].depth==n.depth+1);
                ways[j]+=ways[i];
            }
        }
        assert(types.size()==7);
        assert(nodes.back().depth==10&&ways.back()>1);
        totalPaths+=ways.back();
        while(route.here().type!=Room::Boss){
            int prev=route.current();
            auto& next=route.here().next;
            int dest=next[rng()%next.size()];
            assert(route.travel(dest));
            assert(!route.travel(prev)&&!route.travel(dest));
        }
        assert(route.trail.size()==11);
    }
    std::cout<<"10000 maps, "<<totalPaths<<" paths all end at the sole boss in 10 steps\n";
}
static void checkMarket(Battle& b){
    Market m;
    b.prepareRun({1,5,3});
    for(int i=1;i<=weaponCount;i++)assert(b.c[i].price>0);
    for(int i=0;i<1000;i++){
        m.refresh(b);std::set<int> stock(m.stock.begin(),m.stock.end());
        assert(stock.size()==4&&*stock.begin()>0&&*stock.rbegin()<=baseWeaponCount);
    }
    m.stock={2,3,4,5}; // Test single-item payment separately from the bow bundle tests.
    int price=b.c[m.stock[0]].price;
    b.pl.gold=price-1;assert(!m.reserve(b,0));
    b.pl.gold=price;assert(m.reserve(b,0));assert(!m.reserve(b,1));
    assert(!m.pay(b)&&b.pl.gold==price&&!m.sold[0]);
    auto& items=b.bag.items;
    items.front().slot=Ground;items[1].flip=true;m.cancel(b);
    assert(items.size()==3&&!items[1].flip&&items.front().slot==Bag&&b.pl.gold==price);
    assert(m.reserve(b,0));assert(items.back().life==b.c[m.stock[0]].life);
    items[1].slot=Ground;
    assert(b.bag.stow(3,startingPosition(3)));assert(m.pay(b));
    assert(items.size()==3&&items.back().id==m.stock[0]&&b.pl.gold==0);
    b.pl.gold=price;
    assert(m.sold[0]&&!m.reserve(b,0)&&!m.pay(b));
    m.refresh(b);assert(!m.sold[0]);

    Visit v;b.pl.hp=2;v.enter(Room::Inn,b.pl);assert(b.pl.hp==52&&b.pl.maxhp==100);
    v.enter(Room::Inn,b.pl);assert(b.pl.hp==100&&b.pl.maxhp==100);
    v.enter(Room::Inn,b.pl);assert(b.pl.hp==108&&b.pl.maxhp==108);
    items[1].life=2;
    v.enter(Room::Forge,b.pl);
    assert(!v.repair(b.bag,0)&&v.repair(b.bag,1)&&items[1].life==b.c[items[1].id].life);
    items[0].life=1;assert(!v.repair(b.bag,0));
    v.enter(Room::Dojo,b.pl);
    int left=b.pl.skill[1],right=b.pl.skill[2];
    assert(v.train(b.pl,Right)&&!v.train(b.pl,Left));
    assert(b.pl.skill[1]==left&&b.pl.skill[2]==right+8);
    b.start(2,false,0);assert(b.foes.size()==3&&b.pl.skill[2]==right+8);
    for(auto& e:b.foes)e.hp=0;
    b.foes[0].hp=12;b.foes[0].fled=true;
    b.check();assert(b.won);assert(b.payout()==30&&b.payout()==0);
    assert(b.pl.gold==price+30);b.start(1,false,4);
    assert(b.foes.size()==5&&b.pl.gold==price+30);
    b.prepareRun({1,3});assert(!b.pl.gold&&b.pl.skill[2]==right);
    std::cout<<"Store, reservation rollback, single-use services, gold and carryover OK\n";
}
static void checkFreeChoice(Battle& b){
    Expedition route;
    std::mt19937 rng(12345);
    for(int trial=0;trial<200;++trial){
        route.generate(b.maps,rng);
        assert(route.freeProgress<0&&route.current()==0);
        const int boss=int(route.stops.size())-1;
        for(int id:{-1,0,boss+1})assert(!route.travel(id,true));
        for(int i=1;i<=boss;++i)assert(route.open(i,true));
        int best=0;
        for(int i=0;i<200;i++){
            int dest=1+int(rng()%(boss-1));
            assert(route.travel(dest,true));
            if(route.stops[dest].depth>=route.stops[best].depth)best=dest;
            assert(route.resumePoint()==best&&route.current()==dest&&route.trail.size()<=11);
        }
        route.resumeRoute();
        assert(route.current()==best&&route.freeProgress<0);
        auto connected=route.here().next;
        for(int i=0;i<=boss;++i)
            assert(route.open(i)==(std::find(connected.begin(),connected.end(),i)!=connected.end()));
        assert(route.travel(boss,true)&&route.here().type==Room::Boss);
    }
    std::cout<<"Free choice, bounded replays, furthest column and last visit ties OK\n";
}
static void checkSkill(Battle& b){
    for(int hand:{Left,Right})for(int id:{2,5}){
        b.reset({id},0);b.bag.equip(0,hand);
        b.pl.skill[hand]=-150;
        int other=b.pl.skill[3-hand];
        b.foes.resize(2);b.foes[0].p={186,319};b.foes[1].p={186,362};
        b.guard(hand);assert(b.pl.skill[hand]==-149&&b.pl.skill[3-hand]==other);
        assert(b.attack(hand,0,Strike));assert(b.pl.skill[hand]==-148&&b.pl.skill[3-hand]==other);
        b.pl.ap=0;assert(!b.attack(hand,0,Strike));b.guard(hand);
        assert(b.pl.skill[hand]==-148);
        b.pl.ap=2;b.pl.skill[hand]=300;
        assert(b.attack(hand,0,Strike));b.guard(hand);
        assert(b.pl.skill[hand]==300);
    }
    b.reset({},0);b.foes[0].p={161,319};
    int skill=b.pl.skill[Left];b.attack(Left,0,Strike);b.guard(Left);
    assert(b.pl.skill[Left]==skill);
    std::cout<<"Failed attack and block grant exactly +1 to initiating hand only\n";
}
int main(){
    Catalog c;Battle b(c,9911);
    checkRoutes(b);checkFreeChoice(b);checkMarket(b);checkSkill(b);
}
