#include "../expedition.hpp"
using namespace wo;
int main(){
    Catalog c;Battle b(c,91);
    int climates[4]{},effects[3]{};
    for(auto& m:b.maps)++climates[m.climate];
    assert(climates[Normal]==11&&climates[Cold]==3&&climates[Hot]==3&&climates[Dark]==3);
    for(int id=26;id<=50;id++){
        int n=0,k=0;
        for(auto t:{"遲緩","燃燒","失明"}){
            if(c[id].has(t)){++n;++effects[k];}
            ++k;
        }
        assert(n<=1);
    }
    for(int n:effects)assert(n==5);
    for(int role=0;role<RoleCount;++role)for(bool armor:{false,true}){
        b.shell=armor;b.chosen=role;b.reset({1,3},0);
        auto& p=b.pl;auto& stats=roster[role];
        assert(p.hp==stats.hp&&p.energy==stats.energy&&p.ap==(role==Rogue?4:3));
        assert((p.price(c[3])==27)==(role==Merchant));
        assert((b.bag.area.w>bagArea.w)==(role==Merchant));
        p.hp=18;p.energy=31;b.awardKill(Enemy{});
        assert(p.hp==(role==Vampire?38:18)&&p.energy==(role==Vampire?51:31));
        Visit v;v.enter(Room::Inn,p);assert(p.hp==(role==Vampire?38:18+(stats.hp+1)/2));
        p.hp=p.maxhp;v.enter(Room::Inn,p);
        assert(p.hp==p.maxhp&&p.maxhp==stats.hp+(role==Vampire?0:8));
        b.start(11);assert(p.ap==stats.ap-(role!=Elf));
        if(role!=Elf){p.status.slow=1;assert(b.actionLimit()==stats.ap-2);}
        b.start(14);p.status.burn=role==Elf?0:2;int hp=p.hp;b.endTurn();
        assert(p.hp==hp-(role==Elf?0:4));
        b.start(17);assert(b.sight()==((role==Wolf||role==Elf||role==Vampire)?3000:174));
        b.mirror=p.successor(b.bag);assert(b.mirror.role==role&&b.mirror.shell==armor);
        b.mirror.arms[Right]=36;b.mirror.skill[Right]=200;
        b.start(4,true);auto& e=b.foes.front();
        assert(e.plan.size()==(role==Rogue?4:3)&&e.armored==armor&&b.immune(e)==(role==Elf));
        e.p=p.p+V{50,0};b.act(e,Hit);
        assert(p.status.burn==(role==Elf?0:2));
        assert(b.c[23].matchup(armor)==(armor?1.4f:.7f));
    }
    b.chosen=Hero;b.shell=false;b.dev=true;
    for(int id:{31,36,41}){
        b.reset({id},0);assert(b.bag.equip(0,Right));
        auto& p=b.pl;auto& e=b.foes[0];e.hp=e.maxhp=250;e.p=p.p+V{60,0};
        e.aware=true;e.plan={Hit,Block,Hit};e.weapon=3;
        assert(b.attack(Right,0,Strike));
        if(id==31)assert(e.plan.size()==2&&e.status.slow==2);
        assert(b.attack(Right,0,Strike));
        if(id==31)assert(e.plan.size()==2&&e.status.slow==4);
        if(id==36)assert(e.status.burn==4);
        if(id==41){assert(e.status.blind==4);e.p=p.p+V{100,0};assert(!b.detects(e));}
        b.hurtPlayer(999);assert(b.spend(91,991));
        assert(p.hp==p.maxhp&&p.ap==3&&p.energy==p.maxEnergy);
        assert(c[id].crit(b.skill(Right))==100);
        b.mirror=p.successor(b.bag);b.mirror.role=Elf;
        b.start(4,true);auto& elf=b.foes[0];elf.p=p.p+V{60,0};
        assert(b.attack(Right,0,Strike));
        assert(!elf.status.burn&&!elf.status.blind&&!elf.status.slow);
    }
    b.dev=false;b.chosen=Vampire;b.reset({36},0);b.pl.hp=17;b.pl.energy=43;b.pl.ap=0;
    b.foes.resize(1);auto& target=b.foes[0];target.status.burn=2;target.hp=4;target.plan.clear();
    b.endTurn();b.update(1);
    assert(b.won&&b.pl.hp==37&&b.pl.energy==63);
    b.pl.hp=b.pl.maxhp-1;b.awardKill(target);assert(b.pl.hp==b.pl.maxhp);
    // Compare the same roll at the hit threshold. Blindness changes only attack checks.
    b.chosen=Hero;b.reset({},0);b.foes.resize(1);
    auto& foe=b.foes[0];foe.p=b.pl.p+V{60,0};foe.weapon=3;foe.life=10;
    int sk=b.enemySkill(foe);assert(c[3].chance(b.enemyAttackSkill(foe))==78);
    unsigned seed=0;
    for(;;++seed){b.rng.seed(seed);if(b.roll()+sk-c[3].diff==25)break;}
    int hp=b.pl.hp;
    b.rng.seed(seed);b.act(foe,Hit);assert(b.pl.hp<hp);
    hp=b.pl.hp;foe.status.blind=4;
    assert(b.enemySkill(foe)==sk&&c[3].chance(b.enemyAttackSkill(foe))==53);
    auto state=b.rng;
    foe.plan={Patrol,Chase};assert(!b.intentChance(foe,Hit)&&!b.intentChance(foe,Block));
    foe.plan={Hit,Hit};assert(b.intentChance(foe,Hit)==53&&!b.intentChance(foe,Block));
    foe.plan={Chase,Block};assert(!b.intentChance(foe,Hit)&&b.intentChance(foe,Block)==78);
    foe.plan={Block,Retreat,Hit};assert(b.intentChance(foe,Hit)==53&&b.intentChance(foe,Block)==78);
    foe.stun=1;assert(!b.intentChance(foe,Hit)&&!b.intentChance(foe,Block));foe.stun=0;
    assert(b.rng==state);
    b.rng.seed(seed);b.act(foe,Hit);assert(b.pl.hp==hp&&b.fx.label=="失手");
    b.rng.seed(seed);b.act(foe,Block);assert(foe.guard==c[3].guard);
    foe.boss=true;b.mirror={};b.mirror.skill[foe.hand]=55;assert(b.enemyAttackSkill(foe)==30);
    assert(!b.intentChance(foe,Hit)); // The first mirror never attacks.
    b.mirror.first=false;b.mirror.power=9;b.mirror.skill[3-foe.hand]=37;
    assert(b.intentChance(foe,Hit)==69);foe.hand=3-foe.hand;
    assert(b.intentChance(foe,Hit)==51);foe.hand=3-foe.hand;
    foe.weapon=100;b.mirror.skill[3-foe.hand]=0;
    assert(b.intentChance(foe,Hit)==0&&b.intentChance(foe,Block)==3);
    foe.weapon=5;b.mirror.skill[3-foe.hand]=37;
    assert(b.intentChance(foe,Hit)==67&&b.intentChance(foe,Block)==92);
    foe.weapon=81;foe.supplyArrows(c);assert(b.intentChance(foe,Hit)==39);
    foe.quiver.fill(0);assert(b.enemyBaseDamage(foe)==b.mirror.power&&b.intentChance(foe,Hit)==100);
    assert(b.intentChance(foe,Block)==100);
    foe.weapon=0;assert(b.enemyAttackSkill(foe)==b.enemySkill(foe));
    foe.weapon=3;foe.status.blind=0;assert(b.enemyAttackSkill(foe)==55);
    b.mirror.role=Vampire;b.mirror.skill[foe.hand]=300;foe.hp=11;foe.maxhp=100;
    b.pl.hp=1;b.act(foe,Hit);assert(foe.hp==31);
    float damage=0,move=0;
    for(int depth=1;depth<=9;++depth){
        b.start(0,false,(depth-1)/2,depth);
        assert(b.enemyScale()>damage&&b.moveBudget(Enemy{})>move);
        damage=b.enemyScale();move=b.moveBudget(Enemy{});
    }
    std::cout<<"9 classes x 2 affinities, boss traits, 3 climates, 15 status weapons, DOT, developer mode and depth scaling OK\n";
}
