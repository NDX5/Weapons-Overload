#include "game.hpp"
#include "mp3.hpp"
namespace fs=std::filesystem;
using namespace wo;
static bool capture(Game& game){
    auto snap=[&](string file){
        game.draw();
        if(!al_save_bitmap(("build/"+file+".png").c_str(),al_get_target_bitmap()))throw std::runtime_error("Cannot save capture");
    };
    auto click=[&](V v){game.mouse=v;game.down(1);game.up(1);};
    snap("MenuHome");
    click(game.mainBtn(1).center());snap("Locked");click(game.backBtn.center());
    click(game.mainBtn(2).center());snap("Rules");game.wheel(-7);snap("Scroll");click(game.backBtn.center());
    click(game.mainBtn(3).center());snap("Settings");
    click({279,418});if(!game.b.dev)return false;
    click({279,418});click(game.restart.center());snap("Reset");click({440,442});click(game.backBtn.center());
    click(game.mainBtn(0).center());snap("Affinity");
    click(game.nextBtn.center());snap("Heroes");
    game.wheel(-1);game.wheel(-1);game.wheel(-1);snap("Merchant");
    game.role=Hero;
    click(game.nextBtn.center());snap("StartChoices");
    click(game.slot(0).center());click(game.slot(2).center());
    click(game.nextBtn.center());
    if(!game.classLocked||int(game.b.bag.items.size())!=offerCount(game.choices[0])+offerCount(game.choices[2]))return false;
    click(game.homeBtn.center());snap("Continue");click(game.mainBtn(1).center());snap("Codex");
    auto known=game.b.found;int knownCount=game.revealedCount();
    click(game.backBtn.center());click(game.mainBtn(3).center());click({279,418});
    click(game.backBtn.center());click(game.mainBtn(1).center());
    if(game.revealedCount()!=weaponCount)return false;
    for(int id=1;id<=weaponCount;++id)if(!game.revealed(id))return false;
    click(game.tile(13).center());snap("Flesh");
    game.wheel(-1);click(game.tile(8).center());snap("Armor");
    click(game.tile(11).center());if(game.focus!=36)return false;
    snap("NewWeapons");
    click(game.bookNext.center());click(game.tile(25).center());
    if(game.focus!=75)return false;
    snap("ArsenalTwo");
    game.wheel(-1);click(game.tile(25).center());click(game.bookNext.center());
    if(game.focus!=100)return false;
    snap("ArsenalFour");
    click(game.bookPrev.center());if(game.focus!=51)return false;
    game.wheel(4);if(game.focus!=1)return false;
    click(game.backBtn.center());click(game.mainBtn(3).center());click({279,418});
    if(game.b.found!=known||game.revealedCount()!=knownCount||game.b.dev)return false;
    click(game.backBtn.center());click(game.mainBtn(0).center());
    game.b.rng.seed(336);game.beginJourney({1,3,14});
    if(game.page!=Route)return false;
    auto& route=game.route;
    int first=-1,shop=-1;
    for(auto a:route.here().next)for(auto j:route.stops[a].next)
        if(route.stops[j].type==Room::Shop){first=a;shop=j;}
    if(first<0)return false;
    game.mouse=game.spot(first);snap("Overview");
    click(game.overviewBtn.center());game.mouse=game.spot(shop);snap("Map");
    click(game.mapHome.center());
    if(game.page!=Title||game.active!=Route)return false;
    click(game.mainBtn(0).center());
    if(game.page!=Route||game.overview||route.current()!=0)return false;
    click(game.spot(shop));if(game.page!=Route||route.current()!=0)return false;
    click(game.spot(first));snap("Battle");
    if(game.page!=Fight||game.b.stage!=route.here().terrain)return false;
    // Use the first arena for deterministic occlusion tests, regardless of the map seed.
    game.mouse={0,0};game.b.start(17);snap("Dark");game.b.start(11);snap("Cold");game.b.start(14);snap("Hot");
    game.b.start(0);game.b.pl.status={2,1,2};snap("Effects");
    game.b.pl.status={};game.mouse=game.finish.center();snap("Rest");
    click(game.backpack.center());snap("Bag");
    auto& bag=game.b.bag;
    if(game.page!=Inventory||bag.hand(Left)>=0)return false;
    game.mouse=bag.items[1].p;game.down(1);
    game.mouse=game.handBox(Right).center();game.up(1);
    if(bag.weapon(Right).id!=3||game.b.pl.ap!=2)return false;
    snap("Equip");click(game.nextBtn.center());
    auto prev=game.b.foes.front();
    auto& enemy=game.b.foes.front();
    enemy.p={222,214};enemy.weapon=8;enemy.plan={Hit,Block};enemy.armored=true;
    auto prev2=game.b.foes[1];
    game.b.foes[1].p={164,439};game.b.foes[1].armored=false;game.b.foes[1].plan={Chase,Hit};
    game.mouse=enemy.p;
    snap("EnemyRange");
    enemy.status.slow=2;snap("Slowed");enemy.status.slow=0;
    // Compare with the same floor without hover so the range can be translucent.
    auto samples=[](){
        array<int,4> values{};int i=0;
        for(auto pt:array<V,4>{{{222,300},{186,218},{306,280},{317,170}}}){
            unsigned char r,g,b;
            al_unmap_rgb(al_get_pixel(al_get_target_bitmap(),pt.x,pt.y),&r,&g,&b);
            values[i++]=(r<<16)|(g<<8)|b;
        }
        return values;
    };
    auto band=samples();
    game.mouse={0,0};game.draw();
    auto floor=samples();
    // Within the band, in the inner dead zone, behind a wall and outside player vision.
    if((band[0]>>16)<=(floor[0]>>16))return false;
    for(int i=1;i<=3;++i)if(band[i]!=floor[i])return false;
    enemy.p={192,319};enemy.weapon=3;enemy.plan={Hit,Block};
    game.mouse=game.combatHand(Right).center();game.down(1);game.mouse={192,319};
    snap("Target");game.down(2);game.up(2);game.up(1);
    game.b.foes.front()=prev;
    game.b.foes[1]=prev2;
    game.mouse=game.combatHand(Right).center();game.down(2);game.up(2);snap("Menu");
    click(game.menuBtn(0).center());
    click(game.backpack.center());
    game.mouse=bag.items[0].p;game.down(1);game.mouse=game.handBox(Right).center();game.up(1);
    if(game.b.pl.locked(Right)||bag.weapon(Right).id!=1||game.b.pl.ap!=1)return false;
    click(game.nextBtn.center());
    for(auto& e:game.b.foes)e.hp=0;
    game.b.check();game.update(.1f);snap("Loot");
    click(game.nextBtn.center());
    if(game.page!=Route||game.b.pl.gold!=45||bag.hand(Right)!=-1)return false;
    game.mouse=game.spot(shop);snap("Route");click(game.mouse);
    if(game.page!=Shop)return false;
    game.b.pl.gold=100;
    game.mouse=game.offer(0).center();snap("Shop");
    int id=game.market.stock[0],price=game.cat[id].price;
    click(game.buyButton(0).center());snap("Purchase");
    if(game.page!=Purchase)return false;
    click(game.nextBtn.center());if(game.page!=Purchase)return false;
    click({825,661});if(game.page!=Shop||game.b.pl.gold!=100)return false;
    click(game.buyButton(0).center());
    game.mouse=game.groundBtn(0).center();game.down(1);
    game.mouse=startingPosition(3);game.up(1);
    if(!game.market.packed(game.b))return false;
    click(game.nextBtn.center());
    if(game.page!=Shop||game.b.pl.gold!=100-price||!game.market.sold[0])return false;
    game.b.pl.gold=45;
    click(game.expandBtn.center());
    if(game.b.pl.gold!=0||game.b.pl.bagLevel!=1||bag.area.w!=344)return false;
    snap("ExpandedShop");click(game.expandBtn.center());
    if(game.b.pl.bagLevel!=1||game.b.pl.gold!=0)return false;
    game.b.pl.gold=285;
    for(int i=0;i<3;++i)click(game.expandBtn.center());
    if(game.b.pl.bagLevel!=4||game.b.pl.gold!=0||bag.area.w!=416)return false;
    snap("FullShop");
    click(game.leaveBtn.center());
    if(game.page!=Route||route.current()!=shop)return false;
    for(Room t:{Room::Forge,Room::Dojo,Room::Inn}){
        game.page=Service;
        int k=0;
        while(k<int(route.stops.size())&&route.stops[k].type!=t)++k;
        if(k==int(route.stops.size()))return false;
        route.trail.push_back(k);game.b.pl.hp=41;game.b.bag.items[0].life=1;
        game.visit.enter(t,game.b.pl);
        if(t==Room::Forge){
            snap("Forge");click(game.forgeButton(0).center());
            if(!game.visit.used||game.b.bag.items[0].life!=game.cat[game.b.bag.items[0].id].life)return false;
            snap("ForgeRepair");
        }else if(t==Room::Dojo){
            snap("Dojo");int before=game.b.pl.skill[Left];
            click(game.training(Left).center());click(game.training(Left).center());
            if(game.b.pl.skill[Left]!=before+8)return false;
            snap("Trained");
        }else{
            snap("Inn");if(game.b.pl.hp!=91||game.b.pl.maxhp!=100)return false;
            game.b.pl.hp=game.b.pl.maxhp;game.visit.enter(t,game.b.pl);
            if(game.b.pl.maxhp!=108||game.b.pl.hp!=108)return false;
            snap("InnGrowth");
        }
        click(game.leaveBtn.center());route.trail.pop_back();
    }
    game.setDeveloper(true);game.beginJourney({1,3});
    auto winAt=[&](int i){
        click(game.spot(i));if(game.page!=Fight||route.current()!=i)return false;
        for(auto& e:game.b.foes)e.hp=0;
        game.b.check();game.update(.1f);if(game.page!=Loot)return false;
        click(game.nextBtn.center());return game.page==Route;
    };
    int column7=0;
    while(column7<int(route.stops.size())&&route.stops[column7].depth!=7)++column7;
    if(column7+1>=int(route.stops.size())||!winAt(column7)||!winAt(column7+1)||!winAt(1))return false;
    game.mouse=game.spot(int(route.stops.size())-1);snap("FreeMap");
    game.setDeveloper(false);
    if(route.current()!=column7+1)return false;
    game.mouse=game.spot(route.current());snap("ResumeMap");
    // Exercise complete routes through real mouse handlers, with synthetic
    // battle wins. Stop before killing the boss to avoid writing mirror.dat.
    for(int pass=0;pass<12;pass++){
        game.beginJourney({1,3});
        if(pass%2)click(game.overviewBtn.center());
        for(int depth=1;depth<=Expedition::last;depth++){
            if(game.page!=Route)return false;
            auto& links=route.here().next;
            int dest=links[(depth+pass)%links.size()];
            V point=game.spot(dest);
            if(!game.mapBounds.has(point))return false;
            click(point);
            if(route.current()!=dest||route.here().depth!=depth)return false;
            if(depth==Expedition::last){
                if(game.page!=Fight||!game.b.bossStage||game.b.foes.size()!=1)return false;
                break;
            }
            if(game.page==Fight){
                for(auto& enemy:game.b.foes)enemy.hp=0;
                game.b.check();game.update(.02f);
                if(game.page!=Loot)return false;
                click(game.nextBtn.center());
            }else if(game.page==Shop||game.page==Service)click(game.leaveBtn.center());
            else return false;
        }
    }
    for(auto v:{Viewport(960,620),Viewport(1280,720),Viewport(1920,1080),Viewport(2560,1080),Viewport(1024,768)}){
        for(V p:{game.screenToggle.center(),game.nextBtn.center(),game.spot(route.current()),V{0,0}}){
            if(dist(v.logical(v.dx+v.scale*p.x,v.dy+v.scale*p.y),p)>.01f)return false;
        }
    }
    return true;
}
int main(int argc,char** argv){
    try{
        bool test=argc>1&&string(argv[1])=="--capture";
        if(!al_init()||!al_init_primitives_addon()||!al_init_image_addon()||!al_init_font_addon()||!al_init_ttf_addon())
            throw std::runtime_error("Allegro initialization failed");
        auto resourcePath=al_get_standard_path(ALLEGRO_RESOURCES_PATH);
        fs::path dir=resourcePath?fs::u8path(al_path_cstr(resourcePath,'/')):fs::absolute(argv[0]).parent_path();
        if(resourcePath)al_destroy_path(resourcePath);
        for(int i=0;i<3&&!fs::exists(dir/"assets/weapons.tsv");i++)dir=dir.parent_path();
        if(fs::exists(dir/"assets/weapons.tsv"))fs::current_path(dir);
        if(test){
            fs::create_directories("build");
            al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
            auto screen=al_create_bitmap(1280,720);
            al_set_target_bitmap(screen);
            Game g;g.b.rng.seed(336);bool ok=capture(g);
            al_destroy_bitmap(screen);
            std::cout<<(ok?"UI integration OK":"UI integration FAILED")<<std::endl;return ok?0:1;
        }
        al_set_new_display_flags(ALLEGRO_WINDOWED|ALLEGRO_RESIZABLE);
        auto display=al_create_display(1280,720);
        if(!display||!al_install_mouse())throw std::runtime_error("Display or mouse unavailable");
        al_set_window_title(display,"Weapons Overload");
        {
            Game game;
            bool trial=argc>1&&(string(argv[1])=="--audio-test"||string(argv[1])=="--display-test"||string(argv[1])=="--smoke");
            if(!trial)game.loadProfile();
            if(!trial||string(argv[1])=="--audio-test"){
                Mp3Reader decoder;
                bool available=game.audio.init(trial?0:game.music,decoder);
                if(trial){std::cout<<"Audio mixer "<<available<<std::endl;return available?0:8;}
            }
            auto screen=al_create_bitmap(1280,720);
            if(!screen)throw std::runtime_error("Cannot create the game canvas");
            SceneFade fade;
            al_set_target_bitmap(screen);game.draw();al_set_target_backbuffer(display);
            auto viewport=[&](){return Viewport(al_get_display_width(display),al_get_display_height(display));};
            auto toggle=[&](){
                if(!al_set_display_flag(display,ALLEGRO_FULLSCREEN_WINDOW,!game.fullscreen))return false;
                game.fullscreen=(al_get_display_flags(display)&ALLEGRO_FULLSCREEN_WINDOW)!=0;
                return true;
            };
            al_set_display_icon(display,game.art[18]);
            auto timer=al_create_timer(1./60);auto queue=al_create_event_queue();
            al_register_event_source(queue,al_get_timer_event_source(timer));
            al_register_event_source(queue,al_get_mouse_event_source());
            al_register_event_source(queue,al_get_display_event_source(display));
            al_start_timer(timer);
            bool redraw=true;
            int frames=0;
            bool smoke=argc>1&&string(argv[1])=="--smoke";
            bool displayTest=argc>1&&string(argv[1])=="--display-test";
            while(!game.quitRequested){
                ALLEGRO_EVENT ev;al_wait_for_event(queue,&ev);
                if(ev.type==ALLEGRO_EVENT_DISPLAY_CLOSE)break;
                if(ev.type==ALLEGRO_EVENT_DISPLAY_RESIZE){
                    al_acknowledge_resize(display);
                    ALLEGRO_MOUSE_STATE mouseState;al_get_mouse_state(&mouseState);
                    game.mouse=viewport().logical(mouseState.x,mouseState.y);
                    redraw=true;
                }
                if(ev.type==ALLEGRO_EVENT_TIMER){
                    if(fade.busy())fade.tick(1.f/60,game.audio);
                    else game.update(1.f/60);
                    redraw=true;
                }
                if(ev.type==ALLEGRO_EVENT_MOUSE_BUTTON_DOWN||ev.type==ALLEGRO_EVENT_MOUSE_BUTTON_UP||ev.type==ALLEGRO_EVENT_MOUSE_AXES){
                    game.mouse=viewport().logical(ev.mouse.x,ev.mouse.y);
                    if(!fade.busy()){
                        if(ev.type==ALLEGRO_EVENT_MOUSE_AXES&&ev.mouse.dz)game.wheel(ev.mouse.dz);
                        if(ev.type==ALLEGRO_EVENT_MOUSE_BUTTON_DOWN){
                            if(ev.mouse.button==1&&game.screenToggle.has(game.mouse))toggle();
                            else if(Box{0,0,1280,720}.has(game.mouse))game.down(ev.mouse.button);
                        }
                        if(ev.type==ALLEGRO_EVENT_MOUSE_BUTTON_UP)game.up(ev.mouse.button);
                    }
                }
                if(ev.type==ALLEGRO_EVENT_DISPLAY_SWITCH_OUT){
                    game.drag=-1;game.slider=-1;game.spinning=game.dragHand=game.aim=game.panning=false;game.hand=game.menu=0;
                }
                fade.observe(game);
                if(redraw&&al_is_event_queue_empty(queue)){
                    if(!fade.outgoing()){
                        al_set_target_bitmap(screen);
                        game.draw();
                        al_set_target_backbuffer(display);
                    }
                    fade.present(screen,viewport());
                    al_flip_display();fade.presented(game.audio);redraw=false;++frames;
                    if(smoke&&frames>=4){
                        game.mouse=game.mainBtn(4).center();game.down(1);
                        if(!game.quitRequested)return 9;
                    }
                    if(displayTest){
                        if(frames==3&&!al_resize_display(display,960,620))return 5;
                        if(frames==12&&(!toggle()||!game.fullscreen))return 6;
                        if(frames==26&&(!toggle()||game.fullscreen))return 7;
                        if(frames>=39)break;
                    }
                }
            }
            if(!trial)game.save();
            al_destroy_timer(timer);al_destroy_event_queue(queue);al_destroy_bitmap(screen);
        }
        al_destroy_display(display);return 0;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<std::endl;std::ofstream("startup-error.txt")<<e.what()<<std::endl;return 1;
    }
}

