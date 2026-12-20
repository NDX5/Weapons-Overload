#pragma once
#include "fighters.hpp"
namespace wo {
struct Game:Lobby{
    Battlefield battlefield;
    Fighters fighters;
    int hand=0,menu=0,drag=-1;
    bool spinning=false,aim=false,dragHand=false;
    Action mode=Strike;
    Item moving{};V grab{};
    const Box backpack{802,614,180,70},finish{1000,614,230,70},trash{726,637,241,55};
    Box handBox(int h)const{return {h==Left?175.f:879.f,205,226,239};}
    Box combatHand(int h)const{return {h==Left?334.f:563.f,587,215,105};}
    Box menuBtn(int i)const{return {combatHand(menu).x,494.f-i*50,215,46};}
    Box groundBtn(int k)const{return {k<3?175.f:879.f,158.f+(k%3)*130,226,121};}
    int enemyAt(V pos)const{
        if(!arena.has(pos))return -1;
        int best=-1;float nearest=24;
        for(int i=0;i<(int)b.foes.size();i++){
            V centre=Fighters::origin(b.foes[i].p);
            float d=min(dist(b.foes[i].p,pos),dist(centre+V{0,-15},pos));
            if(d<nearest&&b.seen(b.foes[i]))nearest=d,best=i;
        }
        return best;
    }
    void enemyRange(const Enemy& e){
        if(e.boss&&b.mirror.first)return;
        const auto& w=cat[e.equipped()];
        const int reach=e.status.blind?min(96,w.hi):w.hi;
        if(reach<w.lo)return;
        // Intersect the enemy's weapon band with its unobstructed sight.
        // The player's visibility mask is applied after this layer.
        auto rays=b.world().visible(e.p,180);
        const int rim=0xffb064,inner=0xd68a54;
        const auto band=alphaInk(0xcf3b35,.36f);
        for(size_t i=0;i<rays.size();i++){
            V a=rays[i]-e.p,d=rays[(i+1)%rays.size()]-e.p;
            float da=a.norm(),dd=d.norm();
            if(da<w.lo||dd<w.lo)continue;
            V p=e.p+a*(w.lo/da),q=e.p+d*(w.lo/dd);
            V r=e.p+a*min(1.f,reach/da),s=e.p+d*min(1.f,reach/dd);
            al_draw_filled_triangle(p.x,p.y,q.x,q.y,r.x,r.y,band);
            al_draw_filled_triangle(r.x,r.y,q.x,q.y,s.x,s.y,band);
            if(da>=reach&&dd>=reach)line(r,s,rim,2);
            if(int((atan2f(a.y,a.x)+pi)*12/pi)%2==0)line(p,q,inner,2);
        }
    }
    vector<int> paintWorld(int hover){
        auto& m=b.world();V eye=b.pl.p;
        battlefield.ground(b,clock);
        if(hover>=0)enemyRange(b.foes[hover]);
        if(hand&&!menu){
            auto& w=b.bag.weapon(hand);
            al_draw_circle(eye.x,eye.y,mode==Toss?w.thi:w.hi,color(0xd35059),2);
            al_draw_circle(eye.x,eye.y,mode==Toss?w.tlo:w.lo,color(0xb78587),1);
        }else if(!lockedInput()&&!menu&&arena.has(mouse)&&hover<0&&dist(eye,mouse)<=b.sight()){
            auto path=m.route(eye,mouse,b.obstacles());
            if(!path.nodes.empty()&&path.length>2){
                bool can=path.length<=b.limit()&&(b.dev||(b.stamina(path.length)<=b.pl.energy&&b.pl.ap>0));
                int v=can?steel:red;
                for(float s=8;s<path.length;s+=9)diamond(path.at(s),1.7f,v);
                diamond(mouse,6,v);diamond(mouse,3,ink);
                string str="距離 "+to_string(int(ceil(path.length)))+"   體力 "+to_string(b.stamina(path.length));
                V p{clamp(mouse.x-84,38.f,1060.f),clamp(mouse.y-45,92.f,505.f)};
                fill({p.x,p.y,192,31},ink);mid(p.x+96,p.y+5,18,str,v);
            }
        }
        battlefield.occlude(b,clock);
        auto visible=fighters.drawActors(*this,b,clock);
        darkMask();
        return visible;
    }

