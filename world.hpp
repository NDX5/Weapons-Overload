#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <map>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>

namespace wo {
using std::vector; using std::string; using std::array;
using std::min; using std::max; using std::clamp; using std::to_string;
constexpr float pi=3.14159265f;
struct V {
    float x=0,y=0;
    V operator+(V b)const{return {x+b.x,y+b.y};}
    V operator-(V b)const{return {x-b.x,y-b.y};}
    V operator*(float f)const{return {x*f,y*f};}
    V rotate(float a)const{return {x*cosf(a)-y*sinf(a),x*sinf(a)+y*cosf(a)};}
    float norm()const{return hypotf(x,y);}
};
float cross(V a,V b){return a.x*b.y-b.x*a.y;}
float dist(V a,V b){return (a-b).norm();}
using Poly=vector<V>;
struct Box {
    float x,y,w,h;
    bool has(V a)const{return a.x>=x&&a.y>=y&&a.x<=x+w&&a.y<=y+h;}
    V center()const{return {x+w/2,y+h/2};}
    Box pad(float d)const{return {x-d,y-d,w+2*d,h+2*d};}
    array<V,4> corners()const{return {{{x,y},{x+w,y},{x+w,y+h},{x,y+h}}};}
    // Clip a ray against the two slabs. Entry is measured in units of dir.
    float entry(V from,V dir)const {
        float a=0,b=1e6f;
        auto axis=[&](float p,float d,float low,float high) {
            if(std::abs(d)<1e-7f)return p>=low&&p<=high;
            float u=(low-p)/d,v=(high-p)/d;
            a=max(a,min(u,v)); b=min(b,max(u,v));return a<=b;
        };
        return axis(from.x,dir.x,x,x+w)&&axis(from.y,dir.y,y,y+h)?a:1e6f;
    }
};
bool inside(V p,const Poly& poly){
    bool hit=false;
    for(size_t i=0,j=poly.size()-1;i<poly.size();j=i++){
        V a=poly[i],b=poly[j];
        if((a.y>p.y)!=(b.y>p.y)&&p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)hit=!hit;
    }
    return hit;
}
bool overlap(const Poly& a,const Poly& b){
    // Concave silhouettes: test boundary intersections, then containment.
    for(size_t i=0;i<a.size();++i){
        V p=a[i],u=a[(i+1)%a.size()]-p;
        for(size_t j=0;j<b.size();++j){
            V q=b[j],v=b[(j+1)%b.size()]-q;
            float c=cross(u,v);if(fabsf(c)<.0001f)continue;
            float h=cross(q-p,v)/c,k=cross(q-p,u)/c;
            if(h>=0&&h<=1&&k>=0&&k<=1)return true;
        }
    }
    return inside(a[0],b)||inside(b[0],a);
}
struct Path {
    Poly nodes; float length=1e6;
    V at(float s)const{
        for(size_t i=1;i<nodes.size();++i){
            V a=nodes[i-1],d=nodes[i]-a;
            if(d.norm()>s)return a+d*(s/d.norm());
            s-=d.norm();
        }
        return nodes.back();
    }
};
constexpr Box arena{32,88,1216,460};
constexpr float radius=14;
enum Climate {Normal,Cold,Hot,Dark};
inline const array<string,4> climates={"普通","寒冷","炙熱","黑暗"};
struct Map {
    string name,title;
    V start;
    vector<Box> walls;
    Climate climate=Normal;
    static vector<Map> campaign(){
        // Fixed geometry in 1280 x 720 screen coordinates. Only occupants vary.
        return {
          {"灰燼迴廊","回廊之間留有兩條橫向通道。",{124,319},
           {{248,88,48,164},{248,384,48,164},{460,233,46,172},{650,88,44,152},{650,396,44,152},{837,218,52,200},{1054,88,44,158},{1054,394,44,154}}},
          {"斷橋庭院","橫牆切斷視線，中央缺口連接上下庭院。",{110,163},
           {{110,240,300,46},{364,286,46,98},{300,445,216,45},{533,88,51,148},{703,376,51,172},{733,156,238,43},{864,278,42,96},{864,368,300,46}}},
          {"沉鐘聖所","繞過中央祭壇，留意四周的狹道。",{120,450},
           {{208,177,78,68},{208,391,78,68},{407,88,44,121},{407,423,44,125},{534,236,212,156},{829,88,44,121},{829,423,44,125},{994,177,78,68},{994,391,78,68}}},
          {"鐵棘囚城","交錯的牢牆使長距離武器難以發揮。",{108,310},
           {{196,160,42,296},{238,160,134,34},{238,422,134,34},{450,88,40,272},{585,246,42,302},{627,246,125,38},{785,365,148,36},{891,140,42,225},{1020,214,42,334},{1062,214,96,38}}},
          {"鏡前長階","狹長階梯通往深處的鏡室。",{111,316},
           {{176,88,52,103},{176,446,52,102},{283,224,171,38},{283,374,171,38},{510,88,70,100},{510,448,70,100},{600,273,93,90},{710,88,65,100},{710,448,65,100},{840,213,150,42},{840,381,150,42},{1069,277,48,82}}},
          {"暮河堤岸","長堤只有三處缺口。",{104,179},
           {{214,88,40,253},{340,365,242,42},{458,162,175,44},{722,270,41,278},{888,88,40,261},{1045,357,125,47}}},
          {"鴉羽迴廊","折返的廊道。",{162,455},
           {{90,354,300,40},{350,168,40,186},{499,278,275,36},{608,393,44,155},{760,88,39,97},{899,208,40,256},{1020,296,228,40}}},
          {"蒼石礦井","礦柱形成掩體。",{124,322},
           {{284,162,88,88},{284,386,88,88},{455,274,93,90},{669,164,92,90},{669,393,92,90},{881,274,93,90},{1065,175,55,82},{1065,390,55,82}}},
          {"荊棘港","斜列的防波堤。",{1140,460},
           {{126,195,156,61},{182,400,212,40},{420,88,48,173},{550,263,46,181},{704,150,230,47},{834,317,40,231},{1015,259,150,57}}},
          {"古王陵道","穿越石棺之間的狹路。",{105,168},
           {{195,178,69,257},{345,292,81,165},{515,151,71,162},{674,284,80,180},{830,184,64,187},{1020,231,82,241}}},
          {"赤磚內城","中央堡壘外有環形通路。",{631,145},
           {{180,178,52,253},{336,240,136,46},{336,286,46,130},{543,252,194,132},{837,361,119,46},{910,222,46,139},{1070,175,51,257}}},
          {"霜橋","寒冷的石橋。",{118,312},
           {{248,88,154,152},{248,403,154,145},{524,265,244,103},{895,88,150,152},{895,403,150,145}},Cold},
          {"白凜要塞","越過凍結的城牆。",{1146,178},
           {{244,88,52,260},{370,418,284,42},{408,202,209,48},{743,88,46,256},{864,380,135,42},{983,189,45,125}},Cold},
          {"凍鐘修院","石柱圍繞凍鐘。",{94,438},
           {{215,178,65,176},{399,88,60,160},{382,379,80,169},{548,265,210,95},{846,88,55,160},{850,385,55,163},{1031,232,60,212}},Cold},
          {"赤爐工場","熔爐餘熱灼燒地面。",{120,175},
           {{98,297,254,47},{279,413,153,49},{371,155,114,89},{569,220,60,245},{773,88,58,187},{775,385,200,52},{994,192,78,128}},Hot},
          {"焦土隘口","熾熱氣流穿過岩縫。",{113,461},
           {{208,213,128,214},{450,88,93,207},{455,402,185,68},{709,254,85,115},{890,147,188,64},{914,337,60,211}},Hot},
          {"熔岩祭壇","火池分隔了祭壇。",{646,468},
           {{133,210,120,67},{261,368,158,54},{374,88,56,166},{528,240,229,131},{842,88,54,187},{902,377,171,62},{994,199,181,47}},Hot},
          {"無燈墓園","墓碑後藏著未知敵人。",{124,311},
           {{218,140,42,152},{334,336,43,145},{459,181,59,160},{640,320,58,172},{756,126,54,137},{871,275,58,162},{1073,193,48,182}},Dark},
          {"墨潮地窖","迂迴的地窖。",{1157,429},
           {{183,175,238,40},{175,345,45,203},{348,339,178,44},{547,88,44,160},{657,242,44,240},{793,148,187,40},{845,350,185,45},{1040,218,208,43}},Dark},
          {"殘月迷宮","月光消失的迷宮。",{99,142},
           {{166,88,44,228},{224,403,175,43},{341,180,45,133},{482,239,128,46},{530,374,51,174},{716,146,55,220},{813,420,180,46},{887,229,150,47},{1100,331,46,217}},Dark}
        };
    }
    bool clear(V a,V b)const{for(auto r:walls)if(r.entry(a,b-a)<=1)return false;return true;}
    bool sees(V a,V b,float range)const{return dist(a,b)<=range&&clear(a,b);}
    bool valid(V p)const{
        if(!arena.pad(-radius).has(p))return false;
        for(auto b:walls)if(b.pad(radius-.01f).has(p))return false;
        return true;
    }
    vector<V> generate(int count,float sight,std::mt19937& random)const{
        vector<V> result;
        std::uniform_real_distribution<float> dx(arena.x+20,arena.x+arena.w-20),dy(arena.y+20,arena.y+arena.h-20);
        for(int i=0;i<5000&&(int)result.size()<count;++i){
            V p{dx(random),dy(random)};
            if(!valid(p)||dist(p,start)<160||sees(p,start,sight))continue;
            if(std::any_of(result.begin(),result.end(),[p](V q){return dist(p,q)<96;}))continue;
            result.push_back(p);
        }
        if((int)result.size()!=count)throw std::runtime_error("No valid spawn");
        return result;
    }
    Path route(V a,V b,const vector<V>& others)const{
        if(!valid(b))return {};
        vector<Box> blocks;
        for(auto r:walls)blocks.push_back(r.pad(radius));
        for(V c:others)blocks.push_back({c.x-radius*2,c.y-radius*2,4*radius,4*radius});
        auto free=[&](V q){for(auto r:blocks)if(r.pad(-.01f).has(q))return false;return true;};
        auto line=[&](V p,V q){for(auto r:blocks)if(r.pad(-.01f).entry(p,q-p)<=1)return false;return true;};
        if(!free(b))return {};
        if(line(a,b))return {{a,b},dist(a,b)};
        // Visibility graph over expanded rectangle corners, then Dijkstra.
        vector<V> nodes{a,b};
        for(auto r:blocks)for(V q:r.corners())if(arena.pad(-radius).has(q)&&free(q))nodes.push_back(q);
        int n=nodes.size();vector<float> d(n,1e6f);vector<int> prev(n,-1);vector<bool> used(n);d[0]=0;
        for(;;){
            int i=-1;
            for(int j=0;j<n;++j)if(!used[j]&&(i<0||d[j]<d[i]))i=j;
            if(i<0||d[i]>=1e6)return {};
            if(i==1)break;
            used[i]=true;
            for(int j=0;j<n;++j)if(!used[j]){
                float step=d[i]+dist(nodes[i],nodes[j]);
                if(step<d[j]&&line(nodes[i],nodes[j]))d[j]=step,prev[j]=i;
            }
        }
        Poly path;
        for(int k=1;k!=-1;k=prev[k])path.push_back(nodes[k]);
        std::reverse(path.begin(),path.end());
        return {path,d[1]};
    }
    // Rays just to either side of every occluding vertex prevent light leaks.
    Poly visible(V eye,int radialSteps=0)const{
        vector<float> angles;
        // Additional rays let us intersect the visibility polygon with a circular band.
        for(int i=0;i<radialSteps;++i)angles.push_back(-pi+2*pi*i/radialSteps);
        auto corners=[&](Box b){for(V p:b.corners()){
            float t=atan2f(p.y-eye.y,p.x-eye.x);
            for(float dt:{-.00002f,0.f,.00002f})angles.push_back(t+dt);
        }};
        corners(arena);for(Box r:walls)corners(r);
        std::sort(angles.begin(),angles.end());
        Poly p;
        for(float t:angles){
            V d{cosf(t),sinf(t)};
            float s=2000;
            for(Box r:walls)s=min(s,r.entry(eye,d));
            if(fabsf(d.x)>1e-6f)s=min(s,((d.x>0?arena.x+arena.w:arena.x)-eye.x)/d.x);
            if(fabsf(d.y)>1e-6f)s=min(s,((d.y>0?arena.y+arena.h:arena.y)-eye.y)/d.y);
            p.push_back(eye+d*s);
        }
        return p;
    }
};
} // namespace wo
