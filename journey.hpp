#pragma once
#include "room_art.hpp"
namespace wo {
enum Page {Title,Codex,Rules,Settings,ResetPrompt,Affinity,ChooseRole,Starter,Route,Fight,Inventory,Loot,Shop,Purchase,Service,Defeat,Victory,Grant};
constexpr int goldInk=0xffcd78, shellInk=0x6fb9ed;
constexpr int roomTone[]={0xffe8ce,0xff8a85,goldInk,0x97d9bd,0xb7d0ea,0xddb6f7,0xff4755};

// Pixel glyphs share a 15 x 15 coordinate system at map and legend sizes.
void glyph(Room kind,V center,float unit,int col){
    float x=roundf(center.x-7.5f*unit),y=roundf(center.y-7.5f*unit);
    auto rect=[&](int u,int v,int w,int h){fill({x+u*unit,y+v*unit,w*unit,h*unit},col);};
    switch(kind){
    case Room::Start:
        rect(3,12,10,1);rect(7,1,1,6);rect(8,1,5,3);
        for(int k=0;k<6;k++){rect(6-k,6+k,2,2);rect(7+k,6+k,2,2);}
        rect(7,9,1,4);break;
    case Room::Combat:
        for(int k=0;k<9;k++){rect(k+1,k+1,2,2);rect(12-k,k+1,2,2);}
        rect(1,10,5,1);rect(9,10,5,1);rect(4,9,1,4);rect(10,9,1,4);
        rect(1,12,2,2);rect(12,12,2,2);break;
    case Room::Shop:
        rect(2,1,11,2);rect(1,3,13,2);
        for(int k=0;k<4;k++)rect(k*4,5,3,2);
        rect(1,8,2,5);rect(12,8,2,5);rect(3,9,5,2);rect(0,12,15,2);break;
    case Room::Inn:
        rect(0,3,2,10);rect(13,7,2,6);rect(1,9,13,2);
        rect(3,6,3,2);rect(7,5,6,4);rect(9,4,3,1);break;
    case Room::Forge:
        rect(0,4,15,2);rect(1,6,12,1);rect(3,7,8,1);rect(5,8,4,3);rect(3,11,8,2);
        rect(10,2,4,2);break;
    case Room::Dojo:
        rect(0,1,2,2);rect(13,1,2,2);rect(1,2,13,2);rect(2,6,11,1);
        rect(3,4,2,9);rect(10,4,2,9);rect(7,4,1,3);rect(2,12,4,2);rect(9,12,4,2);break;
    case Room::Boss:
        rect(0,1,1,5);rect(14,1,1,5);rect(1,4,2,3);rect(12,4,2,3);
        rect(4,2,7,1);rect(3,3,9,4);rect(2,6,2,4);rect(11,6,2,4);
        rect(7,7,1,3);rect(3,9,9,2);rect(4,11,2,3);rect(9,11,2,3);rect(7,11,1,3);break;
    }
}

struct Journey:Canvas {
    RoomArt roomArt;
    Catalog cat;Battle b{cat};
    Expedition route;Market market;Visit visit;
    Page page=Title;
    string tip;float clock=0;
    float offset=0,panStart=0;
    bool panning=false,overview=false;
    int forgePage=0;
    static constexpr Box mapHome{1032,15,152,44};
    static constexpr Box mapBounds{0,74,1280,482};
    static constexpr Box overviewBtn{898,634,157,53},locateBtn{1070,634,178,53};
    static constexpr Box leaveBtn{1000,638,248,56},prevBtn{31,639,116,52},moreBtn{162,639,116,52};
    static constexpr float maxPan=Expedition::last*Expedition::spacing+206-1280;
    Box offer(int k)const{return {32.f+k*308,146,292,312};}
    Box buyButton(int k)const{return {offer(k).x+19,392,254,50};}
    static constexpr Box expandBtn{976,530,254,55};
    static string packDimensions(Box bag){return to_string(int(bag.w))+" × "+to_string(int(bag.h));}
    string growthSummary()const{
        const auto& g=b.growth;
        return "通關 "+to_string(g.wins)+" 次     /     左手 "+to_string(g.left)+"    右手 "+to_string(g.right)+
            "     /     生命上限 "+to_string(g.maxhp)+"     /     背包等級 "+to_string(g.bagLevel);
    }
    Box training(int hand)const{return {842,hand==Left?364.f:450.f,386,70};}
    Box forgeRow(int j)const{return {162,181.f+68*j,956,59};}
    Box forgeButton(int j)const{return {966,190.f+68*j,130,41};}
    void locate(){
        offset=clamp(route.here().pos.x-274,0.f,maxPan);panning=false;
    }
    void toRoute(){
        if(!b.dev)route.resumeRoute();
        page=Route;tip.clear();locate();
    }
    // Equipment manually packed before choosing a character belongs to the next run.
    vector<Item> nextGear;
    void beginJourney(const vector<int>& picks){
        b.prepareRun({});market={};selling=false;
        auto& bag=b.bag;
        bag.items.swap(nextGear);
        bool overflow=false;
        for(int id:picks){
            int first=int(bag.items.size());
            bag.addOffer(id);
            for(int i=first;i<int(bag.items.size());++i){
                b.record(bag.items[i].id);
                if(!bag.stow(i,startingPosition(i%4)))overflow=true;
            }
        }
        route.generate(b.maps,b.rng);overview=true;toRoute();
        // A pre-filled developer bag might have no room for all free items.
        if(overflow)page=Loot;
    }
    V spot(int id)const{
        auto& n=route.stops[id];
        return {overview?65+115.f*n.depth:n.pos.x-offset,n.pos.y};
    }
    int hoverStop()const{
        if(!mapBounds.has(mouse))return -1;
        for(int i=0;i<int(route.stops.size());++i)
            if(dist(spot(i),mouse)<=(route.stops[i].type==Room::Boss?40:32))return i;
        return -1;
    }
    void pan(){if(panning)offset=clamp(panStart-mouse.x,0.f,maxPan);}
    void wheel(int dz){
        if(page==Shop&&selling)changeSellPage(-dz);
        if(page==Route&&!overview&&!panning)offset=clamp(offset-dz*90.f,0.f,maxPan);
        if(page==Service&&visit.type==Room::Forge&&!visit.used)
            forgePage=clamp(forgePage-dz,0,max(0,(int(b.bag.items.size())-1)/6));
    }
    bool enterStop(int id){
        if(!route.travel(id,b.dev))return false;
        auto& n=route.here();tip.clear();panning=false;
        if(n.type==Room::Combat||n.type==Room::Boss){
            b.start(n.terrain,n.type==Room::Boss,n.tier(),n.depth);page=Fight;
        }else if(n.type==Room::Shop){
            market.refresh(b);selling=false;page=Shop;
        }else{
            visit.enter(n.type,b.pl);forgePage=0;page=Service;
        }
        return true;
    }
    void routeClick(){
        if(overviewBtn.has(mouse)){overview=!overview;panning=false;return;}
        if(locateBtn.has(mouse)){overview=false;locate();return;}
        if(!mapBounds.has(mouse))return;
        int i=hoverStop();
        if(i>=0){
            if(!enterStop(i))tip=b.dev?"起點是營地，請選擇任一關卡。":"請選擇亮起且與目前位置相連的節點。";
        }else if(!overview){panning=true;panStart=offset+mouse.x;}
    }
    void road(int from,int to){
        V a=spot(from),d=spot(to)-a;
        bool open=!b.dev&&from==route.current(),used=route.visited(from)&&route.visited(to);
        int col=open?0xffbe8d:used?red:0x8b727a;
        if(a.x>1340||a.x+d.x< -60)return;
        float len=d.norm();
        V v=d*(1/len);
        line(a,a+d,0x160f15,6);
        if(used)line(a,a+d,col,3);
        else for(float s=0;s<len;s+=open?13:11)
            line(a+v*s,a+v*min(s+(open?8:5),len),col,open?3:2);
        if(open){
            V p=a+d*.52f,n{-v.y,v.x};
            tri(p+v*7,p-v*5+n*5,p-v*5-n*5,col);
        }
    }
    void token(int id,bool hot){
        const Stop& n=route.stops[id];V p=spot(id);
        if(p.x< -52||p.x>1332)return;
        bool cur=id==route.current(),go=route.open(id,b.dev),past=route.visited(id)&&!cur;
        bool boss=n.type==Room::Boss;
        int accent=roomTone[int(n.type)],rim=hot?white:cur?red:go?goldInk:boss?red:past?ruby:0x84717a;
        float r=boss?38:26;
        auto ring=[&](float radius,int v,float t){al_draw_circle(p.x,p.y,radius,color(v),t);};
        al_draw_filled_circle(p.x,p.y,r+4,color(0x100d12));
        if(cur||go||boss){
            ring(r+5,cur?ruby:boss?0xba2735:0xb26f47,1.5f);
            if(go&&(!b.dev||hot))ring(r+8+2*sinf(clock*3),0x754332,1);
            for(V v:array<V,4>{{{0,1},{1,0},{0,-1},{-1,0}}})diamond(p+v*(r+5),3.5f,rim);
        }
        al_draw_filled_circle(p.x,p.y,r,color(hot?0x493036:cur?0x681c29:go?0x36211e:0x1a161e));
        ring(r,rim,go||cur||hot?2.5f:1.5f);
        glyph(n.type,p,boss?3:2,cur?white:past&&!go?muted:accent);
        if(n.type==Room::Combat&&b.maps[n.terrain].climate!=Normal){
            auto tag=b.maps[n.terrain].climate;
            V pos=p+V{23,-21};al_draw_filled_circle(pos.x,pos.y,12,color(ink));
            mid(pos.x,pos.y-9,17,tag==Cold?"寒":tag==Hot?"炎":"暗",tag==Cold?shellInk:tag==Hot?light:0xc7acf4);
        }
        if(cur){
            V q=p+V{0,-42+2*sinf(clock*3)};
            tri(q,q+V{-6,-9},q+V{6,-9},white);
        }
        if(past)diamond(p+V{19,17},6,red);
        if(b.dev&&route.freeProgress==id&&!cur){
            diamond(p+V{0,-40},9,ink);diamond(p+V{0,-40},6,goldInk);
        }
    }
    string effect(const Stop& n)const{
        switch(n.type){
        case Room::Combat:return climates[b.maps[n.terrain].climate]+"   /   敵人 "+to_string(3+n.tier()/2)+" 名，每擊敗一名可得 "+to_string(Battle::goldPerKill(n.depth,b.maps[n.terrain].climate))+" 金幣。";
        case Room::Shop:return string("四把武器、背包擴充。")+(n.saleUsed?"本店已收購過武器。":"本店可收購一件武器。");
        case Room::Inn:
            if(b.pl.role==Vampire)return "吸血鬼在旅店門外停留，無法回血或提升生命上限。";
            if(b.pl.hp==b.pl.maxhp)return "目前滿血，進入後生命上限與目前生命各增加 8 點。";
            return "回復生命上限的 50%，本次可回復 "+to_string(b.pl.innHeal())+" 點。";
        case Room::Forge:return "免費修復一把受損武器。";
        case Room::Dojo:return "選擇左手或右手，熟練度增加 8 點。";
        case Room::Boss:return b.mirror.first?"擊碎鏡子，留下第一道鏡像。":"挑戰上一次成功通關的自己。";
        default:return b.dev?"點選任一關卡即可前往，包含首領。":"選擇與營地相連的戰場，開始遠征。";
        }
    }
    void status(){
        txt(426,25,20,roster[b.pl.role].name,white);
        txt(505,25,20,b.dev?"生命  ∞":"生命  "+to_string(b.pl.hp)+" / "+to_string(b.pl.maxhp),light);
        txt(666,25,20,b.dev?"左手 ∞    右手 ∞":"左手  "+to_string(b.pl.skill[1])+"     右手  "+to_string(b.pl.skill[2]),steel);
        diamond({899,37},8,goldInk);txt(915,24,22,to_string(b.pl.gold)+"  金幣",goldInk);
    }
    void mapScreen(){
        head("遠征地圖","");status();btn(mapHome,"返回主選單",false,19);
        al_set_clipping_rectangle(0,74,1280,482);
        scenery(mapBounds,overview?1:offset/maxPan,202);
        for(int i=0;i<int(route.stops.size());i++)for(int j:route.stops[i].next)road(i,j);
        int hot=hoverStop();
        for(int i=0;i<int(route.stops.size());i++)token(i,i==hot);
        for(int d=0;d<=Expedition::last;d++){
            float x=overview?65+115.f*d:103+Expedition::spacing*d-offset;
            if(x<0||x>1280)continue;
            mid(x,102,18,d==0?"起點":d==Expedition::last?"鏡室":num(d),d==route.here().depth?light:steel,d==0||d==Expedition::last?0:1);
        }
        al_reset_clipping_rectangle();
        fill({0,555,1280,165},0x151319);line({0,555},{1280,555},0x66444e);
        int show=hot>=0?hot:route.current();
        const Stop& n=route.stops[show];
        glyph(n.type,{57,603},2.5f,roomTone[int(n.type)]);
        txt(94,570,28,n.name);
        txt(268,575,21,n.label(),roomTone[int(n.type)]);
        bool go=route.open(show,b.dev);
        string state=show==route.current()?(go?"目前位置 · 可重玩":"目前位置"):
                     go?(b.dev?"自由選關":"可前往"):route.visited(show)?"已通過":"尚不可選";
        txt(350,575,19,state,go?goldInk:dust);
        txt(94,608,19,tip.empty()?effect(n):tip,tip.empty()?steel:light,0,3);
        for(int k=1;k<=6;k++){
            float x=54+129.f*(k-1);
            glyph(Room(k),{x,674},1.6f,roomTone[k]);txt(x+22,663,20,roomLabel[k],steel);
        }
        if(b.dev){
            const auto& next=route.stops[route.resumePoint()];
            end(1248,574,20,"開發者模式   /   自由選關",goldInk);
            end(1248,605,18,"關閉後接續   ·   第 "+num(next.depth)+" 站   "+next.name,steel);
        }else end(1248,577,20,"進度  "+num(route.here().depth)+" / 10     ·     "+(overview?string("全圖模式"):string("滾輪或拖曳空白處移動")),dust);
        btn(overviewBtn,overview?"放大路線":"查看全圖");btn(locateBtn,"目前位置",true);
    }