    void darkMask(){
        float r=b.sight();if(r>=3000)return;
        V p=b.pl.p;
        for(int k=0;k<144;k++){
            V a=V{1,0}.rotate(k*pi/72),q=V{1,0}.rotate((k+1)*pi/72);
            tri(p+a*r,p+q*r,p+a*2000,0);tri(p+q*r,p+a*2000,p+q*2000,0);
        }
    }
    void debuffFrame(){
        auto& p=b.pl;
        bool fire=b.hasClimate(Hot)||p.status.burn,ice=b.hasClimate(Cold);
        bool blind=p.status.blind,slow=p.status.slow,stun=p.stun||(p.stunned&&b.step<0);
        if(!fire&&!ice&&!slow&&!blind&&!stun&&b.sight()>=3000)return;
        int edge=fire?0xfe5728:ice?0x8ad8ff:slow?0x7a9de3:stun?0xf5c351:0xa978df;
        frame({1,1,1278,718},edge,3);
        for(int x=0;x<1280;x+=6){
            float a=clock*5+x*.087f;
            float h=3+fabsf(sinf(a*.37f)*sinf(a))*22;
            if(fire){
                fill({float(x),720-h,6,h},0xb52c18);
                fill({float(x),720-h*.52f,6,h*.52f},0xff842c);
                if(x%42==0)fill({float(x),690-fmodf(clock*39+x,28.f),3,3},0xff9a36);
            }
            if(ice||slow||blind||stun){
                int hue=ice?0x8ad8ff:slow?0x829bed:stun?goldInk:0xbc7cee;
                tri({float(x),2},{float(x+6),2},{x+3.f,h*.56f},hue);
            }
        }
        if(fire)for(int i=0;i<74;i++){
            float y=720-fmodf(83*i+clock*95,720.f);
            float size=2+fabsf(sinf(clock*6+i))*9;
            for(float x:{0.f,1280.f-size})fill({x,y,size,9},i%3?0xd44122:0xff8c23);
        }
        string tags;
        if(fire)tags+=b.hasClimate(Hot)?"炙熱 · 燃燒  ":"燃燒 "+to_string(p.status.burn)+"  ";
        if(ice)tags+="寒冷  ";
        if(blind)tags+="失明 "+to_string(p.status.blind)+"  ";
        else if(b.sight()<3000)tags+="黑暗  ";
        if(stun)tags+="暈眩  ";
        if(slow)tags+="遲緩 "+to_string(p.status.slow)+"  ";
        mid(640,81,18,tags,edge);
    }
    bool lockedInput()const{return b.busy()||b.fx.left>0;}
    void enemyHeader(const Enemy& a){
        const auto& w=cat[a.equipped()];
        const bool inert=a.boss&&b.mirror.first;
        string info=a.armored?"甲殼":"血肉";
        if(a.boss)info=inert?"初始鏡像":roster[b.mirror.role].name+"鏡像 · "+info;
        info+="    生命 "+to_string(a.hp)+"/"+to_string(a.maxhp)+"    距離 "+to_string(int(dist(b.pl.p,a.p)));
        if(!inert){
            info+="    敵方射程 "+to_string(w.lo)+"–"+to_string(w.hi);
            if(!hand)info+=b.canHit(a.p,b.pl.p,w,Strike)&&(!a.status.blind||b.detects(a))?"  ·  你在射程內":"  ·  你在射程外";
            if(isBow(a.weapon))info+=a.arrows()?"    餘箭 "+to_string(a.arrows())+" 支 / "+to_string(a.shots())+" 發":"    "+cat[a.weapon].name+" 箭盡";
            if(a.status.blind&&w.id)info+="    失明扣 "+to_string(Battle::blindPenalty);
        }
        if(hand){
            auto& own=b.bag.weapon(hand);
            info+=b.canHit(b.pl.p,a.p,own,mode)?"    預計傷害 "+to_string(b.damage(own,mode,a,false)):"    超出射程";
        }
        int size=18;
        while(size>11&&al_get_text_width(font(size),info.c_str())>580)--size;
        txt(427,10,size,info,steel);
        if(inert){txt(427,38,20,"無攻擊能力",dust);return;}

        // Keep the weapon's base values visible even with no attack or block planned.
        float x=427;
        auto fieldText=[&](const string& value,int col){
            txt(x,37,20,value,col);x+=al_get_text_width(font(20),value.c_str())+19;
        };
        fieldText(w.id?w.rank()+" · "+w.name:w.name,w.color());
        fieldText("攻擊力 "+to_string(b.enemyBaseDamage(a)),white);
        fieldText("格擋值 "+to_string(w.guard),white);
        if(auto chance=b.intentChance(a,Hit))fieldText("攻擊檢定 "+to_string(*chance)+"%",light);
        if(auto chance=b.intentChance(a,Block))fieldText("格擋檢定 "+to_string(*chance)+"%",0xa4d9ff);
    }
    void fight(){
        head(b.bossStage?"鏡室":b.world().name,"第 "+num(route.here().depth)+" 站   /   回合 "+num(b.round));
        int e=enemyAt(mouse);
        al_set_clipping_rectangle(32,88,1216,460);
        auto visible=paintWorld(e);
        al_reset_clipping_rectangle();
        auto& p=b.pl;
        int remaining=std::count_if(b.foes.begin(),b.foes.end(),[](const Enemy& e){return e.active();});
        end(1228,574,18,"敵人 "+to_string(remaining),dust);
        txt(33,581,19,"生命",dust);end(293,581,21,b.dev?"∞":to_string(p.hp)+" / "+to_string(p.maxhp),white,1);
        meter(34,610,260,9,b.dev?1.f:float(p.hp)/p.maxhp,red);
        txt(33,637,19,"體力",dust);end(293,637,21,b.dev?"∞":to_string(p.energy)+" / "+to_string(p.maxEnergy),white,1);
        meter(34,665,260,9,b.dev?1.f:float(p.energy)/p.maxEnergy,steel);
        for(int h:{Left,Right}){
            Box r=combatHand(h);auto& w=b.bag.weapon(h);int i=b.bag.hand(h);
            field(r);if(hand==h||menu==h||r.has(mouse))frame(r,red,2);
            if(w.id)sprite(w.id,{r.x+43,r.y+55},67);
            else{diamond({r.x+43,r.y+53},25,rail);mid(r.x+43,r.y+42,19,"手",dust);}
            bool gained=b.skillFlash[h]>0;
            txt(r.x+84,r.y+12,17,string(h==Left?"左手":"右手")+"  熟練 "+(b.dev?"∞":to_string(p.skill[h]))+(gained?"  +1":""),gained?goldInk:dust);
            txt(r.x+84,r.y+37,22,w.name,w.id?w.color():white);
            string detail=i>=0?"耐久 "+to_string(b.bag.items[i].life)+" / "+to_string(w.life):"免檢定";
            if(isBow(w.id))detail="箭 "+to_string(b.bag.arrows())+"   耐久 "+to_string(b.bag.items[i].life)+"/"+to_string(w.life);
            txt(r.x+84,r.y+72,16,p.locked(h)?"格擋中":detail,p.locked(h)||(isBow(w.id)&&!b.bag.arrows())?light:steel);
        }
        txt(804,574,19,"行動點",dust);
        if(b.dev)txt(903,570,32,"∞",light);
        else for(int k=0;k<b.actionLimit();k++)diamond({889.f+26*k,586},9,p.ap>k?red:rail);
        txt(1002,574,18,"移動上限  "+to_string(int(b.limit())),dust);
        btn(backpack,"背包",false,24,!lockedInput());btn(finish,"結束回合",true,24,!lockedInput());
        int h=hand?hand:menu?menu:combatHand(Left).has(mouse)?Left:combatHand(Right).has(mouse)?Right:0;
        if(h){
            auto& w=b.bag.weapon(h);int sk=b.skill(h);
            string str="成功 "+to_string(w.chance(sk))+"%   爆擊 "+to_string(w.crit(sk))+"%   體力 "+to_string(w.cost)+"   格擋 "+to_string(w.guard);
            str+="   射程 "+to_string(mode==Toss?w.tlo:w.lo)+" – "+to_string(mode==Toss?w.thi:w.hi);
            if(isBow(w.id))str+="   箭矢剩餘 "+to_string(b.bag.shots())+" 發";
            if(hand)str+=mode==Toss?"    投擲  /  點選目標":mode==Charge?"    蓄力  /  點選目標":"    左鍵選擇目標";
            else str+="    左鍵攻擊  /  右鍵選單";
            mid(640,550,18,str,light);
        }else if(finish.has(mouse)&&!lockedInput()){
            int gain=min(p.maxEnergy-p.energy,p.ap*roster[p.role].regen);
            string hint=b.dev?"體力無限":"結束回合可回復 "+to_string(gain)+" 點體力";
            if(b.fullRest()&&!b.bossStage)hint+="   ·   整回合未花行動點，尚未發現你的敵人會朝你巡邏";
            mid(640,550,18,hint,b.fullRest()&&!b.bossStage?goldInk:steel);
        }else mid(640,550,17,"左鍵移動   ·   拖曳手上的武器攻擊   ·   右鍵點擊手部選擇格擋或特殊動作",dust,3);
        debuffFrame();
        if(dragHand&&hand)sprite(b.bag.weapon(hand).id,e<0?mouse:mouse+V{30,-11},e<0?56:32);
        fighters.drawLabels(*this,b,std::move(visible),e,dragHand&&hand);
        if(menu){
            auto& w=b.bag.weapon(menu);
            btn(menuBtn(0),"格擋    1 點");btn(menuBtn(1),"攻擊    1 點");
            if(w.thi)btn(menuBtn(2),"投擲    1 點");
            if(w.has("蓄力"))btn(menuBtn(2),"蓄力攻擊    2 點");
        }
        if(e>=0)enemyHeader(b.foes[e]);
        else{
            int size=19;
            while(size>11&&al_get_text_width(font(size),b.log.c_str())>580)--size;
            txt(427,25,size,b.log,dust);
        }
    }
    vector<int> ground()const{
        vector<int> v;
        for(int i=0;i<(int)b.bag.items.size();i++)if(b.bag.items[i].slot==Ground)v.push_back(i);
        return v;
    }
    Pack& visiblePack(){return page==Grant?draft:b.bag;}
    const Pack& visiblePack()const{return page==Grant?draft:b.bag;}
    int atItem(V pos)const{
        auto& pack=visiblePack();
        if(pack.area.has(pos)){
            for(int k=(int)pack.items.size()-1;k>=0;k--)
                if(pack.items[k].slot==Bag&&inside(pos,pack.items[k].polygon(cat)))return k;
        }
        if(page==Inventory){
            for(int h:{Left,Right})if(handBox(h).has(pos))return pack.hand(h);
        }else if(page==Grant){
            if(handBox(Left).has(pos)&&pack.items.back().slot==Ground)return int(pack.items.size())-1;
        }else{
            auto g=ground();
            for(int i=0;i<6;++i)if(groundBtn(i).has(pos)&&groundPage*6+i<(int)g.size())return g[groundPage*6+i];
        }
        return -1;
    }
    void inventory(){
        bool grant=page==Grant,deal=page==Purchase,loot=page==Loot||deal||grant;
        bool departure=page==Loot&&route.current()==0;
        auto& pack=visiblePack();
        int price=deal?b.pl.price(cat[market.stock[market.pending]]):0;
        string subtitle=grant?(beforeRun()?"開發者模式    /    下輪背包":"開發者模式    /    目前背包"):
            departure?"起始武器    /    背包空間不足":
            deal?"金幣 "+to_string(b.pl.gold)+"    /    商品價格 "+to_string(price):
            loot?"擊敗 "+to_string(b.kills())+" 名敵人    /    +"+to_string(b.reward)+" 金幣    /    持有 "+to_string(b.pl.gold):
            "整理裝備    /    回合  "+num(b.round);
        head(grant?"領取武器":departure?"出發前整理":deal?"收納商品":loot?"戰利品":"背包",subtitle);
        int level=grant&&beforeRun()?b.growth.bagLevel:b.pl.bagLevel;
        mid(640,97,23,"收納區   /   背包等級 "+to_string(level)+"   ·   "+packDimensions(pack.area));
        mid(640,132,19,"拖曳時按住右鍵旋轉   /   單擊右鍵翻面",dust,3);
        if(!loot){
            mid(handBox(Left).center().x,112,21,b.dev?"行動點   ∞":"行動點   "+to_string(b.pl.ap)+" / "+to_string(b.actionLimit()),light);
            mid(handBox(Right).center().x,112,21,b.dev?"體力   ∞":"體力   "+to_string(b.pl.energy)+" / "+to_string(b.pl.maxEnergy),steel);
        }
        fill(pack.area,0x1c191f);texture(pack.area,0x302b34,18);frame(pack.area,0x675963,2);corners(pack.area,light,13);
        int hot=drag>=0?drag:atItem(mouse);
        for(int i=0;i<(int)pack.items.size();i++){
            auto& a=pack.items[i];if(i==drag||a.slot!=Bag)continue;
            sprite(a.id,a.p,cat[a.id].size,a.angle,a.flip);
            if(i==hot)outline(a.polygon(cat),light);
        }
        if(!loot){
            for(int h:{Left,Right}){
                Box r=handBox(h);field(r);
                if(r.has(mouse))frame(r,red,2);
                int k=pack.hand(h);
                mid(r.center().x,r.y+18,22,h==Left?"左手":"右手",white);
                if(k<0||k==drag){
                    mid(r.center().x,r.y+90,44,"+",muted,1);mid(r.center().x,r.y+185,18,"拖曳至此裝備",dust);
                }else{
                    auto& a=pack.items[k];sprite(a.id,r.center(),122);mid(r.center().x,r.y+190,21,cat[a.id].name);
                }
                mid(r.center().x,463,20,b.dev?"熟練度   ∞":"熟練度   "+to_string(b.pl.skill[h]),dust);
            }
            btn(trash,"拖曳至此丟棄",false,19);
            btn(nextBtn,"返回戰鬥   ›",true);
        }else if(grant){
            const auto& item=pack.items.back();bool ready=grantFits();
            Box r=handBox(Left);field(r);corners(r,goldInk);
            mid(r.center().x,r.y+17,20,ready?"已放入":"拖入背包",goldInk);
            if(!ready&&drag<0)sprite(item.id,r.center(),119);
            if(ready)diamond(r.center(),10,goldInk);
            mid(r.center().x,r.y+189,23,cat[item.id].name);
            Box side=handBox(Right);field(side);
            mid(side.center().x,227,22,"武器百科",light);
            mid(side.center().x,278,19,"傷害 "+to_string(cat[item.id].dmg)+"    格擋 "+to_string(cat[item.id].guard),white);
            mid(side.center().x,312,18,isBow(item.id)?"箭矢需另外領取":"耐久 "+to_string(item.life),goldInk);
            mid(side.center().x,374,18,"不消耗金幣或行動點",steel);
            mid(side.center().x,405,18,"關閉開發者模式後保留",steel);
            btn({716,638,252,56},"取消領取");
            btn(nextBtn,"確認加入",true,21,ready);
        }else{
            auto g=ground();
            groundPage=clamp(groundPage,0,max(0,((int)g.size()-1)/6));
            for(int i=0;i<6;i++){
                Box r=groundBtn(i);field(r);
                int j=i+groundPage*6;
                if(j>=(int)g.size()||drag==g[j])continue;
                auto& a=pack.items[g[j]];
                sprite(a.id,r.center()+V{0,-14},79);
                mid(r.center().x,r.y+92,18,cat[a.id].name+"  "+to_string(a.life)+"/"+to_string(cat[a.id].life),cat[a.id].color());
                if(deal&&g[j]>=int(market.original.size())){
                    frame(r,goldInk,2);
                    bool gift=isBow(market.stock[market.pending])&&a.id==arrowId;
                    txt(r.x+8,r.y+6,16,gift?"贈箭":"新品",goldInk);
                }
            }
            mid(groundBtn(0).center().x,108,22,deal?"暫放區":"待收納  "+to_string(g.size()),light);
            mid(groundBtn(3).center().x,108,20,string(deal?"暫放區   ":departure?"起始裝備   ":"戰利品   ")+to_string(groundPage+1)+" / "+to_string(max(1,(int(g.size())+5)/6)),dust);
            if(g.size()>6)btn(backBtn,"切換物品頁");
            if(deal){
                btn({716,638,252,56},"取消購買");
                btn(nextBtn,"確認付款  "+to_string(price)+" 金幣",true,20,market.packed(b));
            }else btn(nextBtn,"返回地圖   ›",true);
        }
        string info=grant?"將左側武器拖進背包，再按「確認加入」。可移動背包中的武器騰出空間。":
            deal?"所有金框物品都要放入背包才能付款。舊武器可拖往兩側，確認付款後才會丟棄。":
            loot?"離開前請收好裝備，左右兩側的物品不會帶到下一關。":"從背包拖曳到手上裝備。雙手武器一次裝備，消耗 1 點行動。";
        if(hot>=0){
            Item& a=pack.items[hot];auto& w=cat[a.id];
            info=w.rank()+"  ·  "+w.name+"    傷害 "+to_string(w.dmg)+"    格擋 "+to_string(w.guard)+"    耐久 "+to_string(a.life)+" / "+to_string(w.life)+"    "+w.tags;
            if(!loot){
                for(int h:{Left,Right}){
                    int s=b.dev?100000:b.pl.skillFor(h,w);
                    mid(handBox(h).center().x,500,19,"成功 "+to_string(w.chance(s))+"%   爆擊 "+to_string(w.crit(s))+"%",light);
                }
            }
        }
        mid(640,574,21,info,white);
        string note=grant?"取消領取會還原背包。":departure?"留在兩側的物品會被捨棄。":deal?"取消購買會還原背包。":loot?"戰後生命復原力 "+to_string(roster[b.pl.role].heal)+"。下一場體力回滿，雙手清空。":"交換裝備會取消該手的格擋。整理背包不耗行動點。";
        if(deal){
            int n=offerCount(market.stock[market.pending]),placed=0;
            for(size_t i=market.original.size();i<pack.items.size();++i)placed+=pack.items[i].slot==Bag;
            note="已收納 "+to_string(placed)+" / "+to_string(n)+"    "+note;
        }
        txt(loot&&!grant?226:35,654,19,tip.empty()?note:tip,tip.empty()?dust:light);
        if(drag>=0){
            bool good=pack.fits(moving,drag);
            sprite(moving.id,moving.p,cat[moving.id].size,moving.angle,moving.flip);
            outline(moving.polygon(cat),good?white:red,2);
        }
    }
    void draw(){
        if(page<=Starter)displayFront();
        else if(page==Route)mapScreen();
        else if(page==Shop)storeScreen();
        else if(page==Service)serviceScreen();
        else if(page==Fight)fight();
        else if(page==Inventory||page==Loot||page==Purchase||page==Grant)inventory();
        else{
            bool win=page==Victory;
            head(win?"破鏡":"遠征結束","遠征結算    /    第 "+num(route.here().depth)+" 站");
            if(win){
                auto inherited=[&](float x,int h){
                    int id=b.mirror.arms[h];
                    const auto& w=cat[id];
                    long long dmg=w.two()?b.pl.damage[Left][id]+b.pl.damage[Right][id]:b.pl.damage[h][id];
                    rosette({x,223},102);
                    if(id)sprite(id,{x,223},154);
                    else mid(x,205,26,"空手",dust);
                    string side=w.two()?"雙手":h==Left?"左手":"右手";
                    mid(x,339,25,side+"   /   "+w.name,w.color());
                    mid(x,380,19,id?"累積傷害  "+to_string(dmg)+"     耐久  "+to_string(w.life)+" / "+to_string(w.life):"沒有單手武器造成傷害",dust);
                };
                if(cat[b.mirror.arms[Right]].two())inherited(640,Right);
                else{inherited(435,Left);inherited(845,Right);}
            }else{
                rosette({640,272},140);
                sprite(21,{640,270},196,1.57f);
            }
            mid(640,428,43,win?"鏡中已留下你的身影":"止步於"+b.world().name);
            mid(640,491,22,win?"已繼承左右手熟練度、生命上限與背包容量。下輪普通敵人將變強。":
                b.growth.wins?"本輪新增的成長未保留。下輪從上次通關的能力開始。":"本輪成長未保留。下輪從角色初始能力開始。",dust);
            if(b.growth.wins)mid(640,533,21,growthSummary(),goldInk);
            mid(640,576,21,"攻擊  "+to_string(b.pl.attacks)+"   /   格擋  "+to_string(b.pl.blocks)+"    /    分數  "+to_string(b.score),light);
            btn(nextBtn,"返回主選單",true);
        }
        if(page!=Title&&page!=ResetPrompt&&homeBtn.has(mouse)){
            fill(homeBtn,dim);mid(125,30,20,page==Grant?"取消並返回主選單":"儲存並返回主選單");
        }
        if(saveError&&page!=Title)txt(31,695,17,"存檔失敗，請檢查資料夾寫入權限或存檔格式。",light);
        windowControl();
        if(page==Fight)Fighters::damageFrame(b.pl);
    }

