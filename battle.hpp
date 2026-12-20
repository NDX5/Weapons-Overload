#pragma once
#include "heroes.hpp"
#include <deque>
namespace wo {
enum Action {Strike,Toss,Charge};
enum class Facing {Front,Right,Back,Left};
inline Facing facing(V delta,Facing fallback=Facing::Front){
    if(delta.norm()<.01f)return fallback;
    if(fabsf(delta.x)>fabsf(delta.y))return delta.x>0?Facing::Right:Facing::Left;
    return delta.y>0?Facing::Front:Facing::Back;
}
// The logical centre and collision radius never move with the animation.
struct Pose {
    static constexpr float frameDistance=13.f;
    Facing direction=Facing::Front;
    static constexpr float hitTime=.25f;
    float hurt=0;
    V recoil{};
    void walk(V from,V to){direction=facing(to-from,direction);}
    void flinch(V away,float delay=0){
        hurt=hitTime+delay;
        recoil=away.norm()<.01f?V{0,-1}:away*(1/away.norm());
    }
    void tick(float dt){hurt=max(0.f,hurt-dt);}
};
enum Intent {Patrol,Idle,Chase,Hit,Block,Sense,Retreat,Escape,Warning};
const string intentNames[]={"巡邏","休息","追擊","攻擊","格擋","感知","撤退","逃脫","警戒"};
struct Mirror {
    int hp=1,power=1,move=0,skill[3]={0,0,0},arms[3]={0,0,0};
    float resolve=0;bool first=true;
    int role=Hero;bool shell=false;
    void write()const{
        std::ofstream f("mirror.dat.tmp");
        f<<hp<<' '<<power<<' '<<move<<' '<<skill[1]<<' '<<skill[2]<<' '<<arms[1]<<' '<<arms[2]<<' '<<resolve<<' '<<role<<' '<<shell<<'\n';
        f.close();if(!f)throw std::runtime_error("Cannot save mirror.dat");
        std::filesystem::rename("mirror.dat.tmp","mirror.dat");
    }
    static Mirror load(){
        std::ifstream f("mirror.dat");Mirror b;
        if(f>>b.hp>>b.power>>b.move>>b.skill[1]>>b.skill[2]>>b.arms[1]>>b.arms[2]>>b.resolve){
            if(b.hp>0&&b.hp<100000000&&b.arms[1]>=0&&b.arms[1]<=weaponCount&&b.arms[2]>=0&&b.arms[2]<=weaponCount){
                if(!(f>>b.role>>b.shell)||b.role<0||b.role>=RoleCount){b.role=Hero;b.shell=false;}
                b.first=false;return b;
            }
        }
        return Mirror{};
    }
};
struct Player {
    V p; int hp=100,maxhp=100,energy=100,ap=3,power=6,move=184;
    int skill[3]={0,29,44};
    int role=Hero,maxEnergy=100,bagLevel=0;
    static constexpr int maxBagLevel=4;
    bool shell=false;
    Conditions status;
    Pose pose;
    void choose(int id,bool armor){
        role=id;shell=armor;bagLevel=0;
        const Stats& a=roster.at(role);
        hp=maxhp=a.hp;energy=maxEnergy=a.energy;ap=a.ap;power=a.power;move=a.move;
        skill[Left]=a.left;skill[Right]=a.right;
    }
    int price(int base)const{return role==Merchant?(3*base+3)/4:base;}
    int price(const Weapon& w)const{return price(w.price);}
    Box packSize(int level)const{
        Box r=role==Merchant?merchantBagArea:bagArea;
        // Centred upgrades keep every previously packed silhouette inside.
        return {r.x-12*level,r.y-6*level,r.w+24*level,r.h+12*level};
    }
    int innHeal()const{return min(maxhp-hp,(maxhp+1)/2);}
    bool nightVision()const{return role==Wolf||role==Elf||role==Vampire;}
    int attacks=0,blocks=0,stun=0,gold=0;
    bool stunned=false;
    // Per-run damage, indexed by the initiating hand and weapon ID. Never
    // depend on a pack slot, since the item can break, be sold or be thrown.
    array<array<long long,weaponCount+1>,3> damage{};
    void credit(int h,int id,int amount,int hpBefore){
        if(id>0&&hpBefore>0)damage[h][id]+=min(amount,hpBefore);
    }
    struct Guard {int hand,index,value;};
    std::deque<Guard> guards;
    bool locked(int h)const{for(auto g:guards)if(g.hand&h)return true;return false;}
    void cancel(int h){guards.erase(std::remove_if(guards.begin(),guards.end(),[h](Guard g){return (g.hand&h)!=0;}),guards.end());}
    int skillFor(int hand,const Weapon& w)const{return w.two()?skill[1]+skill[2]:skill[hand];}
    Mirror successor(const Pack& pack)const{
        Mirror m;m.first=false;m.role=role;m.shell=shell;
        m.hp=maxhp*13/10;m.move=move*11/10;m.power=power+2;
        m.resolve=float(attacks)/max(1,attacks+blocks);
        for(int h:{Left,Right})m.skill[h]=skill[h]+6;
        int heavy=0;
        long long twoDamage=0,best[3]={};
        for(int id=1;id<=weaponCount;++id){
            if(pack.c[id].two()){
                auto sum=damage[Left][id]+damage[Right][id];
                if(sum>twoDamage){heavy=id;twoDamage=sum;}
            }else for(int h:{Left,Right}){
                if(damage[h][id]>best[h]){m.arms[h]=id;best[h]=damage[h][id];}
            }
        }
        if(twoDamage>max(best[Left],best[Right]))m.arms[Left]=m.arms[Right]=heavy;
        return m;
    }
};
// This snapshot belongs to the last winning run, never to a partial run.
struct Growth {
    int wins=0,left=0,right=0,maxhp=0,bagLevel=0;
    void commit(const Player& p){
        ++wins;left=p.skill[Left];right=p.skill[Right];maxhp=p.maxhp;bagLevel=p.bagLevel;
    }
    void apply(Player& p)const{
        if(!wins)return;
        p.skill[Left]=left;p.skill[Right]=right;p.hp=p.maxhp=maxhp;p.bagLevel=bagLevel;
    }
};
enum class StrikeResult { Hit, Blocked, Partial, Miss };
struct Enemy {
    V p,last;
    Conditions status;
    int hp=38,maxhp=38,weapon=0,life=0,guard=0,stun=0,hand=Right;
    bool aware=false,search=false,armored=false,boss=false,fled=false,escaping=false;
    array<int,enemyArrows> quiver{};
    vector<int> fallenArrows;
    struct BurnSource {int hand=0,id=0;};
    std::deque<BurnSource> burnSources;
    int arrows()const{return int(std::count_if(quiver.begin(),quiver.end(),[](int life){return life>0;}));}
    int shots()const{return quiver[0]+quiver[1];}
    // Keep an empty bow for loot, but stop using its range and attack.
    int usable(int id)const{return isBow(id)&&!shots()?0:id;}
    int equipped()const{return usable(weapon);}
    void supplyArrows(const Catalog& c){
        quiver.fill(isBow(weapon)?c[arrowId].life:0);
        fallenArrows.clear();
    }
    void fireArrow(StrikeResult result){
        for(int& life:quiver)if(life>0){
            --life;
            if(life&&(result==StrikeResult::Miss||result==StrikeResult::Blocked)){
                fallenArrows.push_back(life);life=0;
            }
            return;
        }
    }
    vector<Intent> plan;
    Pose pose;
    bool active()const{return hp>0&&!fled;}
};
struct Effect {
    V a{},b{};string label;float left=0;bool foe=false;
    int weapon=0,hand=Right;
    Action mode=Strike;
    int attacker=-1;
    StrikeResult result=StrikeResult::Miss;
    float duration()const{return foe?.42f:.48f;}
    float progress()const{return clamp(1-left/duration(),0.f,1.f);}
    static constexpr float impact=.155f;
    bool reachesImpact(float dt)const{
        const float contact=duration()-impact;
        return left>contact&&left-dt<=contact;
    }
    static StrikeResult outcome(bool success,bool guarded,int damage){
        if(!success)return StrikeResult::Miss;
        if(!guarded)return StrikeResult::Hit;
        return damage>0?StrikeResult::Partial:StrikeResult::Blocked;
    }
};
struct EnemyMotion {
    int index=-1;
    Path path;
    float stop=0,travelled=0;
    bool active()const{return index>=0;}
};
struct Battle {
    const Catalog& c;Pack bag;
    vector<Map> maps=Map::campaign();
    Player pl;vector<Enemy> foes;Mirror mirror;
    Growth growth;
    bool uniqueOffered=false;
    int chosen=Hero;
    bool shell=false,dev=false;
    bool spentAction=false,resting=false;
    array<bool,weaponCount+1> found{};
    void record(int id){if(id>0&&id<=weaponCount)found[id]=true;}
    bool hasClimate(Climate t)const{return !bossStage&&pl.role!=Elf&&world().climate==t;}
    float sight()const{
        if(pl.status.blind)return 112.f;
        return !pl.nightVision()&&hasClimate(Dark)?174.f:3000.f;
    }
    int actionLimit()const{return max(0,roster[pl.role].ap-int(hasClimate(Cold))-int(pl.status.slow>0));}
    void hurtPlayer(int amount,V away={},float delay=0){
        if(dev||amount<=0)return;
        pl.hp-=amount;pl.pose.flinch(away,delay);
    }
    static constexpr int vampireHeal=20,blindPenalty=25,burnDamage=4;
    void awardKill(const Enemy& e){
        score+=e.boss?250:50;
        if(pl.role==Vampire){
            pl.hp=min(pl.maxhp,pl.hp+vampireHeal);pl.energy=min(pl.maxEnergy,pl.energy+20);
        }
    }
    bool immune(const Enemy& e)const{return e.boss&&mirror.role==Elf;}
    int intentLimit(const Enemy& e)const{return 3+(e.boss&&mirror.role==Rogue);}
    static constexpr int hpPerWin=8,damagePerWin=4;
    float enemyScale()const{return (.76f+.04125f*level)*(1+growth.wins*damagePerWin*.01f);}
    std::mt19937 rng;
    int stage=0,difficulty=0,level=0,round=1,step=-1,score=0;
    static int goldPerKill(int depth,Climate climate){
        return 15+3*(clamp(depth,1,9)-1)+(climate==Normal?0:8);
    }
    int goldPerKill()const{return goldPerKill(level+1,bossStage?Normal:world().climate);}
    int kills()const{
        return std::count_if(foes.begin(),foes.end(),[](const Enemy& e){return e.hp<=0&&!e.fled;});
    }
    int reward=0;
    float skillFlash[3]={};
    bool paid=false;
    int payout(){
        if(!won||dead||paid)return 0;
        reward=kills()*goldPerKill();
        pl.gold+=reward;
        paid=true;
        return reward;
    }
    float timer=0;
    bool won=false,dead=false,bossStage=false;
    string log;
    Path walking;float walked=0;Effect fx;
    EnemyMotion movingFoe;
    explicit Battle(const Catalog& catalog,unsigned seed=std::random_device{}()):c(catalog),bag(catalog),rng(seed){}
    const Map& world()const{return maps.at(stage);}
    int roll(int lo=1,int hi=100){return std::uniform_int_distribution<int>(lo,hi)(rng);}
    // One weighted draw from the eligible IDs. The shop and all non-boss
    // encounters share the same single opportunity for a unique weapon.
    int drawWeapon(const vector<int>& pool){
        auto weight=[&](int id){return uniqueOffered&&c[id].unique()?0:c[id].weight();};
        int total=0;
        for(int id:pool)total+=weight(id);
        if(!total)throw std::runtime_error("No eligible weapon");
        int ticket=roll(1,total);
        for(int id:pool)if((ticket-=weight(id))<=0){
            if(c[id].unique())uniqueOffered=true;
            return id;
        }
        throw std::runtime_error("Invalid weapon weights");
    }
    int skill(int h)const{return dev?100000:pl.skillFor(h,bag.weapon(h));}
    float limit()const{return pl.move*min(bag.weapon(Left).speed,bag.weapon(Right).speed)/100.f;}
    int stamina(float d)const{return int(ceilf(d*.105f));}
    bool busy()const{return step>=0||!walking.nodes.empty()||won||dead;}
    bool seen(const Enemy& e)const{return e.active()&&world().sees(pl.p,e.p,sight());}
    bool finishingAnimation()const{
        return fx.left>0||pl.pose.hurt>0||std::any_of(foes.begin(),foes.end(),
            [](const Enemy& e){return e.pose.hurt>0;});
    }
    static constexpr float vision=246;
    bool detects(const Enemy& e)const{return world().sees(e.p,pl.p,e.status.blind?96.f:e.boss?2000.f:vision);}
    vector<V> obstacles(const Enemy* exclude=nullptr)const{
        vector<V> p;if(exclude)p.push_back(pl.p);
        for(auto& e:foes)if(&e!=exclude&&e.active())p.push_back(e.p);
        return p;
    }
    float moveBudget(const Enemy& e)const{
        return (e.boss?float(mirror.move):99.f+2.5f*level)*c[e.equipped()].speed*.01f;
    }
    float injury(const Enemy& e)const{return 1-float(e.hp)/e.maxhp;}
    Intent closeAction(const Enemy& e,bool mayRetreat){
        if(mayRetreat&&!e.boss&&roll()<=8+injury(e)*36)return Retreat;
        return roll()<=(e.boss?mirror.resolve*100:82-18*injury(e))?Hit:Block;
    }
    static bool reversal(Intent a,Intent b){
        return (a==Chase&&b==Retreat)||(a==Retreat&&b==Chase);
    }
    void plan(Enemy& e,int actions=-1){
        e.plan.clear();if(!e.active()||e.stun>0||(e.boss&&mirror.first))return;
        if(e.escaping){e.plan={Escape};return;}
        if(!e.aware&&!e.search){
            int r=roll();
            if(r<13||e.status.slow)return;
            e.plan.push_back((e.boss||r<=20)?Sense:r<=59?Patrol:r<=80?Idle:Warning);
            return;
        }
        int n=e.boss?intentLimit(e):roll(difficulty>=3?2:1,3);
        if(actions>=0)n=actions;
        else if(e.status.slow)--n;
        float d=dist(e.p,e.last);
        if(e.boss){
            auto score=[&](int h){const Weapon& w=c[e.usable(mirror.arms[h])];return (w.lo<=d&&d<=w.hi?100:0)+w.dmg;};
            e.hand=score(Left)>score(Right)?Left:Right;e.weapon=mirror.arms[e.hand];
            e.life=c[e.weapon].life;
        }
        const Weapon& w=c[e.equipped()];
        bool run=!e.boss&&roll()<injury(e)*36;
        const bool searching=e.search||!world().clear(e.p,e.last);
        for(int k=0;k<n;k++){
            Intent last=k?e.plan.back():Idle;
            Intent action;
            if(run)action=arena.pad(-31).has(e.p)?Retreat:Escape;
            else if(searching||d>w.hi)action=Chase;
            else if(d<w.lo)action=Retreat;
            else action=closeAction(e,last==Hit);
            // Keep the number of actions. A hit or block can separate opposite moves.
            if(reversal(last,action))action=Block;
            e.plan.push_back(action);
            if(action==Chase)d=max(float(w.lo+3),d-moveBudget(e));
            if(action==Retreat)d+=moveBudget(e);
        }
    }
    void notice(Enemy& e,bool hurt=false,int actions=-1){
        bool now=detects(e),changed=now!=e.aware;
        if(now||hurt){e.last=pl.p;e.aware=now;e.search=!now;}
        else if(e.aware){e.aware=false;e.search=true;}
        if(hurt)e.escaping=false;
        if(step>=0)return; // Do not rewrite the queue while enemies execute it.
        // A target can step into reach with or without a visibility change.
        // Keep every other slot intact, including attacks the player can dodge.
        if(!hurt&&std::find(e.plan.begin(),e.plan.end(),Chase)!=e.plan.end()
                &&canHit(e.p,pl.p,c[e.equipped()],Strike)){
            for(auto& action:e.plan)if(action==Chase)action=closeAction(e,true);
        }else if(changed||hurt)plan(e,actions);
    }
    vector<int> enemyPool(int tier)const{
        static constexpr int pool[]={2,6,11,3,4,1,13,26,27,28,29,30,35,38,43,
            17,18,14,31,33,41,20,23,16,8,19,42,44,47,39,36,15,32,40,12,21,22,
            9,5,7,10,24,34,37,45,46,48,49,50,25};
        static constexpr int lastIndex[]={14,23,31,39,49};
        vector<int> eligible(pool+tier*2,pool+lastIndex[tier]+1);
        for(int id=baseWeaponCount+1;id<=availableWeapons(growth.wins);++id)eligible.push_back(id);
        return eligible;
    }
    void start(int index,bool finalFight=false,int tier=-1,int depth=0){
        difficulty=clamp(tier<0?index:tier,0,4);paid=false;reward=0;
        level=depth?clamp(depth-1,0,8):difficulty*2;
        skillFlash[Left]=skillFlash[Right]=0;
        spentAction=resting=false;
        stage=index;round=1;step=-1;timer=0;walking={};movingFoe={};won=dead=false;fx={};bossStage=finalFight;
        pl.pose={};walked=0;
        pl.p=world().start;pl.energy=pl.maxEnergy;pl.status={};pl.ap=actionLimit();pl.stun=0;pl.stunned=false;pl.guards.clear();
        foes.clear();
        if(finalFight){
            Enemy e;e.boss=true;e.p={1168,315};e.maxhp=e.hp=mirror.hp;e.weapon=mirror.arms[Right];
            e.life=c[e.weapon].life;e.armored=mirror.shell;e.aware=true;e.last=pl.p;foes.push_back(e);
        }else{
            const auto eligible=enemyPool(difficulty);
            for(auto pos:world().generate(3+difficulty/2,vision,rng)){
                Enemy e;e.p=e.last=pos;
                int base=30+level*9/2+roll(0,7);
                e.maxhp=e.hp=base+int((1LL*base*growth.wins*hpPerWin+99)/100);
                e.weapon=drawWeapon(eligible);
                e.life=c[e.weapon].life;
                e.armored=roll()<40;foes.push_back(e);
            }
        }
        for(auto& e:foes){e.supplyArrows(c);e.pose.direction=facing(pl.p-e.p);plan(e);}
        log=finalFight?"鏡室已開啟。擊敗鏡中的對手。":"空手入場。打開背包裝備武器，或點擊地面移動。";
    }
    Box packArea()const{return pl.packSize(pl.bagLevel);}
    void prepareRun(const vector<int>& picks){
        foes.clear();won=dead=false;bossStage=false;step=-1;walking={};movingFoe={};
        pl=Player{};pl.choose(chosen,shell);growth.apply(pl);uniqueOffered=false;
        spentAction=resting=false;bag.area=packArea();
        score=0;bag.items.clear();
        for(int id:picks){
            record(id);int i=bag.items.size();bag.items.push_back({id,c[id].life});
            if(!bag.stow(i,startingPosition(i)))throw std::runtime_error("Loadout overflow");
        }
    }
    void reset(const vector<int>& picks,int index){
        prepareRun(picks);start(index);
    }
    bool spend(int ap,int energy){
        if(busy())return false;
        if(dev){if(ap>0)spentAction=true;return true;}
        if(pl.ap<ap){log="行動點不足，請結束回合。";return false;}
        if(pl.energy<energy){log="體力不足。保留行動點並結束回合可恢復體力。";return false;}
        if(ap>0)spentAction=true;
        pl.ap-=ap;pl.energy-=energy;return true;
    }
    void check(){
        if(pl.hp<=0){dead=true;return;}
        if(std::none_of(foes.begin(),foes.end(),[](const Enemy& e){return e.active();}))won=true;
    }
    void beginMove(V end){
        if(busy())return;
        Path path=world().route(pl.p,end,obstacles());
        if(path.nodes.empty()){log="目的地有障礙物或無法抵達。";return;}
        if(path.length>limit()){log="路徑超出單次移動上限。";return;}
        if(path.length<1||!spend(1,stamina(path.length)))return;
        walking=path;walked=0;log="沿最短路徑移動中";
    }
    string failedCheck(int h){
        // A two-handed check uses both skills, but only the initiating hand trains.
        ++pl.skill[h];skillFlash[h]=1.5f;
        return string(h==Left?"左手":"右手")+"熟練度 +1";
    }
    void guard(int h){
        const auto& w=bag.weapon(h);int mask=w.two()?Both:h;
        if(pl.locked(mask)){log="這隻手已在格擋。";return;}
        if(!spend(1,w.cost))return;
        ++pl.blocks;
        if(w.id&&roll()+skill(h)<=w.diff){log="格擋失敗  /  "+failedCheck(h)+"，該手仍可行動。";return;}
        pl.guards.push_back({mask,bag.hand(h),w.guard});
        log=w.name+" 已準備格擋，可抵消 "+to_string(w.guard)+" 點。";
    }
    bool canHit(V a,V b,const Weapon& w,Action mode)const{
        float d=dist(a,b);
        return (mode==Toss?d>=w.tlo&&d<=w.thi:d>=w.lo&&d<=w.hi)&&world().clear(a,b);
    }
    int damage(const Weapon& w,Action m,const Enemy& e,bool crit)const{
        float v=w.id?w.dmg:pl.power;
        v*=w.matchup(e.armored);
        v*=m==Toss?1.6f:m==Charge?1.65f:1;
        return max(0,(int)roundf(v*(crit?1.5f:1))-(w.has("靈魂攻擊")?0:e.guard));
    }
    bool attack(int h,int target,Action mode){
        if(busy()||target<0||target>=(int)foes.size())return false;
        Enemy& main=foes[target];const Weapon& w=bag.weapon(h);int idx=bag.hand(h);
        if(pl.locked(w.two()?Both:h)){log="格擋中的手無法攻擊。";return false;}
        if(mode==Toss&&!w.thi)return false;
        if(mode==Charge&&!w.has("蓄力"))return false;
        if(!seen(main)||!canHit(pl.p,main.p,w,mode)){log="距離不符或有牆壁阻擋。";return false;}
        int arrow=bag.find(arrowId);
        if(w.has("搭配")&&arrow<0){log="缺少緋羽箭。";return false;}
        if(!spend(mode==Charge?2:1,w.cost))return false;
        ++pl.attacks;
        pl.pose.direction=facing(main.p-pl.p);
        int x=w.id?roll()+skill(h)-w.diff:1;
        bool ok=x>0,crit=x>60;
        bool stun=ok&&w.has("暈眩")&&roll()<=30;
        bool shatter=ok&&w.has("易碎")&&roll()<=15;
        int total=0,hits=0;bool guarded=false;
        for(Enemy& e:foes){
            if(!e.active())continue;
            if(&e!=&main&&(!w.has("範圍")||dist(e.p,main.p)>65||!seen(e)||!canHit(pl.p,e.p,w,mode)))continue;
            if(std::find(e.plan.begin(),e.plan.end(),Warning)!=e.plan.end())hurtPlayer(3,pl.p-e.p,Effect::impact);
            if(!ok)continue;
            int amount=damage(w,mode,e,crit);total+=amount;hits++;
            pl.credit(h,w.id,amount,e.hp);
            if(!w.has("靈魂攻擊")&&e.guard>0){guarded=true;e.guard=0;enemyWear(e);}
            e.hp-=amount;
            if(amount>0)e.pose.flinch(e.p-pl.p,Effect::impact);
            if(e.hp<=0)awardKill(e);
            if(e.active()){
                // Re-evaluate the actual actions after a hit, keeping the visible
                // count predictable when slow is applied or extended.
                int budget=-1;
                if(!immune(e)){
                    if(w.has("遲緩"))budget=max(0,int(e.plan.size())-int(!e.status.slow));
                    int before=e.status.burn;
                    e.status.apply(w);
                    for(int i=before;i<e.status.burn;++i)e.burnSources.push_back({h,w.id});
                    if(stun){++e.stun;e.plan.clear();}
                }
                if(amount>0||budget>=0||(!immune(e)&&w.has("失明")))notice(e,true,budget);
            }
        }
        if(!ok&&w.has("雙面刃"))hurtPlayer(5,pl.p-main.p,Effect::impact);
        if(w.has("搭配"))bag.wear(arrow);
        if(idx>=0&&(ok||mode==Toss)){
            bag.wear(idx);
            auto& item=bag.items[idx];
            if(shatter)item.slot=Lost;
            if(item.slot!=Lost&&mode==Toss)item.slot=Thrown;
        }
        auto result=Effect::outcome(ok,guarded,total);
        string msg=!ok?"失手":result==StrikeResult::Blocked?"被格擋":string(crit?"爆擊 ":"命中 ")+to_string(total);
        fx={pl.p,main.p,msg,.48f,false,w.id,h,mode,-1,result};
        log=w.name+"  ·  "+msg+(hits>1?"  /  "+to_string(hits)+" 個目標":"");
        if(!ok)log+="  /  "+failedCheck(h);
        if(idx>=0&&bag.items[idx].slot==Lost)log+="  /  武器已毀損";
        check();return true;
    }

