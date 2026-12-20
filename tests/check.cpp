#include "../battle.hpp"
#include <set>
using namespace wo;

static void checkCombatUpdate(const Catalog& catalog){
    Battle b(catalog,456789);
    assert(bagArea.w<360&&bagArea.h<356&&merchantBagArea.w<432&&merchantBagArea.h<374);
    // Every legal pair must fit. Long late-game weapons can be repositioned.
    for(int id=1;id<=weaponCount;id++){
        b.prepareRun({id,id});
        for(int i=0;i<2;i++){
            auto& item=b.bag.items[i];
            assert(item.slot==Bag&&b.bag.fits(item,i));
            for(V p:item.polygon(catalog))assert(bagArea.has(p));
        }
    }
    b.reset({25,22},0);Item outside=b.bag.items[0];
    outside.p={358,345};assert(!b.bag.fits(outside,0));

    b.foes.resize(1);Enemy& e=b.foes[0];
    e.p={310,319};e.last=b.pl.p;e.aware=true;e.weapon=3;e.plan={Chase,Hit};
    b.endTurn();b.update(.13f);
    assert(b.movingFoe.active()&&b.busy()&&b.step==1);
    for(int i=0;i<10;i++){
        V before=e.p;
        b.update(1.f/60);
        assert(e.p.x<before.x&&dist(before,e.p)<=5.01f);
        assert(b.step==1&&b.pl.hp==100);
    }
    while(b.movingFoe.active())b.update(1.f/60);
    assert(fabs(dist(e.p,{310,319})-b.moveBudget(e))<.01f&&b.step==1);
    b.update(.08f);assert(b.step==2&&b.fx.left>0);
    for(auto action:{Retreat,Patrol}){
        b.start(0);b.foes.resize(1);
        auto& a=b.foes[0];a.p={180,319};a.weapon=3;a.plan={action};
        b.endTurn();b.update(.13f);
        assert(b.movingFoe.active());
        V from=a.p;b.update(1.f/60);
        assert(dist(a.p,from)>0&&dist(a.p,from)<6);
        while(b.movingFoe.active())b.update(1.f/60);
        assert(b.world().valid(a.p));
    }
    b.start(0);b.foes.resize(1);auto& foe=b.foes[0];
    foe.p={300,319};foe.last=b.pl.p;foe.weapon=3;foe.aware=true;foe.plan={Chase,Chase,Block};
    // Walk into range without entering/leaving the enemy's field of view.
    b.beginMove({208,319});b.update(1);
    assert(foe.plan.size()==3&&foe.plan[2]==Block);
    for(auto i:foe.plan)assert(i==Hit||i==Block||i==Retreat);
    foe.plan={Hit};b.beginMove({124,319});b.update(1);
    assert(foe.plan[0]==Hit);b.act(foe,Hit);assert(b.fx.label=="閃過");
    foe.weapon=8;foe.p={180,319};foe.plan={Chase};
    b.notice(foe);assert(foe.plan[0]==Chase); // too near a spear
    b.pl.p={114,319};b.notice(foe);assert(foe.plan[0]!=Chase);
    foe.aware=false;foe.search=true;foe.plan={Chase,Block,Hit};
    b.notice(foe);assert(foe.aware&&foe.plan.size()==3);
    assert(foe.plan[0]!=Chase&&foe.plan[1]==Block&&foe.plan[2]==Hit);
    b.pl.p={118,200};foe.p={306,200};foe.aware=false;foe.search=true;
    foe.plan={Chase};foe.weapon=16;b.notice(foe);assert(foe.plan[0]==Chase); // blocked
    bool separated=false;
    foe.aware=true;foe.search=false;foe.p={340,319};foe.hp=foe.maxhp;
    for(int id=0;id<=weaponCount;id++){
        foe.weapon=id;
        for(int d=28;d<240;d++)for(int trial=0;trial<10;trial++){
            foe.last={340.f-d,319};b.plan(foe);
            for(size_t i=1;i<foe.plan.size();i++)
                assert(!Battle::reversal(foe.plan[i-1],foe.plan[i]));
            if(foe.plan==vector<Intent>{Chase,Hit,Retreat})separated=true;
        }
    }
    assert(separated);
    std::cout<<"Animated movement, "<<(weaponCount+1)*2120<<" intent plans, attack range and smaller backpack OK\n";
}
static void checkRest(const Catalog& catalog){
    Battle b(catalog,17);
    auto setup=[&](int role=Hero,int level=0)->Enemy&{
        b.chosen=role;b.reset({},level);b.foes.resize(1);b.dev=false;
        auto& e=b.foes.front();e.p=e.last={410,319};e.plan={Idle};e.weapon=2;
        b.pl.energy=22;return e;
    };
    auto advance=[&](){
        b.update(.14f);assert(b.movingFoe.active());
        while(b.movingFoe.active())b.update(.02f);
    };
    auto& e=setup();b.endTurn();
    assert(b.resting&&b.pl.energy==52&&e.plan==vector<Intent>{Patrol}&&!e.aware);
    advance();assert(e.p.x<410&&e.aware);
    b.update(1);assert(!b.resting&&b.pl.ap==3);
    auto& wall=setup();b.pl.p={160,140};wall.p=wall.last={346,140};
    auto before=b.world().route(wall.p,b.pl.p,{}).length;
    b.endTurn();advance();
    assert(b.world().route(wall.p,b.pl.p,{}).length<before&&wall.p.y>140);
    assert(!wall.aware&&!wall.search&&wall.last.x==346&&wall.last.y==140);
    auto& idle=setup();b.spend(1,2);b.endTurn();assert(!b.resting&&idle.plan.front()==Idle);
    auto& rogue=setup(Rogue);assert(b.pl.ap==4);b.spend(1,2);b.endTurn();
    assert(!b.resting&&rogue.plan.front()==Idle);
    setup(Rogue);b.endTurn();assert(b.resting&&b.foes[0].plan.front()==Patrol);
    setup(Hero,11);assert(b.pl.ap==2);b.endTurn();assert(b.resting);
    setup();b.pl.ap=0;b.pl.stunned=true;b.endTurn();assert(!b.resting);
    setup();b.dev=true;b.spend(1,2);b.endTurn();assert(!b.resting);
    setup();b.foes.resize(5,b.foes[0]);b.foes[0].aware=true;b.foes[1].search=true;
    b.foes[2].stun=1;b.foes[3].status.slow=1;b.foes[4].plan={Sense};b.endTurn();
    for(int i=0;i<4;++i)assert(b.foes[i].plan.front()==Idle);
    assert(b.foes[4].plan==vector<Intent>{Patrol});
    int flesh=0,shell=0;
    for(int id=1;id<=weaponCount;++id){
        auto& w=catalog[id];
        assert(!w.has("屬性克制"));
        if(w.has("血肉克制")){++flesh;assert(w.matchup(false)==1.4f&&w.matchup(true)==.7f);}
        else if(w.has("甲殼克制")){++shell;assert(w.matchup(false)==.7f&&w.matchup(true)==1.4f);}
        else assert(w.matchup(false)==1&&w.matchup(true)==1);
        if(id==baseWeaponCount)assert(flesh==5&&shell==4);
    }
    assert(flesh>5&&shell>4);
    std::cout<<"Rest patrol, vision, pathing, AP exceptions and "<<flesh+shell<<" matchup tags OK\n";
}
int main(){
  try{
    Catalog c;checkRest(c);checkCombatUpdate(c);Battle b(c,10001);
    for(int j=0;j<int(b.maps.size());j++){
        auto& m=b.maps[j];assert(m.valid(m.start));
        for(int i=0;i<1000;i++){
            auto pts=m.generate(5,Battle::vision,b.rng);
            for(auto p:pts){
                assert(m.valid(p));assert(!m.sees(p,m.start,Battle::vision));
                if(i<10)assert(m.route(m.start,p,{}).length<1e5);
                for(auto q:pts)if(dist(p,q)>0)assert(dist(p,q)>90);
            }
        }
        auto poly=m.visible(m.start);assert(inside(m.start,poly));
        for(int y=91;y<546;y+=7)for(int x=34;x<1246;x+=7){
            V pt{float(x)+.31f,float(y)+.41f};
            if(m.valid(pt)&&inside(pt,poly)!=m.clear(pt,m.start)){
                // Allow subpixel rounding only on the shadow boundary.
                bool edge=false;
                for(V d:Box{-.06f,-.06f,.12f,.12f}.corners())
                    if(m.clear(m.start,pt+d)!=m.clear(m.start,pt))edge=true;
                if(!edge){std::cerr<<"visibility "<<j<<" "<<x<<" "<<y<<"\n";return 1;}
            }
        }
        std::cout<<"map "<<j+1<<" OK\n";
    }
    for(int id=1;id<=weaponCount;id++){
        b.reset({id},0);
        assert(b.bag.fits(b.bag.items[0],0));assert(!b.bag.fits(b.bag.items[0]));
        assert(b.bag.equip(0,Right));
        assert((b.bag.hand(Left)>=0)==c[id].two());
        assert(c[id].crit(44)<=c[id].chance(44));
    }
    b.reset({2,5},0);
    assert(b.bag.equip(0,Left));assert(b.bag.equip(1,Right));assert(b.bag.items[0].slot==Bag);
    assert(b.bag.hand(Right)==1&&b.bag.hand(Left)==1);
    b.reset({5},0);b.pl.skill[1]=b.pl.skill[2]=150;
    b.bag.equip(0,Right);b.foes.resize(2);
    b.foes[0].p={204,319};b.foes[1].p={204,354};
    assert(b.attack(Right,0,Strike));
    assert(b.bag.items[0].life==c[5].life-1&&b.pl.energy==100-c[5].cost&&b.pl.ap==2);
    assert(b.foes[0].hp<30&&b.foes[1].hp<30);
    b.reset({1},0);b.guard(Left);b.guard(Right);assert(b.pl.guards.size()==2);
    b.pl.cancel(Left);assert(!b.pl.locked(Left)&&b.pl.locked(Right));
    b.foes[0].p={220,319};b.foes[0].weapon=1;b.act(b.foes[0],Hit);
    assert(b.fx.label=="閃過"&&b.pl.hp==100);
    b.reset({1},4);b.bag.equip(0,Right);b.pl.skill[2]=130;b.bag.items[0].life=1;
    b.foes.resize(1);b.foes[0].p=b.pl.p+V{38,0};b.foes[0].boss=true;b.foes[0].hp=1;
    b.attack(Right,0,Strike);assert(b.won&&b.bag.items[0].slot==Lost&&b.pl.successor(b.bag).arms[2]==1);
    // All three unarmed strikes are independent of proficiency.
    b.reset({},0);b.pl.skill[2]=-800;
    b.foes[0].p={159,319};b.foes[0].hp=100;
    for(int j=0;j<3;j++)assert(b.attack(Right,0,Strike));
    assert(b.foes[0].hp==82&&b.pl.ap==0);
    // A throw that misses still wears the knife once, then returns on victory.
    b.reset({1},0);b.pl.skill[2]=-200;b.bag.equip(0,Right);
    b.foes[0].p={209,319};int oldhp=b.foes[0].hp;
    assert(!b.attack(Right,0,Strike)&&b.pl.ap==3);
    assert(b.attack(Right,0,Toss)&&b.foes[0].hp==oldhp);
    assert(b.bag.items[0].slot==Thrown&&b.bag.items[0].life==c[1].life-1);
    b.loot();assert(b.bag.items[0].slot==Bag);
    // Guard order and durability.
    b.reset({14,2},0);b.bag.equip(0,Left);b.bag.equip(1,Right);
    b.pl.skill[1]=b.pl.skill[2]=200;
    b.guard(Right);b.guard(Left);
    assert(b.bag.items[1].life==c[2].life);
    b.foes[0].p={159,319};b.foes[0].weapon=0;b.act(b.foes[0],Hit);
    assert(b.bag.items[1].life==c[2].life-1&&b.bag.items[0].life==c[14].life);
    b.act(b.foes[0],Hit);assert(b.bag.items[0].life==c[14].life-1);
    // The highest damage comes from a two-handed weapon. All attempts enter resolve.
    b.pl.damage[1][5]=80;b.pl.attacks=4;
    auto m=b.pl.successor(b.bag);
    assert(m.arms[1]==5&&m.arms[2]==5&&fabs(m.resolve-4.f/6)<.0001);
    b.start(4,true);b.mirror=m;b.foes[0].weapon=5;b.enemyWear(b.foes[0]);
    assert(b.foes[0].weapon==5);
    b.reset({2},0);b.beginMove({1200,330});assert(!b.busy()&&b.pl.ap==3);
    b.beginMove({154,319});b.update(.1);assert(!b.busy()&&b.pl.ap==2&&b.pl.energy==96);
    for(int i=0;i<100;i++){
        b.reset({2,1,14},i%b.maps.size());
        for(int j=0;j<12&&!b.dead&&!b.won;j++){
            b.endTurn();
            for(int k=0;k<40&&b.step>=0&&!b.dead&&!b.won;k++)b.update(1);
            assert(b.dead||b.won||b.step<0);
            for(auto& e:b.foes)if(e.active()){
                assert(b.world().valid(e.p));assert(dist(e.p,b.pl.p)>=27.98);
                for(auto& t:b.foes)if(t.active()&&&t!=&e)assert(dist(e.p,t.p)>=27.98);
            }
        }
    }
    std::cout<<weaponCount<<" weapons, 100000 spawns, guard, area, dodge, boss, 100 AI simulations OK\n";
  }catch(std::exception& e){std::cerr<<e.what();return 1;}
}
