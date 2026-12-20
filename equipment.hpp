#pragma once
#include "world.hpp"
namespace wo {
// IDs are permanent. Each entry is the last ID available after that many wins.
constexpr array<int,5> weaponLimits{50,62,75,87,100};
constexpr int baseWeaponCount=weaponLimits.front(),weaponCount=weaponLimits.back();
constexpr int availableWeapons(int wins){
    return weaponLimits[clamp(wins,0,int(weaponLimits.size())-1)];
}
constexpr int requiredWins(int id){
    for(int i=0;i<int(weaponLimits.size());++i)if(id<=weaponLimits[i])return i;
    return -1;
}
enum class Grade {Common,Uncommon,Rare,Legendary,Unique};
constexpr array<const char*,5> gradeNames{"普通","罕見","稀有","傳說","無雙"};
constexpr array<int,5> gradeColors{0xc9c5ce,0x77d8ab,0x77c2ff,0xe2a1ff,0xffc15b};
constexpr array<int,5> gradeWeights{100,68,42,24,12};
constexpr int arrowId=17,enemyArrows=2;
constexpr bool isBow(int id){return id==16||id==66||id==81;}
constexpr int offerCount(int id){return isBow(id)?2:1;}
constexpr int offerItem(int id,int index){return index?arrowId:id;}
struct Weapon {
    int id=0;string name="空手";
    int diff=0,cost=5,dmg=6,guard=3,lo=28,hi=48,speed=100,life=0,size=0;
    string tags;int tlo=0,thi=0,price=0;string desc;
    Grade grade=Grade::Common;
    bool unique()const{return grade==Grade::Unique;}
    int color()const{return gradeColors[int(grade)];}
    string rank()const{return gradeNames[int(grade)];}
    int weight()const{return gradeWeights[int(grade)];}
    string offerName()const{
        return name+(isBow(id)?" ＋ 緋羽箭":"");
    }
    Poly shape;
    bool has(const string& s)const{return tags.find(s)!=string::npos;}
    bool vsArmor()const{return has("甲殼克制");}
    bool hasMatchup()const{return vsArmor()||has("血肉克制");}
    float matchup(bool shell)const{return !hasMatchup()?1.f:(shell==vsArmor()?1.4f:.7f);}
    bool two()const{return has("笨重");}
    int chance(int skill)const{return id?clamp(100+skill-diff,0,100):100;}
    int crit(int skill)const{return id?clamp(40+skill-diff,0,100):0;}
};
struct Catalog {
    array<Weapon,weaponCount+1> w;
    const Weapon& operator[](int id)const{return w.at(id);}
    Catalog(){
        std::ifstream data("assets/weapons.tsv");string line;
        getline(data,line);
        for(int i=1;i<=weaponCount;i++){
            Weapon& a=w[i];
            if(!getline(data,line))throw std::runtime_error("Missing weapons.tsv");
            std::istringstream row(line);
            row>>a.id>>a.name>>a.diff>>a.cost>>a.dmg>>a.guard>>a.lo>>a.hi>>a.speed>>a.life>>a.size>>a.tags>>a.tlo>>a.thi>>a.price;
            if(!row||a.price<=0)throw std::runtime_error("Invalid weapon price");
            string rank;row>>rank;
            auto it=std::find(gradeNames.begin(),gradeNames.end(),rank);
            if(it==gradeNames.end())throw std::runtime_error("Invalid grade for weapon "+to_string(i));
            a.grade=Grade(it-gradeNames.begin());
            getline(row>>std::ws,a.desc);
            if(a.id!=i||a.desc.empty()||a.life<=0||a.hi<a.lo)throw std::runtime_error("Invalid weapon data");
        }
        for(const char* file:{"assets/outlines.txt","assets/outlines2.txt","assets/outlines3.txt","assets/outlines4.txt"}){
          std::ifstream f(file);
          for(int i=1;i<=25;i++){
            int id,width,height,n;
            if(!(f>>id>>width>>height>>n)||id<1||id>weaponCount||n<3)throw std::runtime_error("Invalid polygon");
            Weapon& a=w[id];float s=(float)a.size/max(width,height);
            for(int j=0;j<n;j++){
                float x,y;if(!(f>>x>>y))throw std::runtime_error("Missing vertex");
                a.shape.push_back(V{x-width*.5f,y-height*.5f}*s);
            }
        }
        }
        for(int i=1;i<=weaponCount;i++)if(w[i].shape.empty())throw std::runtime_error("Missing shape");
    }
};
enum Location {Bag=0,Left=1,Right=2,Both=3,Ground=4,Lost=5,Thrown=6};
// Starter slots are suggestions. Large weapons still use their full silhouettes.
constexpr Box bagArea{480,195,320,312},merchantBagArea{454,182,372,338};
V startingPosition(int index){
    return {bagArea.x+bagArea.w*(.25f+.5f*(index%2)),
            bagArea.y+bagArea.h*(.25f+.5f*(index/2))};
}
struct Item{
    int id,life;
    V p{};
    float angle=0;
    bool flip=false;
    int slot=Bag;
    Poly polygon(const Catalog& c)const{
        Poly a=c[id].shape;
        for(auto& v:a){if(flip)v.x=-v.x;v=p+v.rotate(angle);}
        return a;
    }
    bool held(int h)const{return slot>=Left&&slot<=Both&&(slot&h);}
};
struct Pack {
    const Catalog& c;vector<Item> items;
    Box area=bagArea;
    explicit Pack(const Catalog& cat):c(cat){}
    int arrows()const{
        return std::count_if(items.begin(),items.end(),[](const Item& a){return a.id==arrowId&&a.slot==Bag;});
    }
    int shots()const{
        int n=0;
        for(auto& item:items)if(item.id==arrowId&&item.slot==Bag)n+=item.life;
        return n;
    }
    void addOffer(int id,int from=0){
        for(int i=from;i<offerCount(id);++i){
            int part=offerItem(id,i);
            items.push_back({part,c[part].life,{},0,false,Ground});
        }
    }
    int hand(int h)const{
        for(int i=0;i<(int)items.size();i++)if(items[i].held(h))return i;
        return -1;
    }
    int find(int id)const{
        for(int i=0;i<(int)items.size();i++)if(items[i].slot<=Both&&items[i].id==id)return i;
        return -1;
    }
    const Weapon& weapon(int h)const{int i=hand(h);return c[i<0?0:items[i].id];}
    void wear(int i){
        if(i>=0&&--items[i].life<=0)items[i].slot=Lost;
    }
    bool fits(const Item& a,int skip=-1)const{
        auto shape=a.polygon(c);
        for(auto p:shape)if(!area.has(p))return false;
        for(int k=0;k<(int)items.size();k++)if(k!=skip&&items[k].slot==Bag){
            const auto& b=items[k];
            if(dist(a.p,b.p)<.72f*(c[a.id].size+c[b.id].size)&&overlap(shape,b.polygon(c)))return false;
        }
        return true;
    }
    bool stow(int i,V p){
        Item& a=items[i];a.p=p;
        if(fits(a,i)){a.slot=Bag;return true;}
        // Scan only centres where the rotated silhouette fits inside the bag.
        a.p={};
        const Poly shape=a.polygon(c);
        float left=area.x,top=area.y,right=area.x+area.w,bottom=area.y+area.h;
        for(V v:shape){
            left=max(left,area.x-v.x); top=max(top,area.y-v.y);
            right=min(right,area.x+area.w-v.x); bottom=min(bottom,area.y+area.h-v.y);
        }
        for(float y=ceilf(top);y<=bottom;y+=8)for(float x=ceilf(left);x<=right;x+=8){
            a.p={x,y};if(fits(a,i)){a.slot=Bag;return true;}
        }
        a.slot=Ground;return false;
    }
    // Preserve old saves without shrinking the artwork. Relocate only pieces
    // outside the new boundary first, then try a largest-first layout.
    bool repack(){
        vector<int> packed;
        bool inside=true;
        for(int i=0;i<int(items.size());++i)if(items[i].slot==Bag){
            packed.push_back(i);
            for(V v:items[i].polygon(c))if(!area.has(v)){inside=false;break;}
        }
        if(inside)return true;
        const auto original=items;
        std::stable_sort(packed.begin(),packed.end(),[&](int i,int j){return c[items[i].id].size>c[items[j].id].size;});
        for(bool all:{false,true}){
            items=original;
            for(int i:packed)if(all||!fits(items[i],i))items[i].slot=Ground;
            bool ok=true;
            for(int i:packed)if(items[i].slot==Ground&&!stow(i,original[i].p)){ok=false;break;}
            if(ok)return true;
        }
        items=original;return false;
    }
    // Return displaced weapons to free space atomically, or restore everything.
    bool equip(int i,int h){
        if(i<0||i>=(int)items.size()||items[i].slot>Both)return false;
        auto before=items;
        int s=c[items[i].id].two()?Both:h,old=items[i].slot;
        if(old==s)return false;
        items[i].slot=s;
        for(int j=0;j<(int)items.size();j++)if(j!=i&&items[j].held(s)){
            if(old!=Bag&&old!=Both&&items[j].slot!=Both)items[j].slot=old;
            else if(!stow(j,items[i].p)){items=before;return false;}
        }
        return true;
    }
};
} // namespace wo