    void enemyWear(Enemy& e){
        if(e.weapon&&!e.boss&&--e.life<=0)e.weapon=0;
    }
    bool fullRest()const{return !spentAction&&pl.ap>0&&pl.ap==actionLimit();}
    bool patrolOnRest(const Enemy& e)const{
        return resting&&e.active()&&!e.boss&&!e.aware&&!e.search&&!e.escaping&&!e.stun&&!e.status.slow;
    }
    void enemyMove(Enemy& e,Intent intent){
        auto block=obstacles(&e);
        float length=moveBudget(e);
        V dest=e.last;Path path;
        // A rest patrol follows a route toward the player without writing
        // their position to enemy memory. Only an actual sighting alerts it.
        bool approach=intent==Patrol&&patrolOnRest(e);
        if(intent==Chase||approach){
            // The player's centre is occupied. Approach a clear point on its boundary.
            if(approach||dist(e.last,pl.p)<42){
                V delta=e.p-pl.p;
                float gap=approach?29.f:std::max(29.f,float(c[e.equipped()].lo)+3);
                for(int j=0;j<16;++j){
                    V dir=delta.rotate(((j%2)?1:-1)*((j+1)/2)*pi/8);
                    V v=pl.p+dir*(max(gap/dir.norm(),28.2f/max(fabsf(dir.x),fabsf(dir.y))));
                    if(!world().clear(v,pl.p))continue;
                    auto p=world().route(e.p,v,block);
                    if(p.length<path.length)path=p;
                }
            }else path=world().route(e.p,dest,block);
        }else{
            float a=intent==Patrol?roll(0,360)*pi/180:atan2f(e.p.y-pl.p.y,e.p.x-pl.p.x);
            for(int i=0;i<12;i++){
                dest=e.p+V{length,0}.rotate(a+((i%2)?1:-1)*((i+1)/2)*pi/6);
                dest.x=clamp(dest.x,arena.x+15,arena.x+arena.w-15);
                dest.y=clamp(dest.y,arena.y+15,arena.y+arena.h-15);
                path=world().route(e.p,dest,block);
                if(path.length<length*1.3f&&path.length>5)break;
            }
        }
        float stop=min(path.length,length);
        if(!path.nodes.empty()&&stop>.01f){
            movingFoe={int(&e-foes.data()),std::move(path),stop,0};
        }else if(e.search&&dist(e.p,e.last)<3)e.search=false;
    }
    void advanceEnemy(float dt){
        auto& motion=movingFoe;
        auto& e=foes[motion.index];
        // Move along the actual polyline, including all corners. Small samples
        // keep sight checks stable even if a frame takes longer than usual.
        float speed=seen(e)?300.f:780.f;
        float end=min(motion.stop,motion.travelled+dt*speed);
        while(motion.travelled<end){
            motion.travelled=min(end,motion.travelled+1.f);
            V next=motion.path.at(motion.travelled);
            e.pose.walk(e.p,next);e.p=next;
            notice(e);
        }
        if(motion.travelled>=motion.stop){
            if(e.search&&dist(e.p,e.last)<3)e.search=false;
            motion={};
            timer=seen(e)?.07f:0.f;
        }
    }
    int enemySkill(const Enemy& e)const{
        const auto& w=c[e.equipped()];
        return e.boss?mirror.skill[e.hand]+(w.two()?mirror.skill[3-e.hand]:0):39+level*5/2+growth.wins+(w.two()?30:0);
    }
    int enemyAttackSkill(const Enemy& e)const{
        return enemySkill(e)-(e.status.blind&&e.equipped()?blindPenalty:0);
    }
    int enemyBaseDamage(const Enemy& e)const{
        return e.boss&&!e.equipped()?mirror.power:c[e.equipped()].dmg;
    }
    std::optional<int> intentChance(const Enemy& e,Intent action)const{
        if((action!=Hit&&action!=Block)||e.stun||e.escaping||!e.active()||(e.boss&&mirror.first))
            return std::nullopt;
        if(std::find(e.plan.begin(),e.plan.end(),action)==e.plan.end())return std::nullopt;
        // The roll and the separately displayed range check are independent.
        return c[e.equipped()].chance(action==Hit?enemyAttackSkill(e):enemySkill(e));
    }
    void act(Enemy& e,Intent intent){
        const Weapon& w=c[e.equipped()];
        switch(intent){
          case Hit:{
            int x=w.id?roll()+enemyAttackSkill(e)-w.diff:1;
            bool in=canHit(e.p,pl.p,w,Strike)&&(!e.status.blind||detects(e));
            bool guarded=false;
            int dmg=0;
            if(in&&x>0){
                dmg=int(roundf(enemyBaseDamage(e)*(x>60?1.5f:1.f)*w.matchup(pl.shell)*(e.boss?1.12f:enemyScale())));
                if(!pl.guards.empty()&&!w.has("靈魂攻擊")){
                    auto g=pl.guards.front();pl.guards.pop_front();
                    guarded=g.value>0;
                    dmg=max(0,dmg-g.value);bag.wear(g.index);
                }
                hurtPlayer(dmg,pl.p-e.p,Effect::impact);
                if(w.id)enemyWear(e);
                if(pl.role!=Elf){
                    pl.status.apply(w);
                    if(w.has("暈眩")&&roll()<=30)++pl.stun;
                }
                if(e.boss&&mirror.role==Vampire&&pl.hp<=0)e.hp=min(e.maxhp,e.hp+vampireHeal);
            }
            auto result=Effect::outcome(in&&x>0,guarded,dmg);
            if(isBow(w.id))e.fireArrow(result);
            V d=pl.p-e.p;
            V tip=e.p+d*(min(float(w.hi),d.norm())/max(1.f,d.norm()));
            e.pose.direction=facing(d,e.pose.direction);
            fx={e.p,tip,!in?"閃過":x<=0?"失手":dmg?"−"+to_string(dmg):"格擋",.42f,true,
                w.id,e.hand,Strike,int(&e-foes.data()),result};
            if(seen(e))log="敵方 "+w.name+"  /  "+fx.label;
            break;
          }
          case Block: if(!w.id||roll()+enemySkill(e)>w.diff)e.guard=w.guard;break;
          case Chase: case Retreat: case Patrol:enemyMove(e,intent);break;
          case Sense:e.last=pl.p;e.search=true;break;
          case Escape:e.escaping=true;break;
          default:break;
        }
    }
    void endTurn(){
        if(busy())return;
        // Compare before status durations change. A forced zero-AP turn is not a rest.
        resting=fullRest();
        pl.energy=min(pl.maxEnergy,pl.energy+pl.ap*roster[pl.role].regen);pl.ap=0;
        if(pl.status.burn||hasClimate(Hot))hurtPlayer(burnDamage);
        pl.status.tick();
        for(auto& e:foes)if(e.active()){
            e.guard=0;
            if(e.escaping)e.fled=true;
            else if(patrolOnRest(e))e.plan={Patrol};
        }
        check();if(won||dead)return;
        step=0;timer=.12f;log="敵方行動中";
    }
    void update(float dt){
        fx.left-=dt;
        pl.pose.tick(dt);
        for(auto& e:foes)e.pose.tick(dt);
        for(int h:{Left,Right})skillFlash[h]=max(0.f,skillFlash[h]-dt);
        if(won||dead)return;
        if(!walking.nodes.empty()){
            float end=min(walking.length,walked+dt*480);
            while(walked<end){
                walked=min(end,walked+1.f);
                V next=walking.at(walked);pl.pose.walk(pl.p,next);pl.p=next;
                for(auto& e:foes)if(e.active())notice(e);
            }
            if(walked>=walking.length)walking={},log="已抵達目的地。";
            return;
        }
        if(movingFoe.active()){advanceEnemy(dt);return;}
        if(step<0||(timer-=dt)>0)return;
        // Interleave A1 B1 C1, then A2 B2 C2, etc. Skip absent intentions.
        int n=foes.size();
        while(step<n*(bossStage&&mirror.role==Rogue?4:3)){
            int i=step%n,k=step/n;++step;
            Enemy& e=foes[i];
            if(!e.active()||k>=(int)e.plan.size())continue;
            Intent intent=e.plan[k];
            bool show=seen(e);
            act(e,intent);check();
            if(movingFoe.active())return;
            // Even an off-screen attack needs time to resolve its contact before
            // a second attacker can replace the active animation.
            if(intent==Hit||show||seen(e)){timer=intent==Hit?.48f:.22f;return;}
        }
        for(int i=0;i<(int)bag.items.size();i++)if(bag.items[i].held(Both)&&c[bag.items[i].id].has("消逝"))bag.wear(i);
        spentAction=resting=false;
        step=-1;++round;pl.guards.clear();pl.stunned=pl.stun>0;
        pl.ap=pl.stunned?0:actionLimit();if(pl.stunned)--pl.stun;
        log=pl.ap?"輪到你行動。":"暈眩中，請結束本回合。";
        for(auto& e:foes)if(e.active()){
            if(e.status.burn){
                // Old saves may contain uncredited burn turns before new ones.
                if(!e.burnSources.empty()&&int(e.burnSources.size())==e.status.burn){
                    auto source=e.burnSources.front();e.burnSources.pop_front();
                    pl.credit(source.hand,source.id,burnDamage,e.hp);
                }
                e.hp-=burnDamage;e.escaping=false;e.pose.flinch({0,-1});
                if(e.hp<=0){awardKill(e);continue;}
            }
            e.status.tick();
            if(e.stun)e.stun--;
            if(detects(e)){e.aware=true;e.search=false;e.last=pl.p;}
            else if(e.aware){e.aware=false;e.search=true;}
            if(e.boss&&!e.status.blind)e.last=pl.p;
            plan(e);
        }
        check();
    }
    void loot(){
        pl.guards.clear();
        // A very full legacy pack may need the loot screen to resolve overflow.
        if(bag.area.w!=packArea().w){
            bag.area=packArea();
            if(!bag.repack())for(int i=0;i<int(bag.items.size());++i){
                auto& item=bag.items[i];
                if(item.slot==Bag&&!bag.fits(item,i))item.slot=Ground;
            }
        }
        for(int i=0;i<(int)bag.items.size();++i){
            Item& it=bag.items[i];
            if(it.held(Both)||it.slot==Thrown)bag.stow(i,it.p);
        }
        for(auto& e:foes){
            if(e.hp<=0&&e.weapon&&e.life>0)bag.items.push_back({e.weapon,e.life,{},0,false,Ground});
            // Misses and fully blocked arrows stay even when the shooter escapes.
            for(int life:e.fallenArrows)bag.items.push_back({arrowId,life,{},0,false,Ground});
            e.fallenArrows.clear();
            if(e.hp<=0)for(int& life:e.quiver)if(life>0){
                bag.items.push_back({arrowId,life,{},0,false,Ground});life=0;
            }
        }
        pl.hp=min(pl.maxhp,pl.hp+roster[pl.role].heal);log="把要帶走的物品拖進背包。留在外面的物品將會捨棄。";
    }
    void keepPacked(){
        bag.items.erase(std::remove_if(bag.items.begin(),bag.items.end(),[](const auto& a){return a.slot!=Bag;}),bag.items.end());
    }
};
} // namespace wo
