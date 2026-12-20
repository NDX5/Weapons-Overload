#pragma once
#include "equipment.hpp"
namespace wo {
enum Role {Hero, Swordsman, Ranger, Merchant, Soldier, Rogue, Wolf, Elf, Vampire, RoleCount};
struct Stats {
    string name,summary;
    int hp,energy,heal,regen,power,move,left,right,ap;
};
inline const array<Stats,RoleCount> roster={{
 {"勇者","攻守均衡，能靈活搭配各類裝備。",100,100,14,10,6,184,29,44,3},
 {"劍士","雙手熟練度高，擅長雙持與駕馭重型武器。",95,96,12,10,6,178,41,53,3},
 {"遊俠","速度快，體力充沛。適合拉開距離作戰。",78,130,13,12,5,228,29,44,3},
 {"商人","商店全品項七五折，背包加大。體力較少。",96,82,14,10,6,180,29,44,3},
 {"裝甲兵","生命上限高，能承受重擊。移動較慢。",143,100,15,10,6,142,29,44,3},
 {"盜賊","每回合有四點行動，其他數值較低。",80,84,10,8,5,165,23,37,4},
 {"狼人","夜視。體力、恢復力與力氣高，初始熟練度較低。",103,122,20,15,11,187,16,29,3},
 {"精靈","免疫負面狀態與惡劣環境。生命較低，戰後回復快。",76,98,24,10,5,185,27,42,3},
 {"吸血鬼","夜視。擊殺回復 20 生命、20 體力。旅店無法回血。",69,95,6,9,10,213,27,41,3}
}};
struct Conditions {
    int burn=0,slow=0,blind=0;
    void tick(){
        if(burn>0)--burn;
        if(slow>0)--slow;
        if(blind>0)--blind;
    }
    void apply(const Weapon& w){
        if(w.has("燃燒"))burn+=2;
        if(w.has("遲緩"))slow+=2;
        if(w.has("失明"))blind+=2;
    }
};
} // namespace wo
