// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <new>

namespace nature {
constexpr int W=135,H=240;
constexpr float tau=6.283185307f;
static_assert(config::IntervalMs>=3000,"Allow each effect to finish");
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static uint32_t hash(uint32_t n) {
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; return n^(n>>16);
}
bool Scene::begin(int w,int h) {
    if (w< W/2 || w>2*W || h<H/2 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; clock_=0; theme_=0; paused_=false;
    age_=config::IntervalMs-2000;
    update(0);
    return true;
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        clock_=(clock_+dt%240000)%240000;
        if (config::Automatic) age_=uint32_t((uint64_t(age_)+dt)%config::IntervalMs);
        else age_+=std::min(dt,config::IntervalMs-age_);
    }
    draw(clock_*.001f,age_*.001f);
}
void Scene::add(int x,int y,int r,int g,int b) {
    if (unsigned(x)>=W || unsigned(y)>=H) return;
    auto& c=pixels_[y*W+x];
    c=rgb((c>>11)*8+r,((c>>5)&63)*4+g,(c&31)*8+b);
}
void Scene::glow(int x,int y,int radius,int r,int g,int b) {
    int rr=radius*radius;
    for (int j=-radius;j<=radius;j++) for (int i=-radius;i<=radius;i++) {
        int f=rr-i*i-j*j;
        if (f<=0) continue;
        int a=f*256/rr;
        a=a*a/256;
        add(x+i,y+j,r*a/256,g*a/256,b*a/256);
    }
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

void Scene::draw(float t,float age) {
    float p=t*tau/8;
    float gust=age<2.8f?sinf(age*tau/5.6f):0;
    auto tint=[this](int v) {
        if (theme_==1) return rgb(v+v/3,v*4/5,v*3/5+12);
        if (theme_==2) return rgb(v*3/4+9,v*4/5,v*5/4+18);
        return rgb(v*4/5,v,v+11);
    };
    // Compile a curved funnel profile for both the mist and the debris.
    float centre[213],radius[213];
    for (int y=0;y<213;y++) {
        float u=y/212.f;
        centre[y]=68+17*sinf(u*5+p)+6*sinf(u*10-p*2)+u*8*cosf(p*2);
        radius[y]=6+66*(1-u)*(1-u)*(1-u)+gust*9+4*u;
    }
    // Backlit storm front and mist. Blend hash samples along the direction
    // of motion so cloud detail drifts instead of flickering.
    for (int y=0;y<213;y++) {
        int base=25+y*3/4;
        float drift=5*sinf(y*.08f-p*2)+t*9;
        float band=sinf(y*.25f+p*9)+.5f*sinf(y*.49f+p*13);
        for (int x=0;x<W;x++) {
            float u=(x-centre[y])/radius[y];
            float dist=fabsf(u);
            int k=int(x+drift+128);
            int v=base+std::max(0,39-abs(x-112)/2);
            int a=k/9+101*(y/6);
            int m=int(hash(a)%32)*(9-k%9)+int(hash(a+1)%32)*(k%9);
            int b=int(hash(a+101)%32)*(9-k%9)+int(hash(a+102)%32)*(k%9);
            int n=(m*(6-y%6)+b*(y%6))/54-16;
            v+=n/2;
            if (y<80) v+=(n-std::max(0,y-18))*std::min(28,80-y)/28;
            if (dist<1.6f) {
                float density=std::min(1.f,(1.6f-dist)*1.5f);
                int cloud=int(42+u*26+band*14+12*cosf(u*5+y*.16f+p*7)+n);
                if (y<32) cloud=cloud*y/32+base*(32-y)/32;
                v+=int((cloud-v)*density);
            }
            pixels_[y*W+x]=tint(v);
        }
    }
    for (int x=0;x<W;x++) {
        int horizon=207+int(3*sinf(x*.041f))+int(hash(x)%3);
        for (int y=horizon;y<H;y++) {
            int v=38-(y-horizon)+int(hash(x/4+y*74)%11);
            pixels_[y*W+x]=tint(v);
        }
    }
    // Occlude rear particles inside the funnel. Each particle rises along
    // a helical path. Its projected depth changes size and brightness.
    for (int i=0;i<2400;i++) {
        uint32_t h=hash(i+63);
        float y=212-fmodf(float(h%212)+t*(26.5f+float(i%3)*26.5f),212.f);
        int j=int(y);
        float a=(h>>12)*.00031f+p*(5+i%4)+y*.094f+gust*2;
        float depth=sinf(a);
        float spread=.65f+((h>>6)%90)*.01f;
        if (depth<0 && spread<1.16f) continue;
        float side=cosf(a);
        int x=int(centre[j]+radius[j]*spread*side);
        int py=j+int(depth*radius[j]*.14f);
        if (unsigned(x)>=W || unsigned(py)>=H) continue;
        int l=int(36+depth*16+side*25+(h%42));
        if (i%7==0 && spread>1.15f) {
            pixels_[py*W+x]=tint(14);
            if (depth>.45f && x>0) pixels_[py*W+x-1]=tint(19);
        } else {
            int f=depth>0?l/3:l/8;
            glow(x,py,depth>.5f?2:1,f,f,f);
        }
    }
    // Wind-blown dust at ground level.
    for (int i=0;i<440;i++) {
        uint32_t h=hash(i+73);
        float a=p*(3+i%3)+i*2.39f;
        int level=int(h%22);
        int x=int(centre[210]+cosf(a)*(18+level+gust*17));
        int y=211-level/2+int(6*sinf(a));
        if (unsigned(x)<W && sinf(a)>-.6f)
            pixels_[y*W+x]=tint(52+int(h%66));
    }
    // Silhouetted fence provides a fixed reference for the wind.
    for (int x=0;x<W;x++) {
        int y=223+x/15;
        if (x%19<2) for (int j=-3;j<=8;j++) pixels_[(y+j)*W+x]=rgb(5,7,10);
        pixels_[y*W+x]=pixels_[(y+4)*W+x]=rgb(8,10,14);
    }
}
}  // namespace nature
