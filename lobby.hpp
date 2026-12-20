#pragma once
#include "journal.hpp"
#include "manual.hpp"
#include "scenes.hpp"
#include "wordmark.hpp"
namespace wo {
struct Lobby:Journal{
    Audio audio;
    // Packing from the codex is a draft. Only confirmation changes a saved bag.
    Pack draft{cat};
    static constexpr Box grantBtn{990,636,258,55};
    bool beforeRun()const{return active==Title||active==Starter;}
    void openGrant(){
        if(!b.dev||page!=Codex)return;
        if(beforeRun()){
            Player owner;owner.choose(b.chosen,b.shell);b.growth.apply(owner);
            draft.area=owner.packSize(owner.bagLevel);draft.items=nextGear;
        }else{
            draft.area=b.bag.area;
            draft.items=active==Purchase?market.original:b.bag.items;
        }
        draft.items.push_back({focus,cat[focus].life,{},0,false,Ground});
        page=Grant;tip.clear();
    }
    bool grantFits()const{
        if(!b.dev||page!=Grant||draft.items.empty())return false;
        int index=int(draft.items.size())-1;
        auto& item=draft.items[index];
        return item.slot==Bag&&draft.fits(item,index);
    }
    void closeGrant(bool confirm){
        if(confirm&&!grantFits()){tip="請先將新武器放進背包。";return;}
        if(confirm){
            int id=draft.items.back().id;
            if(beforeRun())nextGear=std::move(draft.items);
            else if(active==Purchase){
                // Commit to the pre-purchase bag so cancelling the sale cannot
                // undo a grant. Preserve any sale parts that still fit.
                auto& live=b.bag;
                vector<Item> order(live.items.begin()+market.original.size(),live.items.end());
                market.original=std::move(draft.items);live.items=market.original;
                for(auto part:order){
                    if(part.slot==Bag&&!live.fits(part))part.slot=Ground;
                    live.items.push_back(part);
                }
            }else b.bag.items=std::move(draft.items);
            b.record(id);tip=cat[id].name+(beforeRun()?" 已放入下輪背包":" 已放入背包");
        }else tip.clear();
        draft.items.clear();page=Codex;
    }
    bool quitRequested=false;
    bool revealed(int id)const{return b.dev||b.found[id];}
    int revealedCount()const{
        return b.dev?weaponCount:int(std::count(b.found.begin()+1,b.found.end(),true));
    }
    ALLEGRO_BITMAP* portraits=nullptr;
    int role=Hero,slider=-1,focus=1,bookPage=0;
    static constexpr int bookPages=(weaponCount+24)/25;
    void turnBook(int delta){
        int next=clamp(bookPage+delta,0,bookPages-1);
        if(next!=bookPage){bookPage=next;focus=1+25*bookPage;}
    }
    float scroll=0,scrollMax=0;
    const vector<Entry> rules=guide();
    vector<float> chapters;
    static constexpr Box nextBtn{1000,638,248,56},backBtn{32,640,172,52};
    static constexpr Box homeBtn{14,8,222,59},restart{814,496,210,54};
    static constexpr Box leftScroll{36,258,58,75},rightScroll{1186,258,58,75};
    static constexpr Box bookPrev{357,636,86,54},bookNext{518,636,86,54};
    Box tile(int id)const{return {32.f+((id-1)%5)*107,102.f+(((id-1)%25)/5)*103,99,95};}
    Box mainBtn(int n)const{return {114,317.f+63*n,354,53};}
    Box affinity(bool shell)const{return {shell?663.f:195.f,184,422,328};}
    Box slot(int k)const{return {32.f+308*k,170,292,355};}
    Box railBox(int k)const{return {512,202.f+92*k,411,44};}
    Box portraitBox(int offset)const{
        float h=offset==0?312:abs(offset)==1?260:227;
        float w=roundf(h*2/3);
        return {640+offset*210.f-w/2,298-h/2,w,h};
    }
    Lobby(){
        portraits=al_load_bitmap("assets/portraits.png");
        if(!portraits)throw std::runtime_error("Missing portraits");
    }
    ~Lobby(){al_destroy_bitmap(portraits);}
    bool picked(int id)const{return std::find(picks.begin(),picks.end(),id)!=picks.end();}
    void portrait(int id,Box dest,int strength=255){
        float w=al_get_bitmap_width(portraits)/3.f,h=al_get_bitmap_height(portraits)/3.f;
        al_draw_tinted_scaled_bitmap(portraits,al_map_rgb(strength,strength,strength),
            w*(id%3)+3,h*(id/3)+2,w-6,h-5,dest.x,dest.y,dest.w,dest.h,0);
    }
    void silhouette(int id,V center,float size){
        auto bmp=art[id];float w=al_get_bitmap_width(bmp),h=al_get_bitmap_height(bmp),s=size/max(w,h);
        al_draw_tinted_scaled_bitmap(bmp,color(0),0,0,w,h,center.x-w*s/2,center.y-h*s/2,w*s,h*s,0);
    }
    void titleScreen(){
        al_clear_to_color(color(ink));
        scenery({0,0,1280,720},1,255);
        for(int i=0;i<70;i++){
            float s=clock*(9+i%13);
            float x=fmodf(597+153.f*i+sinf(i+clock*.45f)*30,1280);
            float y=723-fmodf(111.f*i+s,725);
            fill({x,y,i%3?2.f:3.f,2},i%4?0x872731:0xe8604c);
        }
        fill({0,0,1280,3},ruby);
        line({80,83},{80,622},0x843a42);diamond({80,82},5,red);diamond({80,624},5,red);
        pixelTitle();
        txt(114,274,22,"武 器 過 載",steel);
        array<string,5> commands={active==Title?"開始遊戲":"繼續遊戲","武器百科","詳細規則","設定","離開遊戲"};
        for(int i=0;i<int(commands.size());i++){
            Box r=mainBtn(i);bool hot=r.has(mouse);
            fill(r,i==0?(hot?0xe43442:ruby):hot?0x45202a:0x1b161c);
            frame(r,hot?white:i?0x623641:red);
            if(hot)corners(r,white);
            diamond({r.x+31,r.y+28},hot?8:5,i==0||hot?white:red);
            txt(r.x+58,r.y+11,27,commands[i]);end(r.x+r.w-20,r.y+9,30,"›",white);
        }
        if(classLocked){
            portrait(b.chosen,{1073,471,120,180});
            frame({1073,471,120,180},0x9e6a62);
            if(b.growth.wins)end(1054,542,21,"已通關 "+to_string(b.growth.wins)+" 次",goldInk);
            end(1054,579,28,roster[b.chosen].name);
            end(1054,617,21,b.shell?"甲殼":"血肉",b.shell?shellInk:light);
        }
        txt(113,643,19,saveError?"存檔讀寫失敗，未覆蓋原有檔案。":active!=Title?"進度已保存   /   點選繼續遊戲返回遠征":classLocked?"已綁定角色   /   開始新的遠征":"首次遠征   /   選擇屬性與角色",saveError?red:steel);
        if(b.dev)txt(114,674,19,"開發者模式已開啟",goldInk);
    }
    void chooseAffinity(){
        head("選擇屬性","01    /    03");
        scenery({0,74,1280,527},1,152);
        mid(640,109,28,"屬性會影響敵方武器對你的傷害");
        for(int i:{0,1}){
            Box r=affinity(i);auto p=r.center();int tone=i?shellInk:red;
            field(r,r.has(mouse)?0x31232b:slab);
            rosette({p.x,291},83);sprite(i?15:19,{p.x,292},126);
            if(b.shell==bool(i)){frame(r,tone,2);corners(r,white,11);}
            mid(p.x,384,34,i?"甲殼":"血肉",tone);
            mid(p.x,443,19,i?"甲殼克制武器增傷，血肉克制武器減傷。":"血肉克制武器增傷，甲殼克制武器減傷。",steel);
        }
        mid(640,547,20,"屬性克制使傷害變為 1.4 倍，反向為 0.7 倍。",white);
        btn(backBtn,"返回主選單");btn(nextBtn,"選擇角色   ›",true);
    }
    void selectRole(){
        head("選擇角色",string(b.shell?"甲殼":"血肉")+"     /     02    /    03");
        scenery({0,74,1280,417},.7,106);
        for(int j=-2;j<=2;++j){
            int id=(role+j+RoleCount)%RoleCount;
            Box r=portraitBox(j);
            portrait(id,r,j==0?255:r.has(mouse)?230:abs(j)==1?160:97);
            frame(r.pad(2),j==0?white:r.has(mouse)?red:0x5b5459,2);
            mid(r.center().x,r.y-40,j?23:27,roster[id].name,j?dust:white);
            if(!j){corners(r.pad(9),red,15);diamond({640,r.y-51},5,red);}
        }
        btn(leftScroll,"‹",false,39);btn(rightScroll,"›",false,39);
        const auto& a=roster[role];mid(640,499,23,a.summary,white);
        string labels[]={"生命","體力","生命復原","體力復原","力氣","移速","左手","右手","行動點"};
        int vals[]={a.hp,a.energy,a.heal,a.regen,a.power,a.move,a.left,a.right,a.ap};
        const auto& hero=roster[Hero];
        int base[]={hero.hp,hero.energy,hero.heal,hero.regen,hero.power,hero.move,hero.left,hero.right,hero.ap};
        for(int i=0;i<9;i++){
            float x=117+130*i;
            mid(x,545,18,labels[i],dust);
            mid(x,571,26,to_string(vals[i]),vals[i]==base[i]?white:vals[i]>base[i]?goldInk:light,1);
        }
        btn(backBtn,"‹   選擇屬性");btn(nextBtn,"確認角色   ›",true);
        mid(600,651,19,"確認後跨局保留，只有「設定 → 重新開始」能更換角色。",light);
    }
    void starter(){
        head("初始武器",roster[b.chosen].name+"    /    "+(b.shell?"甲殼":"血肉")+"    /    03");
        scenery({0,74,1280,537},1,158);
        txt(35,107,25,"從四件武器中選擇兩件");
        if(b.growth.wins)end(1247,111,19,growthSummary(),goldInk);
        else end(1247,111,19,"起始武器與已開放的弓弩中，隨機提供四件。",dust);
        int detail=-1;
        for(int k=0;k<4;k++){
            Box r=slot(k);int id=choices[k];const auto& w=cat[id];bool pick=picked(id);
            if(r.has(mouse))detail=id;
            field(r,pick?0x361923:r.has(mouse)?0x29232e:slab);
            if(pick){frame(r,red,2);corners(r,light);}
            float x=r.center().x;
            rosette({x,274},86);sprite(id,{x,276},132);
            mid(x,367,25,w.name,w.color());end(r.x+r.w-12,r.y+42,16,w.rank(),w.color());
            if(isBow(id)){
                fill({r.x+2,r.y+2,r.w-4,34},0x352329);
                mid(x,r.y+7,18,"附贈 1 支緋羽箭",goldInk);
            }
            mid(x,406,18,"傷害 "+to_string(w.dmg)+"   格擋 "+to_string(w.guard)+"   耐久 "+to_string(w.life),steel);
            mid(x,434,18,"射程 "+to_string(w.lo)+"–"+to_string(w.hi)+"   難度 "+to_string(w.diff)+"   體力 "+to_string(w.cost),steel);
            mid(x,479,20,pick?"◆   已選取":w.tags=="－"?"一般武器":w.tags,pick?light:goldInk);
        }
        txt(35,550,20,detail>=0?cat[detail].desc:"點擊武器選取，再點一次可取消。弓弩附贈 1 支緋羽箭。",steel);
        txt(35,647,24,"已選擇   "+to_string(picks.size())+" / 2");txt(252,652,19,tip,dust);
        btn(nextBtn,"開始遠征   ›",true,22,picks.size()==2);
    }
    void settings(){
        head("設定","聲音與遊戲");
        scenery({0,74,1280,532},1,131);field({221,122,838,465});
        for(int i:{0,1}){
            Box r=railBox(i);int value=i?sound:music;
            txt(264,r.y+6,23,i?"遊戲音效":"背景音樂");
            meter(r.x,r.y+19,r.w,6,value/100.f,red);
            diamond({r.x+r.w*value/100,r.y+22},10,white);
            end(1015,r.y+7,22,to_string(value)+"%",white,1);
        }
        line({255,379},{1025,379},rail);
        frame({266,407,28,28},b.dev?red:steel,2);
        if(b.dev)diamond({280,421},10,red);
        txt(312,406,23,"開發者模式",b.dev?light:white);
        txt(525,398,19,"生命、體力、熟練度與行動點無限，解鎖全部武器百科",dust);
        txt(525,430,19,"可自由選關，含首領。關閉後從最右欄最後玩的一關接續。",b.dev?goldInk:dust);
        txt(264,507,19,"重置角色成長、通關次數、遠征、百科、鏡像與設定。",dust);
        btn(restart,"重新開始",false);
        btn(backBtn,"返回主選單");
        if(page==ResetPrompt){
            al_draw_filled_rectangle(0,0,1280,720,al_map_rgba(0,0,0,205));
            field({300,202,680,314});mid(640,239,33,"確定重新開始？");
            mid(640,308,21,"將永久清除角色、成長、通關次數、遠征、百科與首領紀錄。",light);
            mid(640,345,19,"音量與開發者模式也會回到預設值。",dust);
            btn({350,414,258,60},"取消");btn({666,414,263,60},"確認清除",true);
        }
    }
    void codex(){
        int found=revealedCount();
        head("武器百科",string(b.dev?"開發者模式   /   全解鎖   ":"已發現   ")+to_string(found)+" / "+to_string(weaponCount));
        for(int k=1;k<=25&&k+25*bookPage<=weaponCount;k++){
            int id=k+25*bookPage;Box r=tile(id);bool hot=id==focus;
            fill(r,!revealed(id)?0x3a373f:hot?0x481d27:slab);frame(r,hot?red:r.has(mouse)?steel:rail);
            if(hot)corners(r,light);
            mono(r.x+5,r.y+4,14,num(id),dust);
            if(revealed(id)){sprite(id,r.center()+V{0,2},73);diamond({r.x+r.w-11,r.y+11},5,cat[id].color());}
            else silhouette(id,r.center()+V{0,2},73);
        }
        field({590,102,658,507},0x16151b);
        btn(backBtn,"返回主選單");btn(bookPrev,"‹",false,21,bookPage>0);btn(bookNext,"›",false,21,bookPage+1<bookPages);
        mid(480,651,22,to_string(bookPage+1)+"/"+to_string(bookPages),white,1);
        if(b.dev){
            btn(grantBtn,"加入背包   ›",true);
            end(964,653,18,tip.empty()?(beforeRun()?"放入下輪背包":"拖入背包後確認領取"):tip,goldInk);
        }else end(1236,655,18,"滾輪翻頁   /   點擊圖示查看詳情",dust);
        int wins=requiredWins(focus);
        if(wins)end(1220,115,18,"通關 "+to_string(wins)+" 次後出現",b.growth.wins>=wins?goldInk:dust);
        if(!revealed(focus)){
            mid(919,167,30,"尚未發現",steel);silhouette(focus,{919,354},231);
            mid(919,522,20,"在遠征中遇見這件武器，即可解鎖資料。",dust);
            return;
        }
        const Weapon& a=cat[focus];
        fill({590,102,4,72},red);
        txt(616,117,18,"武器  /  "+num(focus)+"    ·    "+a.rank(),a.color());txt(615,143,40,a.name);
        end(1220,147,22,string(a.two()?"雙手武器":"單手武器")+"    /    "+to_string(a.price)+" 金幣",goldInk);
        line({615,197},{1222,197},rail);
        texture({617,214,273,238},0x272125,12);rosette({753,333},126);
        sprite(focus,{753,333+3*sinf(clock*2)},193);
        auto stat=[&](int i,const string& label,const string& val,float frac){
            float y=214.f+i*34;
            txt(909,y,19,label,dust);end(1219,y-1,21,val,white,1);
            meter(1015,y+10,98,4,frac,i==0||i==3?red:muted);
        };
        stat(0,"傷害",to_string(a.dmg),a.dmg/70.f);stat(1,"格擋",to_string(a.guard),a.guard/50.f);
        stat(2,"體力消耗",to_string(a.cost),a.cost/35.f);
        stat(3,"攻擊距離",to_string(a.lo)+" - "+to_string(a.hi),a.hi/340.f);
        stat(4,"移動速度",to_string(a.speed)+"%",a.speed/100.f);
        stat(5,"耐久度",to_string(a.life),a.life/20.f);stat(6,"使用難度",to_string(a.diff),a.diff/155.f);
        line({615,463},{1222,463},rail);
        txt(615,477,21,a.tags=="－"?"一般武器":a.tags,light);
        if(a.thi)end(1220,478,19,"投擲距離  "+to_string(a.tlo)+" – "+to_string(a.thi),dust);
        wrap(615,514,20,590,a.desc,steel);
        if(a.hasMatchup())txt(615,571,18,a.vsArmor()?"對甲殼 ×1.4  /  對血肉 ×0.7":"對血肉 ×1.4  /  對甲殼 ×0.7",goldInk);

    }
    void manual(){
        head("詳細規則","滾輪捲動   /   點選章節");
        al_set_clipping_rectangle(340,91,886,515);
        float y=99-scroll;chapters.clear();
        for(auto& row:rules){
            if(row.term.empty()){
                chapters.push_back(y+scroll-99);
                txt(354,y,29,row.description,white);
                line({355,y+43},{1207,y+43},dim);y+=62;
            }else{
                bool multi=al_get_text_width(font(20,3),row.description.c_str())>680;
                if(y>20&&y<606){
                    txt(354,y,20,row.term,light);
                    wrap(532,y,20,680,row.description,steel);
                }
                y+=multi?75:47;
            }
        }
        al_reset_clipping_rectangle();
        scrollMax=max(0.f,y+scroll-550);
        int chapter=0;
        for(int i=0;i<int(chapters.size());++i)if(scroll+1>=chapters[i])chapter=i;
        int index=0;
        for(auto& row:rules)if(row.term.empty()){
            Box r{33,99+index*55.f,270,46};
            if(index==chapter||r.has(mouse))fill(r,index==chapter?dim:slab);
            mono(47,r.y+12,18,num(index+1),red);
            txt(91,r.y+9,21,row.description,index==chapter?white:dust);
            ++index;
        }
        fill({1236,94,4,508},rail);fill({1232,94+445*scroll/max(1.f,scrollMax),12,63},red);
        btn(backBtn,"返回主選單");line({340,620},{1242,620},rail);
        end(1238,651,20,"閱讀進度   "+to_string(int(100*scroll/max(1.f,scrollMax)))+"%",dust);
    }
    void displayFront(){
        switch(page){
            case Title:titleScreen();break;
            case Affinity:chooseAffinity();break;
            case ChooseRole:selectRole();break;
            case Starter:starter();break;
            case Codex:codex();break;
            case Rules:manual();break;
            case Settings:case ResetPrompt:settings();break;
            default:break;
        }
    }
    void slide(){
        if(slider<0)return;
        Box r=railBox(slider);
        (slider?sound:music)=clamp(int(roundf(100*(mouse.x-r.x)/r.w)),0,100);
        audio.volume(music);
    }
    void wheel(int dz){
        if(page==Rules)scroll=clamp(scroll-dz*70.f,0.f,scrollMax);
        else if(page==ChooseRole)role=(role+RoleCount+(dz<0?1:-1))%RoleCount;
        else if(page==Codex)turnBook(-dz);
        else Journey::wheel(dz);
    }
    void frontClick(){
        if(page==Title){
            if(mainBtn(0).has(mouse)){
                if(active!=Title)page=active;
                else if(classLocked)drawChoices();
                else page=Affinity;
            }else if(mainBtn(1).has(mouse)){
                page=Codex;
                focus=1;while(focus<weaponCount&&!revealed(focus))++focus;
                if(!revealed(focus))focus=1;
                bookPage=(focus-1)/25;
            }else if(mainBtn(2).has(mouse))page=Rules,scroll=0;
            else if(mainBtn(3).has(mouse))page=Settings;
            else if(mainBtn(4).has(mouse))quitRequested=true;
            return;
        }
        if(page==ResetPrompt){
            if(Box{350,414,258,60}.has(mouse))page=Settings;
            if(Box{666,414,263,60}.has(mouse)){resetProfile();role=0;}
            return;
        }
        if(backBtn.has(mouse)&&page!=Starter){page=page==ChooseRole?Affinity:Title;return;}
        if(page==Affinity){
            for(int i:{0,1})if(affinity(i).has(mouse))b.shell=i;
            if(nextBtn.has(mouse))page=ChooseRole;
        }else if(page==ChooseRole){
            for(int i=-2;i<=2;i++)if(portraitBox(i).has(mouse)){role=(role+i+9)%9;return;}
            if(leftScroll.has(mouse))role=(role+8)%9;
            if(rightScroll.has(mouse))role=(role+1)%9;
            if(nextBtn.has(mouse)){classLocked=true;b.chosen=role;drawChoices();}
        }else if(page==Starter){
            for(int k=0;k<4;k++)if(slot(k).has(mouse)){
                int id=choices[k];auto it=std::find(picks.begin(),picks.end(),id);
                if(it!=picks.end())picks.erase(it);
                else if(picks.size()<2)picks.push_back(id);
                else tip="請先取消一件已選取的武器。";
            }
            if(nextBtn.has(mouse)&&picks.size()==2){
                beginJourney(picks);groundPage=0;
            }
        }else if(page==Codex){
            for(int i=1;i<=25&&25*bookPage+i<=weaponCount;i++)if(tile(i).has(mouse))focus=25*bookPage+i;
            if(b.dev&&grantBtn.has(mouse)){openGrant();return;}
            if(bookPrev.has(mouse))turnBook(-1);
            if(bookNext.has(mouse))turnBook(1);
        }else if(page==Rules){
            for(int i=0;i<int(chapters.size());i++)
                if(Box{33,99+55.f*i,270,46}.has(mouse))scroll=min(chapters[i],scrollMax);
        }else if(page==Settings){
            if(Box{255,392,430,58}.has(mouse))setDeveloper(!b.dev);
            if(restart.has(mouse))page=ResetPrompt;
            for(int i:{0,1})if(railBox(i).pad(6).has(mouse))slider=i,slide();
        }
    }
};
} // namespace wo
