/* Build-time sprite importer. Input: the original transparent 5 x 5 sheet.
   Extract connected components without rescaling the artwork. The collision
   file uses the exterior boundary in pixels, in the same space as each PNG. */
#include <png.h>
#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <iomanip>
using namespace std;
using Pixel=unsigned int;
using Pt=pair<int,int>;
double dist(Pt a,Pt b,Pt p) {
    double x=b.first-a.first,y=b.second-a.second, X=p.first-a.first,Y=p.second-a.second;
    double u=clamp((X*x+Y*y)/max(1.,x*x+y*y),0.,1.);
    return hypot(X-u*x,Y-u*y);
}
void simplify(const vector<Pt>& a,int i,int j,vector<Pt>& b) {
    double best=1.65; int cut=-1;
    for(int k=i+1;k<j;++k) if(double d=dist(a[i],a[j],a[k]);d>best) best=d,cut=k;
    if(cut<0) b.push_back(a[i]);
    else {simplify(a,i,cut,b);simplify(a,cut,j,b);}
}
int main(int argc,char**argv) {
    if(argc<2) return 1;
    png_image src{};src.version=PNG_IMAGE_VERSION;
    if(!png_image_begin_read_from_file(&src,argv[1]))return 2;
    src.format=PNG_FORMAT_RGBA;
    int w=src.width,h=src.height;
    vector<Pixel> raw(w*h); if(!png_image_finish_read(&src,nullptr,raw.data(),0,nullptr))return 3;
    cout<<w<<"x"<<h<<"\n";
    vector<int> labels(w*h);vector<vector<int>> groups(1);
    for(int i=0;i<w*h;++i)if(!labels[i]&&(raw[i]>>24)>=106){
        int id=groups.size();auto& g=groups.emplace_back();g.push_back(i);labels[i]=id;
        for(size_t j=0;j<g.size();j++) for(int k:{-1,1,-w,w}) {
            int n=g[j]+k;
            if(n>=0&&n<w*h&&!labels[n]&&(raw[n]>>24)>=106)labels[n]=id,g.push_back(n);
        }
    }
    int base=argc>2?stoi(argv[2]):0;
    if(base<0||base%25!=0)return 6;
    ofstream mask("assets/outlines"+(base?to_string(1+base/25):"")+".txt");
    if(!mask)return 7;
    bool used[25]={};int count=0;
    for(int id=1;id<(int)groups.size();id++) {
        auto& g=groups[id]; if(g.size()<1500)continue;
        int l=w,t=h,r=0,b=0;
        for(int p:g)l=min(l,p%w),r=max(r,p%w),t=min(t,p/w),b=max(b,p/w);
        int cell=(l+r)*5/(2*w)+(t+b)*5/(2*h)*5;
        if(used[cell]){cerr<<"Duplicate sprite in cell "<<cell+1<<"\n";return 8;}
        used[cell]=true;int item=base+cell+1;count++;
        cout<<item<<": "<<g.size()<<" "<<l<<" "<<t<<" "<<r<<" "<<b;
        int dx=r-l+3,dy=b-t+3;
        vector<Pixel> data(dx*dy);
        for(int p:g)data[(p/w-t+1)*dx+p%w-l+1]=raw[p];
        map<Pt,vector<Pt>> edges;
        for(int p:g){
            int x=p%w-l+1,y=p/w-t+1;
            if(!data[(y-1)*dx+x])edges[{x,y}].emplace_back(x+1,y);
            if(!data[y*dx+x+1])edges[{x+1,y}].emplace_back(x+1,y+1);
            if(!data[(y+1)*dx+x])edges[{x+1,y+1}].emplace_back(x,y+1);
            if(!data[y*dx+x-1])edges[{x,y+1}].emplace_back(x,y);
        }
        vector<Pt> outer;
        while(!edges.empty()){
            vector<Pt> path{edges.begin()->first};
            do{
                auto it=edges.find(path.back()); if(it==edges.end())return 4;
                auto& v=it->second;path.push_back(v.back());v.pop_back();if(v.empty())edges.erase(it);
            }while(path.front()!=path.back());
            if(path.size()>outer.size())outer=path;
        }
        vector<Pt> out;simplify(outer,0,(int)outer.size()-1,out);
        cout<<" vertices="<<out.size()<<"\n"; mask<<item<<" "<<dx<<" "<<dy<<" "<<out.size();
        for(auto [x,y]:out)mask<<" "<<x<<" "<<y;
        mask<<"\n";
        string file=string("assets/")+(item<10?"0":"")+to_string(item)+".png";
        png_image dst{};dst.version=PNG_IMAGE_VERSION;dst.width=dx;dst.height=dy;dst.format=PNG_FORMAT_RGBA;
        if(!png_image_write_to_file(&dst,file.c_str(),0,data.data(),0,nullptr))return 5;
    }
    return count==25?0:6;
}