    static constexpr Box sellBtn{701,638,275,56},sellConfirm{871,517,344,58};
    bool selling=false;
    int sellPage=0,sellItem=-1;
    int sellPages()const{return max(1,(int(b.bag.items.size())+5)/6);}
    Box sellRow(int slot)const{return {32.f+399*(slot%2),151.f+149*(slot/2),383,135};}
    void changeSellPage(int step){
        int next=clamp(sellPage+step,0,sellPages()-1);
        if(next!=sellPage){sellPage=next;sellItem=-1;tip.clear();}
    }
    void sellClick(){
        if(leaveBtn.has(mouse)){selling=false;sellItem=-1;return;}
        if(prevBtn.has(mouse)){changeSellPage(-1);return;}
        if(moreBtn.has(mouse)){changeSellPage(1);return;}
        for(int i=0;i<6;++i)if(sellRow(i).has(mouse)){
            int k=sellPage*6+i;
            if(k<int(b.bag.items.size())&&b.bag.items[k].slot==Bag)sellItem=k;
            return;
        }
        if(sellConfirm.has(mouse)&&sellItem>=0&&sellItem<int(b.bag.items.size())){
            const auto& w=cat[b.bag.items[sellItem].id];
            int gold=b.pl.gold;
            if(market.sell(b,route.here(),sellItem)){
                tip="已賣出「"+w.name+"」，獲得 "+to_string(b.pl.gold-gold)+" 金幣。";
                selling=false;sellItem=-1;
            }
        }
    }
    void resaleScreen(){
        head("賣出武器","");status();
        roomArt.draw(Room::Shop,b.pl.role,{0,74,1280,535},75);
        txt(32,96,29,route.here().name+"   /   收購",white);
        end(1246,103,19,"每間商店只收購一件武器，確認後無法取回。",goldInk);
        for(int i=0;i<6;++i){
            int k=sellPage*6+i;
            auto r=sellRow(i);bool selected=k==sellItem;
            fill(r,selected?0x361e28:0x19171e);frame(r,rail);
            if(k>=int(b.bag.items.size()))continue;
            auto& item=b.bag.items[k];auto& w=cat[item.id];int accent=w.color();
            if(item.slot!=Bag)continue;
            if(selected||r.has(mouse)){frame(r,selected?red:steel,2);corners(r,selected?light:steel);}
            fill({r.x+3,r.y+6,3,r.h-12},accent);
            sprite(w.id,{r.x+61,r.y+68},90);
            txt(r.x+121,r.y+16,23,w.name);
            end(r.x+363,r.y+20,18,w.rank(),accent);
            txt(r.x+121,r.y+55,18,"耐久 "+to_string(item.life)+" / "+to_string(w.life),steel);
            meter(r.x+124,r.y+89,91,4,float(item.life)/w.life,accent);
            end(r.x+363,r.y+82,24,"+"+to_string(Market::resale(w,item.life))+" 金幣",goldInk);
        }
        field({838,151,410,433},0x18151d);
        bool ready=sellItem>=0&&sellItem<int(b.bag.items.size());
        if(ready){
            auto& item=b.bag.items[sellItem];auto& w=cat[item.id];
            int price=Market::resale(w,item.life);
            mid(1043,174,21,w.rank()+"   /   "+(w.two()?"雙手武器":"單手武器"),w.color());
            rosette({1043,282},78);sprite(w.id,{1043,282},122);
            mid(1043,369,28,w.name);
            mid(1043,414,21,"原價 "+to_string(w.price)+"     收購價 "+to_string(price),goldInk);
            mid(1043,457,20,"持有金幣   "+to_string(b.pl.gold)+"   →   "+to_string(b.pl.gold+price),white);
        }else{
            rosette({1043,288},76);diamond({1043,288},16,goldInk);
            mid(1043,395,24,"請選擇要賣出的武器",white);
            mid(1043,442,18,"收購價依原價和剩餘耐久計算",dust);
        }
        btn(sellConfirm,"確認賣出",true,22,ready);
        btn(prevBtn,"上一頁",false,19,sellPage>0);btn(moreBtn,"下一頁",false,19,sellPage+1<sellPages());
        txt(304,652,21,to_string(sellPage+1)+" / "+to_string(sellPages()),steel,0,1);
        txt(416,654,18,"滿耐久可賣原價的一半，金額無條件捨去。",dust);
        btn(leaveBtn,"取消並返回商店");
    }
    void storeClick(){
        if(selling){sellClick();return;}
        if(sellBtn.has(mouse)){
            if(route.here().saleUsed)tip="這間商店已收購過一件武器。";
            else if(b.bag.items.empty())tip="背包裡沒有可賣出的武器。";
            else{selling=true;sellPage=0;sellItem=-1;}
            return;
        }
        if(leaveBtn.has(mouse)){toRoute();return;}
        if(expandBtn.has(mouse)){
            if(b.pl.bagLevel>=Player::maxBagLevel)tip="背包已達最高等級。";
            else if(b.pl.gold<market.upgradeCost(b.pl))tip="金幣不足。";
            else if(market.upgrade(b))tip="擴充完成，背包容量已增加至 "+packDimensions(b.bag.area)+"。";
            else tip="請在戰後整理舊背包，再購買擴充。";
            return;
        }
        for(int k=0;k<4;k++)if(buyButton(k).has(mouse)){
            if(market.reserve(b,k))page=Purchase;
            else tip=market.sold[k]?"這件武器已售出。":"金幣不足。";
            return;
        }
    }
    void packOffer(){
        const auto& p=b.pl;
        int cost=market.upgradeCost(p);bool full=p.bagLevel==Player::maxBagLevel;
        bool available=!full&&p.gold>=cost;
        Box row{32,515,1216,85};
        field(row,available&&expandBtn.has(mouse)?0x2e2027:0x1e1b21);
        // Pixel satchel, brass clasps and side pockets.
        auto rect=[](int x,int y,int w,int h,int col){fill({52.f+3*x,530.f+3*y,3.f*w,3.f*h},col);};
        rect(6,0,6,4,0x926445);rect(7,1,4,3,ink);rect(0,8,18,8,0x73442e);
        rect(2,3,14,15,ink);rect(3,4,12,13,0x994828);rect(3,5,12,5,0xe29753);
        rect(4,10,10,1,0x512625);rect(4,15,10,1,0x6b321e);
        for(int x:{5,11}){rect(x,4,2,10,0x582a20);rect(x,9,2,2,goldInk);}
        txt(128,528,24,"背包擴充");txt(128,564,17,"等級  "+to_string(p.bagLevel)+" / "+to_string(Player::maxBagLevel),goldInk);
        for(int i=0;i<Player::maxBagLevel;i++)diamond({235.f+19*i,573},6,i<p.bagLevel?goldInk:0x50464b);
        line({335,531},{335,584},rail);
        string sizes=packDimensions(b.bag.area);
        if(!full)sizes+="    →    "+packDimensions(p.packSize(p.bagLevel+1));
        txt(365,531,24,sizes,white);
        txt(365,564,17,full?"背包已達最大容量":"寬度 +24　高度 +12　／　擊敗首領後繼承",steel);
        btn(expandBtn,full?"已達滿級":string(available?"升級  ":"金幣不足  ")+to_string(cost)+" 金幣",available,20,available);
    }
    void storeScreen(){
        if(selling){resaleScreen();return;}
        head("商店","");status();
        roomArt.draw(Room::Shop,b.pl.role,{0,74,1280,535},94);
        al_draw_filled_rectangle(0,74,1280,143,al_premul_rgba(9,7,13,86));
        al_draw_filled_rectangle(0,460,1280,512,al_premul_rgba(9,7,13,154));
        txt(32,92,31,route.here().name);
        end(1246,100,19,b.pl.role==Merchant?"商人優惠  /  武器與背包擴充均已套用七五折。":"每次到訪提供四把武器與背包擴充。",steel);
        int detail=-1;
        for(int i=0;i<4;i++){
            const Weapon& w=cat[market.stock[i]];
            auto r=offer(i);float x=r.x+19,cx=r.center().x;bool over=r.has(mouse);
            bool sold=market.sold[i],enough=b.pl.gold>=b.pl.price(w);
            al_draw_filled_rectangle(r.x,r.y,r.x+r.w,r.y+r.h,
                over?al_premul_rgba(39,27,36,228):al_premul_rgba(21,19,26,202));
            frame(r,rail);corners(r,0x59525c,7);
            if(over){frame(r,goldInk);detail=i;}
            txt(x,159,18,w.rank()+"   /   "+(w.two()?"雙手":"單手"),w.color());end(x+254,159,18,"耐久 "+to_string(w.life)+" / "+to_string(w.life),steel);
            rosette({cx,235},58);sprite(w.id,{cx,235},94);
            mid(cx,297,isBow(w.id)?24:28,w.offerName(),w.color());mid(cx,332,18,"傷害 "+to_string(w.dmg)+"     格擋 "+to_string(w.guard)+"     難度 "+to_string(w.diff),steel);
            mid(cx,359,17,w.tags=="－"?"一般武器":w.tags,light);
            btn(buyButton(i),sold?"已售出":string(enough?"購買   ":"金幣不足   ")+to_string(b.pl.price(w))+" 金幣",enough&&!sold,20,!sold&&enough);
        }
        if(detail>=0){
            auto& w=cat[market.stock[detail]];
            txt(37,473,20,"射程  "+to_string(w.lo)+"–"+to_string(w.hi)+"    體力  "+to_string(w.cost)+"    移速  "+to_string(w.speed)+"%     /     "+w.desc,steel);
        }else txt(37,473,20,"弓弩附贈 1 支緋羽箭。將滑鼠移到武器上方查看射程與特性。",dust);
        packOffer();
        txt(34,655,20,tip.empty()?"武器收納後付款。每間商店可賣出一件武器。":tip,tip.empty()?goldInk:light);
        bool used=route.here().saleUsed;
        btn(sellBtn,used?"本店已收購   1 / 1":"賣出武器   0 / 1",false,21,!used&&!b.bag.items.empty());
        btn(leaveBtn,"返回地圖   ›",true);
    }
    void serviceClick(){
        if(leaveBtn.has(mouse)){toRoute();return;}
        if(visit.type==Room::Dojo){
            for(int h:{Left,Right})if(training(h).has(mouse))visit.train(b.pl,h);
        }
        if(visit.type!=Room::Forge||visit.used)return;
        if(prevBtn.has(mouse)&&forgePage>0)--forgePage;
        else if(moreBtn.has(mouse)&&(forgePage+1)*6<int(b.bag.items.size()))++forgePage;
        else for(int i=0;i<6;i++)if(forgeButton(i).has(mouse))visit.repair(b.bag,forgePage*6+i);
    }
    void eventScene(const Stop& n){
        const auto& player=b.pl;
        const bool dojo=n.type==Room::Dojo,inn=n.type==Room::Inn;
        const bool outside=inn&&player.role==Vampire;
        int accent=roomTone[int(n.type)];
        constexpr Box scene{32,106,768,512};
        roomArt.draw(n.type,player.role,scene);
        frame(scene.pad(3),0x5e4749);corners(scene.pad(5),accent,18);
        glyph(n.type,{862,155},2,accent);
        txt(894,142,22,"第 "+num(n.depth)+" 站",accent);
        txt(842,187,42,n.name);
        line({842,253},{1228,253},rail);diamond({842,253},4,accent);
        if(dojo){
            txt(842,283,24,visit.used?"本次修練已完成":"選擇要修練的手");
            txt(842,320,19,visit.used?visit.result:"熟練度增加 8 點，每次到訪限選一手。",visit.used?goldInk:steel);
            for(int h:{Left,Right}){
                Box r=training(h);
                bool hot=!visit.used&&r.has(mouse);
                field(r,hot?0x38212d:slab);
                if(hot)corners(r,red,16);
                txt(r.x+19,r.y+21,24,h==Left?"左手":"右手");
                string points=b.dev?"∞":to_string(player.skill[h]);
                if(!visit.used&&!b.dev)points+="  →  "+to_string(player.skill[h]+8);
                txt(r.x+91,r.y+20,26,points,goldInk,0,b.dev?0:1);
                if(!visit.used)btn({r.x+257,r.y+12,115,46},h==Left?"修練左手":"修練右手",true,19);
            }
        }else if(inn){
            txt(842,287,25,outside?"吸血鬼停在旅店門外。":"你在旅店裡歇了一晚。");
            txt(842,330,20,visit.result,outside?light:accent);
            txt(842,425,20,"生命",steel);
            end(1228,415,32,b.dev?"∞":to_string(player.hp)+" / "+to_string(player.maxhp),white,b.dev?0:1);
            meter(842,465,386,11,b.dev?1.f:float(player.hp)/player.maxhp,red);
        }else{
            txt(842,287,25,"修復完成");
            txt(842,332,20,"武器耐久已回滿。",steel);
            field({842,401,386,78});
            mid(1035,425,24,visit.result,goldInk);
        }
        line({32,636},{1248,636},rail);
        txt(34,661,19,visit.used?"離開後無法回到此處。":"離開前可選擇一手修練。",dust);
        btn(leaveBtn,"返回地圖   ›",true);
    }
    void serviceScreen(){
        auto& n=route.here();
        head(n.label(),"");status();
        if(n.type!=Room::Forge||visit.used){eventScene(n);return;}
        roomArt.draw(Room::Shop,b.pl.role,{0,74,1280,535},76);
        glyph(n.type,{182,129},2,roomTone[4]);txt(219,108,32,n.name);
        end(1118,118,20,"選擇一把受損武器，免費補滿耐久。",goldInk);
        auto& items=b.bag.items;int size=int(items.size());
        for(int i=0;i<6&&forgePage*6+i<size;i++){
            auto& a=items[forgePage*6+i];const auto& w=cat[a.id];auto r=forgeRow(i);
            field(r,r.has(mouse)?0x30212a:slab);sprite(a.id,{202,r.y+30},49);
            txt(258,r.y+15,23,w.name);
            meter(473,r.y+26,263,7,float(a.life)/w.life,red);
            txt(783,r.y+18,20,"耐久 "+to_string(a.life)+" / "+to_string(w.life),steel);
            bool full=a.life>=w.life;
            btn(forgeButton(i),full?"已滿":"修復",!full,18,!full);
        }
        if(!size)mid(640,334,27,"背包內沒有武器。",steel);
        if(size>6){
            btn(prevBtn,"上一頁",false,19,forgePage>0);btn(moreBtn,"下一頁",false,19,6*(forgePage+1)<size);
            txt(300,654,20,to_string(forgePage+1)+" / "+to_string((size+5)/6),dust);
        }
        mid(640,652,23,"離開後無法回到此處。",dust);
        btn(leaveBtn,"返回地圖   ›",true);
    }
};
} // namespace wo