    // Walk frames 1 and 5 are the two foot contacts. Compare path distances
    // across a simulation tick, including the tick that clears a completed path.
    template<class Emit>void advanceCombat(float dt,Emit emit){
        if(b.fx.reachesImpact(dt)){
            Audio::Cue cue=Audio::Hit;
            switch(b.fx.result){
                case StrikeResult::Blocked:cue=Audio::Blocked;break;
                case StrikeResult::Partial:cue=Audio::Partial;break;
                case StrikeResult::Miss:cue=Audio::Miss;break;
                case StrikeResult::Hit:break;
            }
            emit(cue,sound,1.f,0.f);
        }
        const bool player=!b.walking.nodes.empty();
        const int enemy=b.movingFoe.index;
        const float from=player?b.walked:b.movingFoe.travelled,stop=b.movingFoe.stop;
        b.update(dt);
        if(!player&&enemy<0)return;
        const float to=player?b.walked:b.movingFoe.active()?b.movingFoe.travelled:stop;
        constexpr float stride=4*Pose::frameDistance;
        if(to<=from||(from>0&&int(from/stride)==int(to/stride)))return;
        float pitch=int(to/stride)%2?.94f:1.04f;
        if(player)emit(Audio::Step,sound,pitch,0.f);
        else{
            auto& foe=b.foes[enemy];
            V d=foe.p-b.pl.p;
            float attenuation=clamp(1.f-d.norm()/1100.f,.22f,1.f);
            bool seen=b.seen(foe);
            int volume=int(roundf(sound*attenuation*(seen?1.f:.56f)));
            float pan=seen?clamp(d.x/660.f,-.65f,.65f):0.f;
            emit(Audio::EnemyStep,volume,pitch,pan);
        }
    }
    void update(float dt){
        clock+=dt;slide();audio.volume(music);
        if(page==Route)pan();
        if(page==Fight){
            bool pending=b.busy();
            advanceCombat(dt,[&](Audio::Cue c,int volume,float pitch,float pan){
                audio.cue(c,volume,pitch,pan);
            });
            noteDiscoveries();
            if(pending&&!b.busy())save();
            if((b.won||b.dead)&&!b.finishingAnimation()){
                if(b.won){b.score+=b.bossStage?500:100;b.payout();}
                menu=hand=0;dragHand=aim=false;tip.clear();
                if(b.dead)page=Defeat;
                else if(b.bossStage){
                    page=Victory;b.growth.commit(b.pl);b.mirror=b.pl.successor(b.bag);
                    if(persistent){try{b.mirror.write();}catch(...){saveError=true;}}
                }
                else{page=Loot;groundPage=0;b.loot();}
                audio.cue(b.dead?Audio::Defeat:Audio::Clear,sound);save();
            }
        }
        if(drag>=0){
            if(spinning)moving.angle=fmodf(moving.angle+dt*2.25f,2*pi);
            moving.p=mouse-grab.rotate(moving.angle);
        }
    }
    void clickFight(int key){
        if(lockedInput())return;
        if(key==2){
            hand=menu=0;aim=dragHand=false;mode=Strike;
            for(int h:{Left,Right})if(combatHand(h).has(mouse))menu=h;
            return;
        }
        if(menu){
            int h=menu;auto& w=b.bag.weapon(h);
            if(menuBtn(0).has(mouse))b.guard(h);
            else if(menuBtn(1).has(mouse))hand=h,aim=true,mode=Strike;
            else if(w.thi&&menuBtn(2).has(mouse))hand=h,aim=true,mode=Toss;
            else if(w.has("蓄力")&&menuBtn(2).has(mouse))hand=h,aim=true,mode=Charge;
            menu=0;return;
        }
        if(backpack.has(mouse)||finish.has(mouse)){
            hand=0;aim=dragHand=false;mode=Strike;
            if(backpack.has(mouse)){page=Inventory;tip.clear();}
            else b.endTurn();
            return;
        }
        for(int h:{Left,Right})if(combatHand(h).has(mouse)){hand=h;dragHand=true;mode=Strike;aim=false;return;}
        if(aim){
            b.attack(hand,enemyAt(mouse),mode);hand=0;mode=Strike;aim=false;return;
        }
        if(arena.has(mouse)&&enemyAt(mouse)<0)b.beginMove(mouse);
    }
    void down(int key){
        auto before=page;int a=b.pl.attacks;
        if(key==1&&page!=Title&&page!=ResetPrompt&&(homeBtn.has(mouse)||(page==Route&&mapHome.has(mouse)))){
            if(page==Grant)closeGrant(false);
            selling=false;
            sync();page=Title;slider=drag=-1;panning=spinning=aim=dragHand=false;hand=menu=0;mode=Strike;
            audio.cue(navigationCue(before,page),sound);
            save();return;
        }
        if(page<=Starter){tip.clear();if(key==1)frontClick();}
        else playDown(key);
        if(before!=Fight||(b.pl.attacks==a&&b.walking.nodes.empty()))
            audio.cue(navigationCue(before,page),sound);
        // A mouse release during a fade is deliberately ignored.
        if(sceneFor(before)!=sceneFor(page))save();else sync();
    }
    void playDown(int key){
        if(key!=1&&key!=2)return;
        tip.clear();
        if(page==Fight){clickFight(key);return;}
        if(page==Route){if(key==1)routeClick();return;}
        if(page==Shop){if(key==1){groundPage=0;storeClick();}return;}
        if(page==Service){if(key==1)serviceClick();return;}
        if(page==Inventory||page==Loot||page==Purchase||page==Grant){
            auto& pack=visiblePack();
            int idx=atItem(mouse);
            if(key==2){
                if(drag>=0)spinning=true;
                else if(idx>=0&&pack.items[idx].slot==Bag){
                    Item test=pack.items[idx];test.flip=!test.flip;
                    if(pack.fits(test,idx))pack.items[idx]=test;
                    else tip="翻轉後空間不足。";
                }
                return;
            }
            if(page==Grant){
                if(Box{716,638,252,56}.has(mouse)){closeGrant(false);return;}
                if(nextBtn.has(mouse)){closeGrant(true);return;}
            }
            if(page==Purchase&&Box{716,638,252,56}.has(mouse)){
                market.cancel(b);page=Shop;return;
            }
            if(nextBtn.has(mouse)){
                if(page==Loot){b.keepPacked();toRoute();}
                else if(page==Purchase){
                    if(market.pay(b)){page=Shop;tip="交易完成，武器已放入背包。";}
                    else tip="請先放入全部金框物品並確認金幣足夠。";
                }else page=Fight;
                return;
            }
            if((page==Loot||page==Purchase)&&backBtn.has(mouse)&&ground().size()>6){
                groundPage=(groundPage+1)%((ground().size()+5)/6);return;
            }
            if(idx>=0){
                drag=idx;moving=pack.items[idx];spinning=false;
                grab=moving.slot==Bag?(mouse-moving.p).rotate(-moving.angle):V{};
                moving.p=mouse-grab.rotate(moving.angle);
            }
            return;
        }
        if(key!=1)return;
        if(nextBtn.has(mouse))page=Title;
    }
    void drop(){
        auto& pack=visiblePack();int i=drag;drag=-1;spinning=false;
        moving.p=mouse-grab.rotate(moving.angle);
        int old=pack.items[i].slot;
        if(page==Loot||page==Purchase||page==Grant){
            if(pack.area.has(mouse)){
                if(pack.fits(moving,i)){moving.slot=Bag;pack.items[i]=moving;}
                else tip="物品重疊或超出背包邊界。";
            }else if(page==Grant){
                if(i==int(pack.items.size())-1)pack.items[i].slot=Ground;
            }else if(mouse.x<pack.area.x||mouse.x>pack.area.x+pack.area.w)pack.items[i].slot=Ground;
            return;
        }
        if(trash.has(mouse)){
            if(old!=Bag)b.pl.cancel(old);
            pack.items[i].slot=Lost;tip="已丟棄物品。";return;
        }
        if(b.bag.area.has(mouse)){
            if(!pack.fits(moving,i)){tip="物品重疊或超出背包邊界。";return;}
            if(old!=Bag){
                if(!b.spend(1,2)){tip=b.log;return;}
                b.pl.cancel(old);
            }
            moving.slot=Bag;pack.items[i]=moving;return;
        }
        for(int h:{Left,Right})if(handBox(h).has(mouse)){
            auto before=pack.items;const Weapon& w=cat[moving.id];
            int affected=old|(w.two()?Both:h);
            if(pack.weapon(h).two())affected=Both;
            if(old&h)return;
            if(!pack.equip(i,h)){tip="空間不足，請先整理背包。";return;}
            if(!b.spend(old==Bag&&w.has("靈巧")?0:1,2)){pack.items=before;tip=b.log;return;}
            b.pl.cancel(affected);
            tip="已裝備 "+w.name+"。";return;
        }
    }
    void up(int key){
        if(key==1&&slider>=0){slide();if(slider==1)audio.cue(Audio::Chime,sound);slider=-1;}
        playUp(key);
        save();
    }
    void playUp(int key){
        if(key==2){spinning=false;return;}
        if(key!=1)return;
        if(!Box{0,0,1280,720}.has(mouse)){drag=-1;hand=0;spinning=panning=aim=dragHand=false;return;}
        if(panning){pan();panning=false;return;}
        if(page==Fight&&dragHand){
            dragHand=false;
            if(combatHand(hand).has(mouse)){aim=true;return;}
            b.attack(hand,enemyAt(mouse),mode);hand=0;mode=Strike;
        }else if(drag>=0)drop();
    }
};
} // namespace wo
