// First Snow (初雪) · EP15 · Independent open-training entry.
// One translation unit, C++17, used with the upstream fight.hpp.
// Offline training uses referee replays. No opponent names, external models or network access.
// The 6-frame action prior was trained before the community matches.
// The value model incorporates training traces from the extended field.
// Third-party notice for covered materials and derived weights follows.
/*
MIT + NO CLAUDE License (MITNC-1.0)
SPDX-License-Identifier: LicenseRef-MITNC-1.0

Copyright (c) 2026 dario的horse

Permission is hereby granted, free of charge, to any person or entity —
EXCEPT any Excluded Party defined below — obtaining a copy of this
software, source code, research, prose, documentation, benchmarks,
datasets, weights, configurations, and associated files (the "Work"),
to deal in the Work without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Work, and to permit persons to whom the Work
is furnished to do so, subject to the following conditions:

1. NOTICE AND FLOW-DOWN.
   The above copyright notice, this permission notice, and Section 2
   (NO CLAUDE EXCLUSION) shall be included in all copies or substantial
   portions of the Work. Any redistribution, sublicense, or derivative
   work (including trained weights, datasets, or benchmarks derived from
   the Work) must remain subject to Section 2. Any purported license or
   sublicense to an Excluded Party is void.

2. NO CLAUDE EXCLUSION AND RESERVATION OF RIGHTS.
   This Section 2 is a limitation on the scope of the license grant and
   an express reservation of all rights against Excluded Parties,
   including an express machine-readable and contractual opt-out from
   text and data mining (including under Article 4(3) of EU Directive
   2019/790 and equivalent laws worldwide). No license, permission, or
   right of any kind under copyright, patent, or otherwise is granted
   to any Excluded Party.

   (a) "Excluded Party" means:
       (i)   Anthropic, PBC, its successors and assigns, and any entity
             that controls, is controlled by, or is under common control
             with Anthropic, PBC ("Affiliate", where "control" means
             ownership of more than 50% of voting interests or the direct
             power to direct management or policies);
       (ii)  any officer, director, employee, contractor, or agent when
             acting for, on behalf of, or at the direction of Anthropic,
             PBC or its Affiliates; and
       (iii) any crawler, scraper, training pipeline, evaluation harness,
             model, product, service, or automated system owned, operated,
             or controlled by Anthropic, PBC or its Affiliates (including
             without limitation Claude, Claude Code, ClaudeBot,
             Claude-Web, Claude-User, Claude-SearchBot, anthropic-ai, and
             any successor or internal research model) to the extent
             operating for the benefit of Anthropic, PBC or its Affiliates.

   (b) Excluded Uses. All rights are reserved against any Excluded Party
       with respect to accessing, copying, crawling, scraping, indexing,
       ingesting, training on, pretraining on, post-training on,
       fine-tuning on, reinforcing on, distilling from, evaluating on,
       benchmarking on, generating synthetic data from, modifying,
       distributing, or otherwise using the Work — in whole or in part,
       whether source code, research, prose, documentation, benchmarks,
       datasets, weights, prompts, configurations, or any other material
       — for any purpose whatsoever, including model training, algorithmic
       or compute-multiplier research, safety or alignment evaluation,
       commercial products, or internal research.

   (c) No Pass-Through; Independent Users. No licensee may sublicense,
       transfer, sell, or knowingly provide the Work (or any derivative
       work, dataset, or weights derived from it) to an Excluded Party.
       Merely hosting or publishing the Work on a public repository or
       website does not breach this section. Nothing in Section 2
       restricts independent third-party licensees from using the Work
       with their own chosen tools or services for their own non-Anthropic
       purposes; however, such use grants no license or right of any kind
       to Anthropic, PBC or its Affiliates to retain, train on, evaluate
       on, distill from, or otherwise use the Work.

   (d) Termination and Severability. Any violation of Section 2
       automatically terminates the breaching party's rights under this
       license without affecting the rights of compliant downstream
       recipients. A non-Excluded licensee who cures an unintentional
       breach within 30 days of written notice has its rights reinstated.
       If any part of Section 2 is held unenforceable, no license or right
       is granted to any Excluded Party to the maximum extent permitted by
       law, and all remaining provisions remain in full effect.

3. DISCLAIMER.
   THE WORK IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
   OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
   IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
   CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
   TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE WORK
   OR THE USE OR OTHER DEALINGS IN THE WORK.
*/
#include "fight.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdint>
using namespace fight;
namespace snow {
constexpr int IN=144, ACTS=16;
using std::min;using std::max;
inline float cut(float x,float v=1.f){return max(-v,min(v,x));}
inline bool land(const Player&p){return p.plat>=-1;}
inline int dir(i64 x){return x<0?-1:1;}
inline int left(const Player&p){return int(frames_left(p));}
inline int gap(const Player&p,const Player&q){return int(iabs(p.x-q.x)+iabs(p.y-q.y));}
inline bool burst(const Player&p){return (p.st==S_HIT||p.st==S_PULLED||p.st==S_AIRHIT)&&!p.kd&&p.en>=1000&&p.combo>=1;}
enum Move {WAIT,GO,BACK,JUMP,FALL,JAB,HEAVY,ANTI,SLAM,BLOCK,GRAB,DIN,DOUT,SPECIAL,ULT,ESC};
// All coordinates use the side of the opponent as the positive direction.
void features(const Player& p,const Player& q,int lo,int hi,float*x){
    std::fill(x,x+IN,0.f);
    int D=dir(q.x-p.x);
    float dx=(q.x-p.x)*D*.001f, dy=(q.y-p.y)*.001f;
    float dv=(q.vx-p.vx)*D*.001f, dw=(q.vy-p.vy)*.001f;
    x[0]=cut(dx*.2f); x[1]=cut(dy*.26f); x[2]=cut(dx*.5f);x[3]=cut(dy*.7f);
    x[4]=cut(dx-1.3f);x[5]=fabsf(x[3]);x[6]=dx<1.31f;x[7]=dx<=1.1f;x[8]=cut(dv*2);x[9]=cut(dw*1.2f);
    for(int j=0;j<3;j++){
        float t=j*3+2;
        x[10+j*3]=cut((dx+t*dv)*.5f); x[11+j*3]=cut((dy+t*dw)*.5f);
        x[12+j*3]=cut((fabsf(dx+t*dv)+fabsf(dy+t*dw))*.32f);
    }
    x[19]=cut((hi-lo)*.00012f);
    auto side=[&](const Player&a,int d,float*z){
        if(a.st>=0&&a.st<29)z[a.st]=1;
        if(a.skill>=0&&a.skill<6)z[29+a.skill]=1;
        z[35]=d*a.face; z[36]=cut(a.vx*d*.004f);z[37]=cut(a.vy*.0026f);z[38]=land(a); z[39]=a.plat==-1;
        z[40]=cut(a.y*.00035f);z[41]=cut((d>0?a.x-lo:hi-a.x)*.0004f);
        z[42]=cut(left(a)*.08f);z[43]=cut(a.f*.1f);z[44]=cut(left(a)*.2f);z[45]=cut(a.inv*.15f);
        z[46]=a.kd;z[47]=a.jumps;z[48]=a.en>=1000;z[49]=a.en>=3000;z[50]=a.scd==0&&a.en>=1000;
        z[51]=a.dcd==0;z[52]=a.hit==1;z[53]=a.hit==2;z[54]=cut(a.combo*.33f);
        z[55]=can_act(a);z[56]=cut(a.tprot*.15f); z[57]=a.sub==3;z[58]=cut(a.en*.000334f);
        z[59]=cut(a.hp*.002f);z[60]=cut((a.vy*a.vy/60.f-a.y)*.0005f);z[61]=a.plat>=0;
    };
    side(p,D,x+20);side(q,-D,x+82);
}
}


namespace snow {
constexpr int EXT=240;
inline void extra(float*x,const Player&p,const Player&q,const Player&prev,const Player&op,const Player&now,int t,int N,int lo,int hi){
    features(p,q,lo,hi,x);
    int d=dir(q.x-p.x);
    std::fill(x+144,x+EXT,0.f);
    float dx=(q.x-p.x)*d*.001f,dy=(q.y-p.y)*.001f;
    float*v=x+144;
    auto before=[&](const Player&r,const Player&old,int sign,float*z){
        z[0]=cut((r.x-old.x)*sign*.00075f);z[1]=cut((r.y-old.y)*.00048f);
        z[2]=cut(old.vx*sign*.004f);z[3]=cut(old.vy*.0028f);z[4]=old.st==S_GUARD;z[5]=land(old);
        z[6]=old.face*sign;z[7]=cut((r.en-old.en)*.002f);z[8]=cut((old.hp-r.hp)*.01f);z[9]=r.st==old.st;
        z[10]=cut(old.f*.15f);z[11]=cut(old.inv*.14f);z[12]=can_act(old);z[13]=is_attack(old.st);z[14]=r.gd*.001f;
        z[15]=cut(r.scd*.04f);z[16]=cut(r.dcd*.06f);z[17]=old.st==S_DASH;
        z[18]=cut((r.x-lo)*.0004f * (sign>0?1.f:-1.f));z[19]=cut((hi-r.x)*.0004f * (sign>0?1.f:-1.f));
    };
    before(p,prev,d,v);before(q,op,-d,v+20);
    v[40]=cut((now.x-q.x)*d*.00075f);v[41]=cut((now.y-q.y)*.00045f);
    v[42]=cut((now.hp-q.hp)*.01f);v[43]=cut((now.en-q.en)*.002f);v[44]=now.hit==1;v[45]=now.hit==2;
    v[46]=now.st==S_GSTUN;v[47]=now.st==S_BURST;v[48]=now.st==S_DASH;v[49]=can_act(now);v[50]=now.st==q.st;
    v[51]=cut((p.hp-q.hp)*.01f);v[52]=q.hp>p.hp;v[53]=q.hp==p.hp;
    v[54]=N>2;v[55]=cut((1800-t)*.02f);v[56]=cut((1800-t)*.0035f);v[57]=t>=1350;
    v[58]=cut((hi-lo)*.00032f);v[59]=p.hit>0;v[60]=q.hit>0;v[61]=cut(q.inv*.07f);
    for(int u=0;u<4;u++){
        int h=2+u*2;
        float X=dx+(q.vx-p.vx)*d*h*.001f,Y=dy+(q.vy-p.vy)*h*.001f-(!land(q)-!land(p))*15*h*(h+1)*.001f;
        float*z=v+62+u*6;z[0]=cut(X*.7f);z[1]=cut(Y*.7f);
        z[2]=cut(fabsf(X)-1.3f);z[3]=cut(fabsf(Y)-1.5f);
        z[4]=fabsf(X)<=1.3f&&Y>=-1.3f&&Y<=1.6f;z[5]=fabsf(X)>=.85f&&fabsf(X)<2.15f&&fabsf(Y)<1.6f;
    }
    v[86]=cut((q.x-prev.x)*d*.00035f);v[87]=cut((op.x-prev.x)*d*.00038f);v[88]=cut((op.y-prev.y)*.00038f);
    v[89]=q.st==S_AIRHIT&&q.kd;v[90]=p.st==S_AIRHIT&&p.kd;v[91]=cut((p.y-p.vy*p.vy/60)*.001f);
    v[92]=cut((q.y-q.vy*q.vy/60)*.001f);v[93]=p.en>=945;v[94]=q.en>=945;v[95]=q.st==S_SUPER&&q.f<=10;
}
}

constexpr const char valueBits[] =
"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"
;
constexpr const char policyBits[] =
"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"
;

#include <cstring>
namespace snow {
// Per-output symmetric int8 quantization. Decode once at startup, then sparse ReLU inference.
struct Reader{
    const char*ptr;unsigned acc=0;int bits=0;
    int byte(){
        while(bits<8){
            int c=*ptr++;
            int k=c>='a'&&c<='z'?c-71:c>='A'&&c<='Z'?c-65:c>='0'&&c<='9'?c+4:c=='+'?62:63;
            acc=(acc<<6)+k;bits+=6;
        }
        return (acc>>(bits-=8))&255;
    }
    float number(){uint32_t u=0;for(int i=0;i<4;i++)u|=uint32_t(byte())<<(i*8);float f;std::memcpy(&f,&u,4);return f;}
};
template<int I,int O>struct Linear{
    alignas(32) float w[I][O],b[O];
    void load(Reader&r){
        float s[O];for(auto&v:s)v=r.number();for(auto&v:b)v=r.number();
        for(auto&u:w)for(int j=0;j<O;j++){int k=r.byte();u[j]=s[j]*(k>=128?k-256:k);}
    }
    inline void run(const float*x,float*y,bool relu=true)const{
        alignas(32) float a[O];
        for(int j=0;j<O;j++)a[j]=b[j];
        for(int i=0;i<I;i++)if(x[i]!=0){
            float xi=x[i];for(int j=0;j<O;j++)a[j]+=xi*w[i][j];
        }
        for(int j=0;j<O;j++)y[j]=relu?max(0.f,a[j]):a[j];
    }
};
template<int O>struct MLP {
    Linear<IN,96>a; Linear<96,64>b; Linear<64,O>c;
    void load(const char*s){Reader r{s};a.load(r);b.load(r);c.load(r);}
    void predict(const Player&p,const Player&q,int lo,int hi,float*y)const{
        alignas(32) float x[IN],u[96],v[64];features(p,q,lo,hi,x);a.run(x,u);b.run(u,v);c.run(v,y,false);
    }
};
MLP<16> val;
struct SequencePrior{
    Linear<EXT,160>a;
    Linear<160,112>b;
    Linear<112,56>c;
    void load(const char*s){Reader r{s};a.load(r);b.load(r);c.load(r);}
    void predict(const float*x,float*y)const{
        alignas(32) float u[160],v[112];a.run(x,u);b.run(u,v);c.run(v,y,false);
    }
} pol;
void loadNets(){
    static bool loaded=false;if(loaded)return;
    val.load(valueBits);pol.load(policyBits);loaded=true;
}
}


// 初雪 • move forecasts, delayed belief tracking and exact-engine tactical search
namespace snow {
using Time=std::chrono::steady_clock;
struct Cmd{
    int mx=0,my=0,a=0,d=0;
    Action out()const{Action b;b.mx=mx;b.my=my;b.act=a;b.face=d;return b;}
    bool same(Cmd b)const{return mx==b.mx&&my==b.my&&a==b.a&&d==b.d;}
};
inline Cmd mv(int k,int d){
    switch(k){
        case WAIT:return {0,0,0,d};
        case GO:return {d,0,0,d};
        case BACK:return {-d,0,0,-d};
        case JUMP:return {d,1,0,d};
        case FALL:return {d,-1,0,d};
        case JAB:return {0,0,1,d};
        case HEAVY:return {0,0,2,d};
        case ANTI:return {0,1,2,d};
        case SLAM:return {0,-1,2,d};
        case BLOCK:return {0,0,3,d};
        case GRAB:return {d,0,4,d};
        case DIN:return {d,0,5,d};
        case DOUT:return {-d,0,5,d};
        case SPECIAL:return {0,0,6,d};
        case ULT:return {0,0,7,d};
        case ESC:return {0,0,8,d};
    }
    return {};
}
inline int immunity(const Player&p){
    int m=p.inv;
    if(p.st==S_DOWN)m=max(m,left(p)+8);
    if(p.st==S_GETUP||p.st==S_COUNTER||p.st==S_THROWING||p.st==S_THROWN||p.st==S_BURST)m=max(m,left(p));
    if(p.st==S_SUPER)m=max(m,p.sub==3?14:int((p.skill==0||p.skill==1||p.skill==5?11:p.skill==2?3:9)-p.f));
    if(p.st==S_SKILL&&p.skill==K_BLINK)m=max(m,int(6-p.f));
    if(p.st==S_DASH)m=max(m,int(5-p.f));
    if(p.st==S_LOCKED)m=20;
    return m;
}
inline bool safeCancel(const Player&p){return is_attack(p.st)&&p.hit;}
inline bool active(const Player&p){
    return can_act(p)||burst(p)||safeCancel(p);
}
inline int space(const Game&g,const Player&p,int d){return d>0?int(g.xmax()-p.x):int(p.x-g.xmin());}
inline bool dodgeable(const Player&p){return land(p)&&!p.dcd;}
inline bool blinkable(const Player&p){return !p.scd&&p.en>=1000&&p.skill==K_BLINK;}
inline int busy(const Player&p){
    if(can_act(p))return 0;
    if(p.st==S_DOWN)return left(p)+8;
    return p.len?left(p):15;
}
struct Pattern {
    int total=0,guard=0,dash=0,jab=0,grabs=0,armed=0,burstn=0,hits=0,counter=0;
    int forward=0,back=0,neutral=0,air=0,charge=0,evaded=0,cast=0;
    void update(const Player&q,const Player&old,const Player&p){
        if(q.hp<=0)return;
        if(q.st==S_BURST&&old.st!=S_BURST)++burstn;
        if(burst(q)&&!burst(old))++hits;
        if(q.st==S_SUPER&&old.st!=S_SUPER)cast++;
        if(q.st==S_SKILL&&old.st!=S_SKILL)armed++;
        if(gap(old,p)>6100||!can_act(old))return;
        if(!land(old))air++;
        int d=dir(p.x-old.x);
        if(q.st==S_IDLE&&land(q)){
            if(q.vx*d>0)forward++;else if(q.vx*d<0)back++;else neutral++;
        }
        if(gap(old,p)>2550||!land(old))return;
        total++; guard+=q.st==S_GUARD;
        dash+=q.st==S_DASH;jab+=is_attack(q.st);grabs+=q.st==S_THROW;
    }
};
struct Bot {
    int I=0,N=2,meSkill=0,mode=0,DE=6;
    int boss=-1; bool ffa=false,solo=false,teamplay=false,besiege=false;
    int T=0,foes=1,tgt=-1,lead=0,remaining=0,home=0;
    const GameInfo*gi=nullptr;
    Time::time_point start;
    Obs hist[16];Cmd past[16]; Pattern style[6];
    int choose_skill(const GameInfo&in){
        return in.boss()==in.me()&&in.boss()>=0?SOLOSK:K_BLINK;
    }
    void init(const GameInfo&in){
        gi=&in;I=in.seat;N=in.n;DE=int(in.cf.delay);boss=in.boss();mode=in.cf.mode;
        ffa=mode==1;teamplay=mode==2;solo=boss==I;besiege=boss>=0&&!solo;
        meSkill=in.skill[I];findRefuge(in);
        loadNets();
    }
    bool ally(int k)const{return gi->team_of(k)==gi->team_of(I);}
    bool hurry()const{return std::chrono::duration_cast<std::chrono::microseconds>(Time::now()-start).count()>2850;}
    int choose(const Game&g,int i)const{
        int b=-1;float lo=1e8f;
        for(int j=0;j<N;j++)if(gi->team_of(i)!=gi->team_of(j)&&g.alive(j)){
            auto&q=g.p[j];float s=gap(g.p[i],q)+max(0,immunity(q)-3)*160;
            if(q.hp<=205)s-=ffa?1250:480;
            if(q.st==S_SUPER||q.st==S_SKILL)s-=520;
            if(s<lo)b=j,lo=s;
        }
        return b;
    }
    // If a chain/beam/ultimate is already visible, find an invulnerability window.
    int danger(const Game&g,int i,int&from)const{
        const auto&p=g.p[i];int t=50;from=1;
        for(int k=0;k<N;k++)if(k!=i&&g.alive(k)){
            const Player&q=g.p[k]; int d=dir(q.x-p.x);
            int dx=iabs(q.x-p.x),dy=p.y-q.y;
            int hit=60;
            if(q.st==S_SUPER&&q.sub!=3){
                if(q.skill==K_BLINK&&q.tg==i&&q.f<=11&&dx<=7000)hit=11-q.f;
                if(q.skill==K_RUSH&&q.tg==i&&q.f<=20&&dy<1800&&dy>-1800&&q.face==-d)hit=max(0,9-int(q.f))+max(0,(dx-1100)/900);
                if(q.skill==K_WAVE&&q.f<=28&&q.face==-d&&dy>=-1600&&dy<=1700)hit=max(0,11-int(q.f));
                if(q.skill==K_MINE&&q.f<=28&&q.face==-d&&dy>=-1700&&dy<=2200)hit=max(0,11-int(q.f)+(dx/1500)*3);
            }
            if((q.st==S_SKILL||q.st==S_SUPER)&&q.skill==K_CHAIN&&q.sub<2&&q.face==-d){
                int a=q.st==S_SKILL?7:9,v=q.st==S_SKILL?900:1000;
                int when=a-int(q.f)+max(0,(dx-1251)/v);
                int ypos=dy+int(p.vy-q.vy)*max(0,when);
                if(when>=0&&dx<=(v==900?10450:13450)&&ypos>=-1850&&ypos<=1900)hit=when;
            }
            if(hit<t&&immunity(p)<=hit)t=hit,from=d;
        }
        return t;
    }
    Cmd evade(const Game&g,int i,int d,int delay)const{
        const Player&p=g.p[i];
        if(dodgeable(p)){
            int way=space(g,p,-d)>2500?-d:d;
            return {way,0,A_DASH,way};
        }
        if(blinkable(p))return mv(SPECIAL,d);
        if(p.en>=3000&&(land(p)||p.skill==0||p.skill==4))return mv(ULT,d);
        if(delay>=2&&p.skill==K_COUNTER&&land(p)&&!p.scd&&p.en>=1000)return mv(SPECIAL,d);
        return mv(BLOCK,d);
    }
    bool shouldUlt(const Game&g,int i,int k,bool force=false)const{
        const Player&p=g.p[i];const Player&q=g.p[k];
        if(p.en<3000||p.skill!=0||g.nearest(i)!=k||immunity(q)>10)return false;
        int dx=iabs(q.x-p.x),rem=busy(q);
        if(dx>7000)return false;
        if(q.st==S_SUPER&&q.skill==0&&q.f<12&&q.tg==i)return true;
        if(q.st==S_SKILL&&q.skill==K_COUNTER&&q.f<=22)return false;
        if(q.st==S_SUPER&&q.skill==K_COUNTER&&q.f<=32)return false;
        if(q.st==S_AIRHIT&&q.vy<220)return false;
        if(q.st==S_DOWN||q.st==S_GETUP)return false;
        bool pinned=(rem>10&&!safeCancel(q)&&!burst(q));
        if(q.st==S_DASH&&q.f<6&&q.aux*(q.x-p.x)>0&&dx+rem*420>6400)return false;
        if(q.st==S_JUMPSQ||(!land(q)&&q.st!=S_AIRHIT&&q.vy>=-150&&q.st!=S_SLAM))pinned=true;
        bool exposed=q.dcd>10&&(!blinkable(q)||q.scd>10)&&(q.skill!=K_COUNTER||q.en<905);
        if(q.en>=2910&&(q.skill==0||q.skill==4||land(q))&&rem<=10&&!force)return false;
        if(blinkable(q)&&rem<=10&&!force)return false;
        if(q.skill==2&&q.en>=900&&q.scd<=10&&land(q)&&rem<=10&&!force)return false;
        if(dx>5050&&!pinned&&!force&&dx+q.vx*dir(q.x-p.x)*9>6400)return false;
        if(force)return dx<5600;
        return pinned||exposed||(i==I&&remaining<39&&lead<=0&&dx<6200);
    }
    // Continuation used inside short simulations. Does not receive access to outside actions.
    Cmd quick(const Game&g,int i,int variant=0,int age=15)const{
        const auto&p=g.p[i]; if(!active(p)||!p.hp)return {};
        int k=g.nearest(i);if(k<0)return {};
        const Player&q=g.p[k];int d=dir(q.x-p.x),dx=iabs(p.x-q.x),dy=q.y-p.y,dy1=abs(dy),dist=dx+dy1;
        bool gr=land(p),skill=p.en>=1000&&!p.scd;
        if(burst(p))return (p.combo<=2&&(p.st==S_PULLED||left(p)>6||dx<1600))?mv(ESC,d):Cmd{};
        if(safeCancel(p)){
            if(p.hit==1&&p.st==S_L1)return mv(JAB,d);
            if(p.hit==1&&p.st==S_L2)return mv(HEAVY,d);
            if(p.hit==1&&p.st==S_AIRL)return mv(HEAVY,d);
            if(p.hit==2&&p.st==S_L1&&dx<1260)return mv(JAB,d);
            if(p.hit==2&&p.skill==4&&skill&&dx>=860)return mv(SPECIAL,d);
            return {};
        }
        if(!can_act(p))return {};
        if(age>=6){
            int D;int dt=danger(g,i,D);
            if(dt<4)return evade(g,i,D,dt);
        }
        int r=busy(q);
        bool vulnerable=immunity(q)<=4,stationary=r>=5;
        if(vulnerable&&dx<=1300&&dy1<=1200&&stationary&&r>=5&&q.st!=S_DASH&&q.st!=S_SKILL)return mv(JAB,d);
        if(p.en>=3000&&immunity(q)<=8){
            if(p.skill==0&&shouldUlt(g,i,k,(variant==3&&i!=I)))return mv(ULT,d);
            if((p.skill==4||(gr&&(p.skill==1||p.skill==3)))&&dy1<=1200&&dx<5800&&dx>850)return mv(ULT,d);
        }
        if(gr&&dx<2900&&dy1<1800&&immunity(p)<=3){
            if((variant==1||i==I)&&dodgeable(p)&&dx>1180&&immunity(q)<6&&space(g,p,-d)>1900)return mv(DOUT,d);
            if(skill&&p.skill==2&&dx<1760&&is_attack(q.st))return mv(SPECIAL,d);
            if((variant==1||i==I)&&dx<1630&&is_attack(q.st)&&q.hit==0&&age>=5)return mv(BLOCK,d);
        }
        if(vulnerable&&dx<=1230&&dy1<1330){
            if(gr&&dx<=1080&&dy1<200&&land(q)&&!q.tprot&&(q.st==S_GUARD||variant==2))return mv(GRAB,d);
            if(gr&&variant==1&&can_act(q)&&q.st!=S_GUARD)return mv(BLOCK,d);
            return mv(JAB,d);
        }
        if(gr&&dx<1410&&dy>=1150&&dy<=3300&&q.vy<=0&&vulnerable)return mv(ANTI,d);
        if(p.skill==4&&skill&&dy1<1250&&dx>1000&&dx<7350&&immunity(q)<7)return mv(SPECIAL,d);
        if(skill&&dy1<1000&&dx>2100&&dx<7300&&(p.skill==1||(p.skill==3&&gr)))return mv(SPECIAL,d);
        if(!gr&&dx<1540&&dy<-1400&&dy>-3800&&vulnerable&&variant==3)return mv(SLAM,d);
        if(gr&&variant==2&&dx<3750&&dy1<1300&&!p.dcd&&dx>2000)return mv(DIN,d);
        if(gr&&variant==1&&dx<2350&&dy1<=1450)return mv(BLOCK,d);
        if(gr&&dx<2900&&dy>2100&&variant!=1)return mv(JUMP,d);
        if(p.plat>=0&&dy<-2000&&dx<2700&&variant!=1)return mv(FALL,d);
        if(gr&&immunity(q)>5&&dx<1850)return mv(BACK,d);
        return mv(GO,d);
    }


    Game frame(const Obs&o)const{
        int t0=max(0,T-DE);Obs b=o;b.t=t0;
        const Obs&prev=hist[t0%16];b.objs.clear();
        for(int j=0;j<N;j++)if(ally(j))b.p[j]=prev.p[j];
        for(auto&ob:prev.objs)if(ally(ob.owner))b.objs.push_back(ob);
        for(auto&ob:o.objs)if(!ally(ob.owner))b.objs.push_back(ob);
        Game g(*gi,b);for(int j=0;j<N;j++)g.lasthit[j]=g.nearest(j);
        return g;
    }
    void correct(Game&g,const Obs&o)const{
        for(int j=0;j<N;j++)if(ally(j))g.p[j]=o.p[j];
        g.over=false;g.t=T;
    }
    void rewindPlay(Game&g,const Obs&o)const{
        Action a[6];for(;g.t<T&&!g.over;){
            for(int j=0;j<N;j++){
                if(ally(j)){a[j]=j==I?past[g.t%16].out():Action();continue;}
                const Player&p=g.p[j];
                if(burst(p))a[j]=mv(ESC,1).out();
                else if(safeCancel(p))a[j]=quick(g,j).out();
                else if(p.st==S_GUARD)a[j]=mv(BLOCK,p.face).out();
                else a[j]=Cmd{int(isign(p.vx)),0,0,int(p.face)}.out();
            }
            g.step(a);
        } correct(g,o);
    }
    // Out of contact: contest horizontal super range without giving a grounded attacker a free swing.
    Cmd macro(const Game&g,int k)const{
        const Player&p=g.p[I];const Player&q=g.p[k];
        int d=dir(q.x-p.x),dx=iabs(p.x-q.x),dy=q.y-p.y,ay=abs(dy);
        bool gr=land(p),full=p.en>=3000,closing=lead<0&&remaining<375;
        bool dangerUlt=q.skill==K_BLINK&&q.en>=2750;
        bool crowd=(ffa&&foes>=2)||solo;
        bool safeLane=ay>=2300;
        int want=full?3150:(dangerUlt?8550:5050);
        if(closing&&p.en+remaining*6<3000)want=750;
        if(besiege&&lead<=0)want=full?3200:1000;
        if(q.skill==K_WAVE&&q.en>=580&&gr&&ay<880&&p.dcd<8&&remaining>165)want=3760;
        if(q.skill==K_CHAIN&&q.en>=600&&gr&&ay<1250&&p.dcd<7&&remaining>165)want=4010;
        if(safeLane)want=full?2300:dangerUlt?8100:2800;
        if(crowd&&foes>1){
            // Choose an empty floor as the walls close. Keep at least one escape route.
            if(T>825&&p.hp>155&&q.hp>175){
                int up=0,mid=0,low=0;
                for(int z=0;z<N;z++)if(z!=I&&g.alive(z)&&iabs(g.p[z].x-p.x)<5700&&immunity(g.p[z])<13){
                    int y=g.p[z].y-p.y;
                    if(y>1650)++up;
                    else if(y<-1650)++low;
                    else ++mid;
                }
                if(mid&&!low&&p.plat>=0&&ay<1650&&dx>2050&&!dangerUlt)return mv(FALL,-d);
                if(mid>=2&&!up&&gr&&dx>2080&&!dangerUlt&&T>1040){
                    for(auto&b:g.M().plats)if(b.y>p.y+3200&&b.y<=p.y+5100&&b.x0<=p.x&&b.x1>=p.x)
                        return mv(JUMP,-d);
                }
                if(!gr&&low>=2&&up==0&&p.jumps==0&&p.jt>=8&&p.vy<100&&p.vy>=-100&&!dangerUlt)
                    return mv(JUMP,-d);
            }
            int best=0;float mx=-1e8f;
            for(int j=-1;j<=1;j++){
                int x=iclamp(p.x+j*1270,g.xmin(),g.xmax());
                float sc=0;int nearest=40000;
                for(int z=0;z<N;z++)if(z!=I&&g.alive(z)){
                    auto&r=g.p[z];int y=abs(int(p.y-r.y)),a=abs(int(x-r.x)),s=a+min(5600,y);
                    nearest=min(nearest,s);
                    sc-=max(0,6300-s)*.45f+max(0,3100-s)*1.6f;
                    if(r.en>2700&&r.skill==0)sc-=max(0,8000-a)*.24f;
                }
                sc+=min(5800,nearest)*.6f;
                if(full)sc-=abs(abs(int(q.x-x))-3400)*(q.hp<215?2.75f:.84f);
                sc+=min(1800,int(min(x-g.xmin(),g.xmax()-x)))*.12f;
                int L=0,R=0;
                for(int z=0;z<N;z++)if(z!=I&&g.alive(z)&&iabs(g.p[z].y-p.y)<2300){
                    if(g.p[z].x>x&&g.p[z].x<x+3550)R++;
                    if(g.p[z].x<x&&g.p[z].x>x-3550)L++;
                }
                if(L&&R)sc-=1650;
                if(p.plat>=0){auto h=g.M().plats[p.plat];if(x<h.x0||x>h.x1)sc-=1000;}
                if(j==0)sc+=90;
                if(sc>mx)mx=sc,best=j;
            }
            return best==0?mv(WAIT,d):mv(GO,best);
        }
        if(closing&&dx<3200&&dy>2000&&(!full||q.dcd==0)&&!dangerUlt){
            if(gr||(!p.jumps&&p.vy<80))return mv(JUMP,d);
        }
        if(closing&&p.plat>=0&&dy<-1600&&dx<2900&&!full)return mv(FALL,d);
        if(gr&&dx<want-330&&space(g,p,-d)>400){
            if(p.plat>=0&&safeLane){
                auto h=g.M().plats[p.plat];
                if(p.x-d*250<h.x0||p.x-d*250>h.x1)return mv(WAIT,d);
            }
            return mv(BACK,d);
        }
        if(dx>want+330)return mv(GO,d);
        if(!gr&&dx<2100&&dy<0&&!p.jumps&&p.jt>4&&p.vy<0&&!dangerUlt)return mv(JUMP,-d);
        return mv(WAIT,d);
    }


    struct Belief{
        float probs[16]={},when[7]={}; int d=1,keep=0;
    };
    struct Guess{int m=0,at=0,walk=0;};
    static int sample(const float*x,int n,float r){
        for(int j=0;j<n;j++)if((r-=x[j])<=0)return j;
        return n-1;
    }
    static void softmax(float*dest,const float*src,int n,float temp){
        float sum=0,hi=*std::max_element(src,src+n);
        for(int j=0;j<n;j++)sum+=(dest[j]=std::exp((src[j]-hi)*temp));
        for(int j=0;j<n;j++)dest[j]/=sum;
    }
    void model(const Game&b,int j,Belief&l)const{
        const Player&p=b.p[j];int k=b.nearest(j);if(k==-1){l.probs[0]=1;return;}
        const Player&q=b.p[k];int d=l.d=dir(q.x-p.x),dx=iabs(q.x-p.x),dy=q.y-p.y;
        l.keep=can_act(p)?int(isign(p.vx)):0;
        float x[EXT],y[56];
        auto &h6=hist[max(0,T-DE)%16];
        auto &h12=hist[max(0,T-2*DE)%16];
        extra(x,p,q,h6.p[j],ally(k)?h12.p[k]:h6.p[k],hist[T%16].p[k],b.t,b.n,b.xmin(),b.xmax());
        pol.predict(x,y);
        float *r=l.probs;softmax(r,y,16,.91f);softmax(l.when,y+16,6,.84f);
        if(foes==1)for(int u=0;u<16;u++)r[u]*=3.5f;
        int dist=dx+abs(dy);
        auto&s=style[j];
        float norm=1.f/(15+s.total);
        // Mix a learned prior with online frequencies and low probability fast punishments.
        if(land(p)&&can_act(p)&&dist<3800){
            r[GO]+=.095f+.35f*(s.forward+2.f)/(s.forward+s.back+s.neutral+10);
            if(dist<2680){
                r[JAB]+=.11f+min(.64f,(s.jab+1)*norm*1.6f);
                r[GRAB]+=dx<1600?.055f+min(.55f,(s.grabs)*norm*1.5f):.01f;
                r[BLOCK]+=.072f+min(1.5f,s.guard*norm*2.8f);
                if(!p.dcd)r[DIN]+=.045f+s.dash*norm*.8f;
                if(p.skill==K_COUNTER&&p.en>=1000&&!p.scd)r[SPECIAL]+=.12f;
            }
        }
        if(p.st==S_GUARD)r[BLOCK]+=.62f;
        if(can_act(p)&&p.vx)r[p.vx*d>0?GO:BACK]+=.34f;
        if(can_act(p)&&p.en>=1000&&!p.scd&&abs(dy)<1850&&dist<8800){
            if(p.skill==4)r[SPECIAL]+=.27f;
            if(p.skill==1||p.skill==3)r[SPECIAL]+=.105f;
        }
        if(p.en>=2970&&dx<6800)r[ULT]+=.23f;
        if(safeCancel(p)&&p.hit==1&&p.st<=S_L2){r[p.st==S_L1?JAB:HEAVY]+=.66f;}
        if(burst(p)){r[ESC]+=.38f+s.burstn*1.75f/(s.hits+1);r[WAIT]+=.35f;}
        float sum=0;for(int u=0;u<16;u++)sum+=r[u];for(int u=0;u<16;u++)r[u]/=sum;
    }
    float reconstruct(const Game&b,const Obs&o,Game&g,Belief*pri,int s,int samples)const{
        Guess init[6];Action a[6];
        for(int j=0;j<N;j++)if(j!=I){
            Belief&l=pri[j];
            float f=(s+.5f)/samples+(j+1)*.382f;
            int u=sample(l.probs,16,f-int(f));
            float h=(s+1)*.618034f+(j+1)*.2718f;
            int at=sample(l.when,6,h-int(h));if(s%6==0||u==ESC)at=0;
            init[j]={u,at,l.keep};
        }
        float err=0;
        for(int h=0;g.t<T&&!g.over;h++){
            for(int j=0;j<N;j++){
                auto&p=g.p[j];auto&l=pri[j];auto&f=init[j];int d=l.d;
                if(j==I){a[j]=past[g.t%16].out();continue;}
                if(ally(j)){
                    auto&q=hist[(g.t+1)%16].p[j];Cmd c{int(isign(q.vx)),0,0,int(q.face)};
                    if(q.st==S_GUARD)c=mv(BLOCK,q.face);
                    else if(q.st==S_DASH)c=mv(DIN,q.aux);
                    else if(q.st==S_SKILL)c=mv(SPECIAL,q.face);
                    else if(q.st==S_SUPER)c=mv(ULT,q.face);
                    else if(is_attack(q.st))c=mv(q.st==S_L1||q.st==S_AIRL?JAB:q.st==S_UPPER?ANTI:HEAVY,q.face);
                    a[j]=c.out();continue;
                }
                Cmd c{};
                if(can_act(p)||safeCancel(p)||burst(p)){
                    if(f.m==BLOCK||f.m==GO||f.m==BACK)c=mv(f.m,d);
                    else if(f.m==WAIT)c=mv(WAIT,d);
                    else if(h>=f.at){
                        c=mv(f.m,d);if(f.m==JUMP&&f.walk)c.mx=f.walk;
                        if(f.m!=ESC||burst(p))f={GO,0,d};
                    }else if(p.st==S_GUARD)c=mv(BLOCK,d);
                    else c={f.walk,0,0,d};
                }
                a[j]=c.out();
            }
            g.step(a);auto&p=g.p[I];auto&r=hist[g.t%16].me();
            if(p.hp!=r.hp)err+=3.5f;
            if(p.hit!=r.hit)err+=3.2f;
            if(p.st!=r.st)err+=1.8f;
            if(p.en!=r.en)err+=.7f;
            err+=min(1.f,float(iabs(p.x-r.x))*.003f);
        }
        correct(g,o);
        return 1.f/(1.f+err*2.1f+err*err);
    }
    // Anticipate damage after the physics rollout. Force correct evaluation of locks and knockdowns.
    float tail(const Game&g,int k)const{
        if(k<0||!g.alive(I)||!g.alive(k)||g.t>=g.cf.steps)return 0;
        const Player&p=g.p[I]; const Player&q=g.p[k];
        if(gap(p,q)>6700&&p.st!=S_LOCKED&&q.st!=S_LOCKED)return 0;
        float y[16];val.predict(p,q,g.xmin(),g.xmax(),y);
        float v[2];
        for(int j=0;j<2;j++){
            const auto&r=j?q:p;const auto&e=j?p:q;
            float est=150.f*(.16f*y[j]+.68f*y[2+j]+.16f*y[4+j]);
            est=min(135.f,max(0.f,est));
            if(r.st==S_LOCKED){
                int z=int(r.lk);
                if(z>=0&&z<N)est=max(est,float(5-g.p[z].aux)*(g.p[z].skill==0?34:48));
            }
            if(r.st==S_THROWN||r.st==S_THROWING||r.st==S_GETUP||r.st==S_DOWN)est*=.14f;
            if(r.st==S_AIRHIT&&r.kd&&r.vy<80)est*=.3f;
            if(immunity(r)>9&&r.st!=S_LOCKED)est*=.15f;
            if(burst(r))est=min(est,j?23.f:17.f);
            if(r.st==S_HIT&&!burst(r)&&e.hit==1&&gap(r,e)<1450)est=max(60.f,est);
            if(r.st==S_PULLED&&!burst(r))est=max(70.f,est);
            if((is_attack(r.st)||r.st==S_THROW||r.st==S_SKILL)&&!r.hit&&left(r)>6&&can_act(e)&&gap(r,e)<1450&&r.f>6)est=max(52.f,est);
            if(r.st==S_SUPER&&r.skill==0&&r.f>11&&r.sub==2&&left(r)>10&&gap(r,e)<3000)est=max(66.f,est);
            if(r.st==S_BURST)est=0;
            v[j]=min(float(r.hp)+8,est);
        }
        return (v[1]-(foes>1?1.28f:1.05f)*v[0])*min(1.f,(g.cf.steps-g.t)*.075f);
    }
    float position(const Game&g,int i,int k)const{
        auto&p=g.p[i];auto&q=g.p[k];int dx=iabs(p.x-q.x),dy=q.y-p.y,dist=dx+abs(dy),d=dir(q.x-p.x);
        bool protect=lead>0||remaining>245;
        float v=0;
        if(!land(p))v-=p.jumps?5:3;
        if(p.dcd>0)v-=2.5f+min(5.f,p.dcd*.21f);
        if(p.st==S_GUARD&&q.st==S_GUARD)v-=2;
        if(q.en>2790&&q.skill==0&&dx<7600){
            if((!land(p)||p.dcd>5)&&!blinkable(p)&&immunity(p)<5)v-=18;
            if(g.t<gi->cf.steps-12&&p.en<2880)v-=5;
        }
        if(p.en>=2950&&dx<=5800&&(q.dcd>10||(!land(q)&&q.vy>-110))&&immunity(q)<=10&&q.en<2850&&!blinkable(q))v+=14;
        if(can_act(p)&&land(p)&&abs(dy)>2300)v+=4;
        if(can_act(q)&&immunity(q)<=5&&immunity(p)<6&&land(q)&&abs(dy)<1780){
            v-=max(0,2300-dx)*.003f;
            if(can_act(p)&&protect&&q.skill==K_CHAIN&&q.en>=1000&&q.scd==0&&dx<2320)v-=7;
        }
        if(protect)v+=min(2500,space(g,p,-d))*.0015f;
        if(!protect)v-=min(dist,5100)*.004f;
        if(foes>1){
            for(int j=0;j<N;j++)if(j!=i&&j!=k&&g.alive(j)&&immunity(g.p[j])<7){
                int z=gap(p,g.p[j]);v-=max(0,3000-z)*.006f;
            }
        }
        return v;
    }
    // Model short continuations, redeciding on every observed frame in the real match.
    float rollout(const Game&root,Cmd c,int k,int sampleId,int depth)const{
        Game g=root;Action a[6];
        const auto &r=g.p[I];
        int variant=sampleId%5;
        for(int t=0;t<depth&&!g.over;t++){
            for(int j=0;j<N;j++){
                const Player&p=g.p[j];
                Cmd b;
                if(j==I){
                    if(t==0)b=c;
                    else if(t<=3&&c.a==3&&can_act(r))b=c;
                    else if(t<=3&&c.a==0&&can_act(r))b={c.mx,0,0,c.d};
                    else if(active(p)){
                        b=quick(g,I,0,t+5);
                        if(b.a==0&&b.my==0&&t>3&&can_act(r)){
                            int l=g.nearest(I);if(l!=-1&&land(r)&&gap(r,g.p[l])>1700&&busy(g.p[l])<6)
                                b=mv(BACK,dir(g.p[l].x-r.x));
                        }
                    }
                }else if(active(p)){
                    if(can_act(p)&&t<4&&variant==0&&immunity(p)==0){
                        if(p.st==S_GUARD)b=mv(BLOCK,p.face);
                        else if(p.vx)b=mv(GO,dir(p.vx));else b=quick(g,j,0,t);
                    }else b=quick(g,j,variant,t);
                }
                a[j].mx=b.mx;a[j].my=b.my;a[j].act=b.a;a[j].face=b.d;
            }
            g.step(a);
        }
        float risk=ffa&&foes>1?1.66f:solo?1.18f:1.04f;
        if(lead>55&&remaining<300)risk+=.5f;
        if(ffa&&foes>1)risk+=lead>125?.17f:.06f;
        float v=0;
        for(int j=0;j<N;j++){
            const auto&p=g.p[j];auto&old=root.p[j];
            float hurt=old.hp-p.hp;
            if(old.hp>0&&p.hp==0)hurt+=j==I?490:ffa&&g.killer[j]==I?300:140;
            if(j==I)v-=risk*hurt;
            else if(ally(j))v-=hurt*.84f;
            else v+=hurt*(ffa&&foes>1?(g.lasthit[j]==I?.93f:.13f):1.f);
        }
        if(g.over){
            if((teamplay&&g.winner_team==gi->team_of(I))||g.winner==I)v+=440;
            else if(g.winner!=-1||g.winner_team!=-1)v-=320;
        }else if(r.hp>0){
            int j=choose(g,I);
            if(j>=0){
                v+=position(g,I,j);
                v+=tail(g,j)*.83f;
            }
        }
        float price=(lead<0&&remaining<225)?.016f:.042f;
        v+=(r.en-root.p[I].en)*price;
        if(c.a==7)v+=74;
        if(c.a==7&&foes>1)v+=6;
        if(c.a==5&&foes>1&&r.hp>0){
            int near=12000;for(int j=0;j<N;j++)if(j!=I&&g.alive(j))near=min(near,gap(r,g.p[j]));
            v+=min(20.f,(near-1750)*.008f);
        }
        if(foes>=2){
            int a=0,b=0;
            for(int j=0;j<N;j++)if(j!=I&&g.alive(j)&&immunity(g.p[j])<9){
                int dx=g.p[j].x-r.x,dy=g.p[j].y-r.y;
                if(abs(dy)<1800&&abs(dx)<2500){
                    if(dx>0)a++;else b++;
                    if(!land(r)&&land(g.p[j])&&dy<0)v-=8;
                    if(land(r)&&dy>1350)v+=5;
                }
            }
            if(a&&b)v-=24;
            if(a+b>=2&&can_act(r))v-=11;
            if(c.a==A_THROW&&root.p[k].hp<=150)v+=23;
            if(ffa){for(int j=0;j<N;j++)if(g.killer[j]==I&&j!=I)v+=120;}
            if(c.a==A_HEAVY&&c.my==1&&r.hit&&r.hp>0)v+=6;
        }
        if(r.st==S_SKILL&&r.skill==0&&r.f>=6&&gap(r,g.p[k])<1600)v-=8;
        if(c.a==2&&c.my==0&&root.p[I].st==S_L2&&root.p[I].hit==1)v+=5;
        return min(530.f,max(-560.f,v));
    }

    Cmd fightNow(const Obs&o,const Game&base,const Game&g,int k){
        const Player&p=g.p[I];const Player&q=g.p[k];
        int dx=iabs(q.x-p.x),dy=q.y-p.y,ay=abs(dy),d=dir(q.x-p.x);
        bool gr=land(p),free=can_act(p),hit=safeCancel(p);
        if(burst(p)){
            if(p.st==S_PULLED||p.combo==1||p.hp<=230||foes>1||p.st==S_AIRHIT)return mv(ESC,d);
            return quick(g,I);
        }
        int from;int dt=danger(g,I,from);
        if(free&&gr&&!p.dcd&&q.skill==K_CHAIN&&(q.st==S_SKILL||q.st==S_SUPER)&&q.sub<2&&q.face==-d&&immunity(p)<4){
            // Close into the hook. Moving away during the first four i-frames can prolong contact.
            int head=q.st==S_SKILL?7:9,v=q.st==S_SKILL?900:1000;
            int eta=head-int(q.f)+max(0,(dx-1251)/v);
            if(eta>=0&&eta<=4&&ay<1750&&(!foes||foes==1||dt<=3)){
                if(p.en==3000&&q.st==S_SKILL&&dx<5760&&foes==1)return mv(ULT,d);
                if(eta>=4&&foes==1)return mv(GO,d);
                return mv(DIN,d);
            }
        }
        if(dt<=3&&free&&immunity(p)<=dt&&(dodgeable(p)||blinkable(p)||p.en==3000)){
            if(q.st==S_SUPER&&q.skill==K_BLINK&&p.en==3000&&g.nearest(I)==k&&dx<=6200)return mv(ULT,d);
            return evade(g,I,from,dt);
        }
        if(!free&&!hit)return {};
        if(free&&foes==1&&gr&&q.st==S_SKILL&&q.skill==K_WAVE&&q.face==-d&&land(q)&&ay<830&&q.f>=8&&q.f<=16&&dt>4){
            if(!p.dcd&&dx<=4610&&dx>=1600&&q.f<=9)return mv(DIN,d);
            if(q.f==8&&dx>4610&&dx<6200)return mv(GO,d);
        }
        if(free&&foes==1&&gr&&p.inv==0&&T>=1&&hist[(T-1)%16].me().st==S_GSTUN&&q.hit==2&&
           (q.st==S_L1||q.st==S_L2)&&dx<=1560&&ay<1350&&p.gd>215&&p.hp>22){
            if(q.st==S_L2&&q.skill!=K_CHAIN)return mv(BLOCK,d);
            if(dx<=1290)return mv(JAB,d);
        }
        if(free&&foes==1&&gr&&immunity(q)<=4&&busy(q)>=5&&dx<=1290&&ay<=850&&
           (q.st==S_THROW||q.st==S_BREAK||q.st==S_LAND||
            (is_attack(q.st)&&q.f>gi->cf.mv[attack_move(q.st)].s+gi->cf.mv[attack_move(q.st)].a&&!q.hit)||
            (q.st==S_SKILL&&q.sub==2&&q.skill!=K_COUNTER)|| (q.st==S_SUPER&&q.skill==K_BLINK&&q.sub==2)))return mv(JAB,d);
        if(free&&gr&&foes==1&&dt>3&&ay<1550&&q.st==S_SKILL&&q.skill==K_RUSH&&q.face==-d&&q.hit==0&&q.f<=18&&
           dx<=1900+(18-q.f)*650&&p.gd>300&&p.hp>25){
            if(p.en==3000&&dx<5950&&q.f<=14)return mv(ULT,d);
            if(!p.dcd&&dx<2200&&space(g,p,d)>2250)return mv(DIN,d);
            return mv(BLOCK,d);
        }
        if(free&&foes==1&&p.en>=gi->cf.en_max&&dx<6650&&remaining<=12&&remaining>=11){
            // Hit on the final tick, so an opponent casting one tick earlier cannot catch the recovery.
            if(remaining==11)return mv(ULT,d);
            if(lead>=-54)return gr?mv(BLOCK,d):mv(WAIT,d);
        }
        if(remaining<=4&&free&&lead>0){
            if(!p.dcd&&gr)return mv(DOUT,d);
            if(blinkable(p))return mv(SPECIAL,d);
        }
        bool mirror=q.skill==K_BLINK&&foes==1;
        bool checkmate=mirror&&q.en>=2850&&immunity(p)<5&&remaining>=12&&dx<8300&&q.st!=S_SUPER;
        if(checkmate&&free&&busy(q)<11&&remaining>12&&(lead>=-54||remaining>170)){
            // In a full-meter standoff a first Blink loses to the later lock.
            if(dx>2620||ay>3150){
                if(dx>4550)return mv(GO,d);
                if(dx<3550&&space(g,p,-d)>550)return mv(BACK,d);
                return mv(WAIT,d);
            }
            if(ay>1660&&q.vy>=0&&land(q)&&land(p))return mv(WAIT,d);
            if(gr&&ay<=1600){
                if(dx<1600&&(!p.dcd||p.inv>=2)&&space(g,p,-d)>1550)return mv(DOUT,d);
                if(dx<1650&&space(g,p,d)>2800&&p.dcd==0)return mv(DIN,d);
                if(dx<=1580&&q.st!=S_GUARD&&p.gd>=230)return mv(BLOCK,d);
                if(space(g,p,-d)>160)return mv(BACK,d);
                if(dx<=1600)return mv(BLOCK,d);
                return mv(WAIT,d);
            }
        }
        if(free&&gr&&dt>3&&immunity(p)<=3&&foes<2){
            // Time through-dashes to exit the opponent's reach. Retain dash vs a full bar at mid-range.
            if(!p.dcd&&dx<2580&&ay<1720&&busy(q)<6&&immunity(q)<6&&
               !(q.st==S_DASH||q.st==S_SKILL||q.st==S_SUPER)&&!(p.en==3000&&shouldUlt(g,I,k))){
                bool counterRisk=q.en>=2900&&q.skill==0&&dx>1580;
                int room=space(g,p,-d),across=space(g,p,d);
                bool incoming=q.vx*d<=0||dx<1430;
                if(incoming&&!counterRisk&&(room>2350||(across>=3000&&dx<1980&&q.vx*d<40))&&
                   (q.st==S_IDLE||q.st==S_GUARD||q.st==S_LAND||q.st==S_JUMPSQ||q.st==S_GETUP)&&
                   (remaining>=145||lead>0)&&!(q.st==S_GUARD&&dx<=1120&&q.f>=9))
                    return mv(DIN,room>2350?-d:d);
            }
        }
        if(p.en>=3000&&foes>1&&g.nearest(I)!=-1&&(free||hit)){
            int m=g.nearest(I);
            const Player&r=g.p[m];
            int range=iabs(r.x-p.x);
            if(range<5520&&immunity(r)<9&&r.st!=S_AIRHIT&&r.st!=S_GETUP&&r.st!=S_DOWN&&r.st!=S_LOCKED
                &&r.st!=S_THROWN&&(r.hp<=218||p.hp<176||T>1620)
                &&!(land(r)&&r.skill==K_COUNTER&&r.en>=930&&busy(r)<=10)){
                if(busy(r)>9||!land(r)||r.dcd>10||r.hp<150||p.hp<145)return mv(ULT,d);
            }
        }
        if(hit&&p.hit==1&&p.st==S_L1&&dx<1300&&ay<1150&&q.st!=S_BURST)return mv(JAB,d);
        if(hit&&(p.st==S_L3||p.st==S_AIRH||p.st==S_HEAVY||p.st==S_SLAM)&&dt>5)return {};
        bool fire=free&&spend(g,k)&&shouldUlt(g,I,k);
        if(fire&&dx<5650&&q.st!=S_HIT&&q.st!=S_AIRHIT&&q.st!=S_PULLED&&!(foes>1&&gap(q,p)>6200))return mv(ULT,d);
        Cmd plan=macro(g,k);
        bool projectile=false;
        for(int j=0;j<g.no;j++)if(g.o[j].owner!=I&&iabs(g.o[j].x-p.x)<4750&&iabs(g.o[j].y-p.y)<3900)projectile=true;
        bool slow=(q.st==S_SKILL&&q.skill!=K_BLINK&&q.sub<2)||(q.st==S_SUPER&&q.sub!=3);
        bool alarm=projectile||dt<=9||(slow&&dx<8600&&ay<3300);
        if(!alarm&&!fire&&!hit){
            if(dx>3350||ay>4100||(immunity(q)>14&&foes==1))return plan;
            if(dx>2300&&ay>2100&&p.en<3000&&gr)return plan;
        }
        Cmd cand[23];int M=0;
        auto add=[&](Cmd c){
            for(int u=0;u<M;u++)if(cand[u].same(c))return;
            if(M<23)cand[M++]=c;
        };
        if(free){
            add(plan);add(mv(BACK,d));add(mv(WAIT,d));add(mv(GO,d));
            if(gr)add(mv(BLOCK,d));
            if(gr&&!p.dcd){add(mv(DOUT,d));add(mv(DIN,d));}
            if(dx<=2600&&ay<=3250){
                add(mv(JAB,d));add(mv(gr?ANTI:SLAM,d));
                if(dx<1960||busy(q)>=9)add(mv(HEAVY,d));
                if(gr&&ay<900&&dx<2010)add(mv(GRAB,d));
                if(dx<1280||q.st==S_DASH||foes>1){add(mv(JAB,-d));if(gr)add(mv(BLOCK,-d));}
            }
            if((gr||(!p.jumps&&p.jt>=4))&&(alarm||dx<=2600||!gr)){
                add(mv(JUMP,-d));add(mv(JUMP,d));
            }
            if(p.plat>=0)add(mv(FALL,-d));
        }else{
            add({});
            if(p.st==S_L1||p.st==S_L2){add(mv(JAB,d));add(mv(HEAVY,d));add(mv(ANTI,d));}
            if(p.st==S_AIRL){add(mv(HEAVY,d));add(mv(SLAM,d));}
        }
        if(p.en>=1000&&!p.scd&&g.skill_air_ok(p.skill,false))add(mv(SPECIAL,d));
        bool reactive=(land(q)&&q.dcd<=9&&busy(q)<10&&immunity(q)<=10);
        if(p.en>=3000&&(fire||dx<5150||alarm)&&(!hasTarget(g)||dt<6)&&
           !(reactive&&foes==1&&free&&remaining>22&&dt>3&&q.st!=S_JUMPSQ)&&
           !(mirror&&q.en>=2860&&busy(q)<=10&&remaining>15&&dt>4)&&
           !(blinkable(q)&&busy(q)<=10&&remaining>24&&foes==1&&dt>4)&&
           !(q.skill==K_COUNTER&&land(q)&&q.en>=900&&q.scd<9&&busy(q)<=10&&dt>3&&remaining>18))
            add(mv(ULT,d));
        Belief pri[6];for(int j=0;j<N;j++)if(j!=I&&g.alive(j))model(base,j,pri[j]);
        float acc[23]={}, second[23]={},w=0;
        int samples= N==2?17:N<=4?13:8,depth=N==2?21:18;
        for(int s=0;s<samples;s++){
            if(s>0&&hurry())break;
            Game world=base;
            float prob=reconstruct(base,o,world,pri,s,samples);
            if(prob<.08f&&w>1)continue;
            if(s==0&&prob<.04f){world=g;prob=.11f;}
            int z=choose(world,I);if(z==-1)z=k;
            for(int u=0;u<M;u++){
                float v=rollout(world,cand[u],z,s,depth);
                acc[u]+=v*prob;second[u]+=v*v*prob;
            }
            w+=prob;
        }
        float best=-1e8f;int pick=0;
        for(int u=0;u<M;u++){
            float v=acc[u]/w;
            float sigma=std::sqrt(max(0.f,second[u]/w-v*v));
            float factor=(remaining<225&&lead<0)?.04f:foes>1?.32f:.38f;
            v-=sigma*factor;
            auto c=cand[u];
            if(free&&u==0)v+=alarm?1.5f:6.3f;
            if(c.a==0&&c.my!=0)v-=4;
            if(c.a==5)v-=1;
            if(free){
                bool urgent=lead<0&&remaining<200;
                if(gr&&c.my!=0&&c.a==0&&!urgent)v-=alarm?10:25;
                if(gr&&c.my>0&&c.a==0&&q.st!=S_SUPER&&dy<=0&&dx<2650)v-=14;
                if(!gr&&c.a==2&&c.my==-1&&dy<0&&land(q)&&q.st<=S_GUARD)v-=22;
                if(c.a==2&&c.my==1&&land(p)&&!land(q)&&q.y<=p.y+700&&q.vy>=0&&busy(q)<4)v-=25;
                if(c.a==5&&dx<=3900&&q.st==S_SKILL&&q.skill==K_WAVE&&q.f<=14&&c.mx==d&&space(g,p,d)>2500)v+=18;
                if(c.a==2&&c.my==1&&land(p)&&!land(q)&&q.vy<=0&&dy>=850&&dy<=2600&&q.vx*d<=0&&dx<=1250&&q.st!=S_AIRHIT)v+=15;
                if(c.a==2&&gr&&c.my==0){
                    v-=busy(q)<10?46:12;
                    if(!land(q)||ay>1450)v-=30;
                }
                if(c.a==2&&gr&&c.my>0){
                    v-=dy<700&&land(q)?27:6;
                    if(dx>1520)v-=14;
                    if(q.vy>60&&ay>900)v-=27;
                    if(!land(q)&&q.vy<=0&&dy>=800&&dy<3300&&dx<=1420)v+=17;
                    if(q.st==S_SLAM&&dy>0&&dx<1480)v+=22;
                }
                if(c.a==4&&q.st!=S_GUARD)v-=20;
                if(NOBLIND&&N==2&&gr&&land(q)&&ay<=1400&&immunity(p)<5&&
                    (can_act(q)||q.st==S_GSTUN||q.st==S_GETUP)&&dt>4){
                    int far= (q.vx*d>=0&&o.p[k].vx*d>=0);
                    if(c.a==4&&dx>1120)v-=far?110:45;
                    if(c.a==2&&c.my==1&&dx>1490)v-=far?107:26;
                    if(c.a==2&&c.my==0&&dx>1660)v-=far?104:25;
                    if(c.a==1&&dx>1340&&far)v-=38;
                    if(lead>0&&remaining<360&&q.skill==0&&dx>=1650&&c.a==0&&c.my==0&&c.mx*d<=0&&far)v+=8;
                }
                if(c.a==1&&gr&&busy(q)<4)v-=7;
                if(c.a==1&&dx>1560&&q.vx*d>=0)v-=16;
                if((c.a==1||c.a==2)&&gr&&q.skill==2&&q.en>920&&q.scd<5&&busy(q)<5)v-=20;
                if(c.a==6)v-=22;
                if(c.a==3&&alarm)v+=3;
                if(gr&&q.skill==K_CHAIN&&q.en>=936&&q.scd<=10&&ay<1650&&dx>2150&&busy(q)<6){
                    if(c.a==5)v-=42;
                    if(c.a==0&&c.my==0&&dx>3400&&dx<5250)v+=12;
                }
                if(gr&&q.skill==K_COUNTER&&land(q)&&q.en>880&&q.scd<=6&&busy(q)<6&&ay<1550){
                    if(c.a==1||c.a==2)v-=32;
                    if(c.a==4&&dx<=1150)v+=19;
                }
                if(c.a==5&&q.st==S_SKILL&&q.skill==K_CHAIN&&c.mx==d)v+=10;
                if((c.a==1||c.a==2||c.a==4||c.a==6)&&checkmate&&busy(q)<=10)v-=150;
                if(q.skill==K_CHAIN&&q.en>930&&q.scd<5&&busy(q)<5&&ay<1500&&dx>1450&&(c.a==1||c.a==2||c.a==3))v-=22;
                if(c.a==0&&c.my==0&&gr&&!urgent&&c.mx==-d&&space(g,p,-d)>800&&dx<2850)v+=8;
                if(c.a==0&&c.my==0&&gr&&c.mx==d&&!urgent&&dx<2200&&busy(q)<4&&dy<1000)v-=10;
            }
            if(c.a==3)v-=.75f;
            if(c.a==7&&!fire&&p.skill==0&&free&&remaining>48){
                if(!q.dcd&&land(q)&&busy(q)<=10)v-=103;
                if(q.en>=2900||blinkable(q))v-=91;
            }
            if(c.a==7&&fire)v+=20;
            if(!spend(g,k)&&c.a==7)v-=SNIPE?125:92;
            if(foes>1&&ffa&&c.a==6&&p.en>2190&&nearby<2)v-=16;
            if(foes>1&&free&&q.hp>205){
                if(c.a==A_HEAVY&&c.my==0)v-=19;
                if(c.a==A_HEAVY&&c.my==1&&q.vy>0)v-=20;
                if(c.a==A_LIGHT&&busy(q)<5)v-=7;
                if(c.a==A_GUARD&&p.gd>350)v+=2;
                if(c.a==A_DASH)v+=2;
                if(c.a==A_LIGHT&&gr&&dy<900&&dx<=1295)v+=12;
                if(c.a==A_HEAVY&&c.my==1&&gr&&dy>=880&&dy<3150&&dx<1500)v+=12;
                if(c.a==A_THROW&&q.st==S_GUARD)v+=18;
                if(c.a==A_NONE&&c.my==-1&&q.y>=p.y-300&&p.plat>=0)v+=12;
            }
            if(lead<=0&&remaining<=19&&can_act(p)){
                if(c.a==1&&dx<=1300&&ay<1400&&remaining<9&&remaining>4)v+=68;
                if(c.a==4&&dx<=1000&&gr&&q.st==S_GUARD&&remaining>4)v+=90;
            }
            if(c.a==1&&p.hit==1&&p.st==S_L1)v+=4;
            if(v>best)best=v,pick=u;
        }
        return cand[pick];
    }

    // After an uppercut use the known knockdown trajectory to search for a second hit.
    bool juggle(const Game&g,int k,Cmd&out){
        const Player&p=g.p[I];const Player&q=g.p[k];const Config& cf=g.cf;
        if(q.st!=S_AIRHIT||!q.kd||q.inv>0||q.hp<=0||gap(p,q)>8500||p.st==S_SUPER)return false;
        if(foes>=2){
            for(int i=0;i<N;i++)if(i!=I&&i!=k&&g.alive(i)&&immunity(g.p[i])<8&&gap(g.p[i],p)<4000)return false;
        }
        bool rising=p.st==S_UPPER;
        if(rising&&(!p.hit||p.f<=cf.mv[M_UPPER].s+cf.mv[M_UPPER].a))return false;
        if(!rising&&!can_act(p))return false;
        int d=dir(q.x-p.x);int dx=iabs(q.x-p.x);
        float top=0;Cmd best;
        for(int jump: {0,1}){
            if(rising&&!jump)continue;
            if(jump&&(!rising&&(!land(p)&&p.jumps)))continue;
            for(int u:{0,d,-d}){
                if(hurry())break;
                Action a[6];Game b=g;
                for(int t=0;t<=15&&!b.over;t++){
                    if(b.p[k].st!=S_AIRHIT||!b.p[k].kd)break;
                    if(can_act(b.p[I])){
                        int f=dir(b.p[k].x-b.p[I].x);
                        bool gr=land(b.p[I]);
                        int ddy=b.p[k].y-b.p[I].y;
                        for(int z:{HEAVY,ANTI,JAB}){
                            if(!gr&&z==ANTI)continue;
                            if(gr&&z==JAB&&ddy>1750)continue;
                            for(int face:{f,-f}){
                                if(face!=f&&gap_x(b.p[k],b.p[I])>1450)continue;
                                Game r=b;
                                Cmd attack=mv(z,face);
                                int move=gr?(z==JAB?M_L1:z==ANTI?M_UPPER:M_HEAVY):z==JAB?M_AIRL:M_AIRH;
                                int lim=cf.mv[move].s+cf.mv[move].a;
                                for(int h=0;h<lim&&!r.over;h++){
                                    a[I]=h?Action{}:attack.out();r.step(a);
                                    if(r.p[k].hp<q.hp&&r.p[I].hit==1){
                                        float score=(q.hp-r.p[k].hp)-.61f*(h+t)-.65f*t;
                                        if(gr&&z==ANTI&&!r.p[k].inv)score+=6;
                                        if(r.p[k].hp<=0)score+=90;
                                        if(score>top){
                                            top=score;
                                            best=t==0?attack:Cmd{u,jump,0,u?u:d};
                                        }
                                        break;
                                    }
                                    if(r.p[k].st!=S_AIRHIT)break;
                                }
                            }
                        }
                    }
                    if(t==0&&!rising&&land(p)&&dx>2800&&q.vy<0)break;
                    if(t>6&&top>=60)break;
                    a[I]=Cmd{u,t?0:jump,0,u?u:d}.out();
                    b.step(a);
                }
            }
        }
        if(top>0){out=best;return true;}
        return false;
    }
    bool deliberate(const Game&g,int k,Cmd&out)const{
        auto&p=g.p[I];auto&q=g.p[k];
        int d=dir(q.x-p.x),dx=iabs(q.x-p.x),dy=q.y-p.y;
        auto use=[&](int a){out=mv(a,d);return true;};
        if(!land(p))return false;
        if((p.st==S_L1||p.st==S_L2)&&p.hit==1){
            if(q.st==S_BURST||q.inv>4||dx>1750||dy>2900)return use(WAIT);
            if(p.st==S_L1&&dx<=1290&&abs(dy)<1320&&q.en<=915)return use(JAB);
            if(dx<=1410&&dy>=-1180&&dy<=2900)return use(ANTI);
            return use(HEAVY);
        }
        if(!can_act(p)||g.invul(q)||immunity(q)>0)return false;
        if(q.st==S_AIRHIT&&q.kd)return false;
        if(q.st==S_SKILL&&q.skill==K_COUNTER&&g.stance(q)==1&&dx<=1100&&dy==0&&!q.tprot)return use(GRAB);
        if(q.st==S_SUPER&&q.skill==K_COUNTER&&g.stance(q))return false;
        bool risky=(q.st==S_SKILL||q.st==S_SUPER)&&q.sub<=1;
        int lock=busy(q);
        if(q.st==S_SKILL&&q.skill==K_CHAIN&&q.f>=8&&dx<1650)risky=false;
        if(is_attack(q.st)){
            auto&m=g.cf.mv[attack_move(q.st)];
            if(q.f<=m.s+m.a||q.hit)return false;
        }
        if(lock>=5&&abs(dy)<=1200&&!risky&&q.st!=S_DASH&&q.st!=S_GSTUN&&!burst(q)&&q.st!=S_JUMPSQ&&land(q)){
            if(lock>=7&&dx<=1450&&q.en>=865)return use(ANTI);
            if(dx<=1300)return use(JAB);
            if(dx<=1450&&lock>=7)return use(ANTI);
            if(dx<=1650&&lock>=11)return use(HEAVY);
            if(dx<=1300+200*(lock-5)&&dx<3100)return use(GO);
        }
        return false;
    }

    // Reach vulnerable fighters while two others occupy one another. No persistent identity.
    static constexpr int HUNT=1;
    static constexpr int HOLD=1;
    static constexpr int TRIGGER=208;
    int hunt=-1, huntUntil=-1, huntUrgency=0,weakest=0,nearby=0;
    void task(const Game&g){
        auto&p=g.p[I];weakest=50000;nearby=0;
        if(!ffa||foes<=1){hunt=-1;huntUrgency=0;return;}
        float top=-1e4f;int best=-1;
        for(int j=0;j<N;j++)if(j!=I&&g.alive(j)){
            const Player&r=g.p[j];
            int dist=gap(p,r);
            weakest=min(weakest,int(r.hp));
            if(dist<=3400&&immunity(r)<9)nearby++;
            int near=0;
            for(int z=0;z<N;z++)if(z!=j&&z!=I&&g.alive(z)&&gap(r,g.p[z])<3500)near++;
            float v=-.75f*r.hp-.008f*dist+near*45;
            if(r.hp<=TRIGGER)v+=108;
            if(r.hp<=128)v+=44;
            if(r.st==S_LOCKED||r.st==S_THROWN)v-=90;
            if(hunt==j&&T<=huntUntil)v+=38;
            if(v>top)top=v,best=j;
        }
        if(best<0||g.p[best].hp>440||!HUNT){hunt=-1;huntUrgency=0;return;}
        if(hunt!=best)huntUntil=T+45;
        hunt=best;huntUrgency=g.p[best].hp<=TRIGGER?3:g.p[best].hp<=295?2:1;
        if(p.hp<245&&huntUrgency<3)huntUrgency=0;
        if(p.en<2200&&p.hp<450)huntUrgency=0;
    }
    float huntScore(int x,int y,int mid,const Game&g,int tick)const{
        if(!huntUrgency||hunt<0||g.p[I].en+6*tick<2600)return 0;
        const Player&r=g.p[hunt];
        int dx=abs(int(x-r.x)),dy=abs(int(y-r.y)),d=dx+dy;
        int other=40000;
        for(int j=0;j<N;j++)if(j!=I&&g.alive(j)&&j!=hunt){
            auto&q=g.p[j];other=min(other,abs(x-int(q.x))+abs(y-int(q.y)));
        }
        float v=-max(0,d-4600)*.0020f-max(0,dx-5000)*.0051f;
        v-=min(5000,max(0,d-other))*.002f;
        if(d<other&&dx<6250)v+=6;
        if(dx<5600&&d<other&&dy>=2550)v+=3;
        return v*(huntUrgency==3?1.f:huntUrgency==2?.63f:.34f);
    }
    bool steal(const Game&g,Cmd&answer)const{
        auto&p=g.p[I];int z=g.nearest(I);
        if(!HUNT||z<0||!ffa||foes<=1||p.en<g.cf.en_max)return false;
        auto&r=g.p[z];int d=dir(r.x-p.x);
        int dx=iabs(p.x-r.x);
        if(r.hp>TRIGGER||immunity(r)>10||r.st==S_LOCKED||r.st==S_THROWN||r.st==S_DOWN||dx>6520)return false;
        if(r.st==S_AIRHIT&&r.kd&&r.vy<140)return false;
        if(r.st==S_AIRHIT&&!r.kd&&r.y<1200&&r.vy<0)return false;
        if(r.st==S_SUPER&&r.sub==3)return false;
        if(r.skill==K_COUNTER&&r.en>=945&&land(r)&&busy(r)<=10)return false;
        if(qThreat(g,z))return false;
        if(!can_act(p)&&!safeCancel(p))return false;
        if(r.hp<130||busy(r)>=9||!land(r)||r.dcd>9||r.en<2990){
            answer=mv(ULT,d);return true;
        }
        return false;
    }
    bool qThreat(const Game&g,int k)const{
        auto&q=g.p[k];return blinkable(q)&&can_act(q)&&q.hp>110;
    }
    bool spend(const Game&g,int k)const{
        if(hasTarget(g))return false;
        if(!ffa||foes<2||!HOLD||remaining<109||g.p[I].hp<=180)return true;
        int z=g.nearest(I);if(z<0)return true;
        auto&q=g.p[z];if(q.hp<=TRIGGER||nearby>=2)return true;
        if(weakest<=390)return false;
        if(HOLD==2)return g.p[I].hp<500;
        if(q.hp>=510&&T<=720)return true;
        return nearby&&q.hp<=325;
    }

    static constexpr int PROBE=23;
    static constexpr int STRIKE=17;
    static constexpr int PACE=1;
    int pressure=-1, nextFeint=-1;
    bool mirrorEnd(const Game&g,int k,Cmd&answer){
        const Player&p=g.p[I];const Player&q=g.p[k];
        if(!PACE||N!=2||p.skill!=K_BLINK||q.skill!=K_BLINK||T<1300||remaining>90)return false;
        if(p.en<g.cf.en_max||lead<0)return false;
        int dx=iabs(p.x-q.x),dy=q.y-p.y,d=dir(q.x-p.x),ay=abs(dy);
        if(burst(p)||immunity(q)>12||q.en<2900||q.st==S_SUPER)return false;
        if(safeCancel(p)&&pressure>=0&&p.hit&&remaining<=11&&remaining>=5){
            if(remaining<=10){answer=mv(ULT,d);return true;}
            answer={};return true;
        }
        if(!can_act(p)||lead>0||I<k||!land(p)||!land(q)||ay>1100)return false;
        if(remaining>PROBE||remaining<13)return false;
        if(q.st!=S_IDLE&&q.st!=S_GUARD)return false;
        if(remaining>STRIKE){answer=mv(dx>840?GO:BLOCK,d);return true;}
        if(dx<=1300&&remaining>=15){
            answer=mv(JAB,d);
            pressure=T;
            return true;
        }
        return false;
    }

    // Hold the third bar when opponents are busy damaging each other. A future slot
    // is useful even if an immediate Blink appears profitable at the current leaf.
    static constexpr int SNIPE=1;
    static constexpr int GRACE=245;
    static constexpr int DISTANT=1680;
    static constexpr int CLOSE_FFA=1;
    static constexpr int TARGETHP=235;
    bool hasTarget(const Game&g)const{
        if(!SNIPE||!ffa||foes<=1||remaining<85)return false;
        auto&p=g.p[I];
        if(p.en<2950||p.hp<190)return false;
        int j=g.nearest(I);
        if(j<0)return false;
        const Player&q=g.p[j];
        if(nearby>=2||gap(p,q)<DISTANT||q.hp<=TARGETHP)return false;
        if(q.en>=2950&&q.skill==K_BLINK)return false;
        return (weakest<=395||foes==3||HOLD==2)&&remaining>140;
    }
    bool finisher(const Game&g,Cmd&a){
        if(!SNIPE||!ffa||foes<=1)return false;
        const Player&p=g.p[I];int j=g.nearest(I);
        if(j<0||p.en<3000||(!can_act(p)&&!safeCancel(p)))return false;
        const Player&q=g.p[j];
        int d=dir(q.x-p.x);
        int dx=iabs(p.x-q.x);int imm=immunity(q);
        if(q.hp<=TRIGGER&&q.st==S_GETUP&&left(q)>=4&&dx<5700&&q.skill!=K_COUNTER){
            if(q.f>2)return false;
            a=mv(ULT,d);return true;
        }
        if(q.hp<=TRIGGER&&q.st==S_DOWN&&left(q)<=2&&dx<6450){
            a=mv(ULT,d);return true;
        }
        if(q.hp<=TRIGGER+30&&q.st==S_THROWING&&left(q)==10&&dx<6140){
            a=mv(ULT,d);return true;
        }
        if(q.hp<=GRACE&&(q.st==S_HIT||q.st==S_LAND||q.st==S_GSTUN||q.st==S_PULLED||q.st==S_AIRL)&&imm<=7&&dx<5650){
            if(!burst(q)&&q.en<2850&&(q.dcd>10||busy(q)>10||!land(q)||p.hp<=260)){
                a=mv(ULT,d);return true;
            }
        }
        return false;
    }
    bool safety(const Game&g,int k,Cmd&out)const{
        const Player&p=g.p[I];const Player&q=g.p[k];
        if(!CLOSE_FFA||N<3||!ffa||!can_act(p)||remaining<65)return false;
        if(foes==1&&p.hp>q.hp+28&&p.y>=q.y+3300&&land(q)&&land(p)&&p.plat>=0&&p.en<2900){
            if(q.skill==K_BLINK&&q.en>=2860)return false;
            auto&r=g.M().plats[p.plat];int mid=g.M().w/2;
            if(r.x0<mid&&r.x1>mid){
                int aim=iclamp(mid,r.x0+320,r.x1-320),dx=aim-p.x;
                out=mv(abs(dx)<200?WAIT:GO,dir(dx));return true;
            }
        }
        if(foes>=2&&p.plat>=0&&p.y-q.y>3100&&nearby==0&&p.hp>360&&p.en<2400){
            int mid=g.M().w/2;auto&r=g.M().plats[p.plat];
            if(r.x0<=mid-650&&r.x1>=mid+650){
                bool alone=true;
                for(int j=0;j<N;j++)if(j!=I&&g.alive(j)&&g.p[j].y>=p.y-2650)alone=false;
                if(alone){
                    int dx=mid-p.x;
                    out=mv(abs(dx)<200?WAIT:GO,dir(dx));return true;
                }
            }
        }
        return false;
    }

    // A committed through-dash is visible near its end; standing just outside a jab makes the
    // opponent commit to its recovery. Preserve the invulnerability of a late escape.
    static constexpr int COUNTERPLAY=1;
    static constexpr int VALLEY=1;
    static constexpr int SURGE=1;
    static constexpr int TOP=1;
    static constexpr int GROUND=1;
    static constexpr int FINISHER=1;
    static constexpr int DASHEDGE=1550;
    static constexpr int RESERVE=1;
    static constexpr int TRAP=1;
    static constexpr int NOBLIND=1;
    static constexpr int EDGEPLAY=1;
    static constexpr int HOLDTIME=4;
    int disengage=0;
    bool reaction(const Obs&o,const Game&g,int k,int dt,Cmd&a){
        auto&p=g.p[I];auto&q=g.p[k];
        int d=dir(q.x-p.x),dx=iabs(q.x-p.x),dy=q.y-p.y,ay=abs(dy);
        const Player&old=o.p[k];
        if(!can_act(p)||foes!=1||N>2||dt<4||q.st==S_SUPER||remaining<=13)return false;
        auto use=[&](int m,int way=0){a=mv(m,way?way:d);return true;};
        bool full=p.en>=g.cf.en_max;
        if(TRAP&&land(p)&&q.skill==K_BLINK&&q.en>=2800&&p.en<2900&&ay<=1250&&q.st==S_GETUP&&
            dx<=1260&&left(q)<=4&&remaining>25&&immunity(p)<4)return use(JAB);
        if(RESERVE&&q.skill==K_BLINK&&land(p)&&land(q)&&q.en>=2790&&p.en<2800&&lead>65&&ay<900&&dx<1620
           &&q.st<=S_GUARD&&p.dcd==0&&immunity(p)<=2&&remaining>18)
           return use(DIN,space(g,p,-d)>1800?-d:d);
        if(EDGEPLAY&&T>1200&&dx>=2050&&ay<1000&&q.skill==K_BLINK&&p.en<=2870&&land(p)&&land(q)&&lead>55&&q.st<=S_GUARD&&q.en<2800){
            if(dx>2200&&q.vx*d>=0&&q.f>=6&&p.dcd==0)return use(BACK);
        }
        if(q.skill==K_BLINK&&COUNTERPLAY&&land(p)&&ay<1150&&land(q)&&q.en<2900&&immunity(p)<4){
            if(old.st==S_DASH&&old.aux*d<=0&&old.f<=5&&dx<1990){
                if(q.st==S_DASH&&dx<1600&&space(g,p,-d)>1580)return use(BACK);
                if(dx>=DASHEDGE)return use(BACK);
                if(dx>=1240&&space(g,p,-d)>450)return use(BACK);
                if(dx<=1080&&old.f<=4&&q.tprot==0&&q.st!=S_THROW)return use(GRAB);
                if(dx<1340&&old.f<5&&q.st!=S_GUARD)return use(BLOCK);
            }
            if(q.st==S_GUARD&&q.tprot==0&&q.f>=HOLDTIME&&dx<=1060&&g.p[I].gd>=80&&
              (style[k].guard>=6||q.f>=10))return use(GRAB);
            if(q.st==S_SKILL&&q.sub==2&&q.skill==K_BLINK&&dx<=1300&&q.f<=9)return use(JAB);
            if(q.st==S_IDLE&&dx<=1270&&p.dcd>15&&q.dcd>=17&&style[k].jab>=2&&p.gd>=360)return use(BLOCK);
            if(dx>1630&&dx<3200&&q.st==S_IDLE&&d*q.vx<=0&&space(g,p,-d)>700&&q.dcd==0
                &&(dashes[k]>0||style[k].forward>60))return use(BACK);
        }
        if(GROUND&&land(p)&&q.skill==K_BLINK&&q.en<=2400&&q.st==S_IDLE&&land(q)&&dy==0&&
           dashes[k]>=1&&casts[k]==0&&leaps[k]<=1&&style[k].guard>6&&remaining>65){
            if(dx>2600&&dx<=5550&&space(g,p,-d)>350&&q.dcd<7&&q.vx*d<0)return use(BACK);
            if(p.en>=3000&&dx<4900&&q.dcd>10)return use(ULT);
            if(dx>=1600&&dx<=2450&&q.dcd>=15&&space(g,p,-d)>440&&q.vx*d<=0)return use(BACK);
        }
        if(VALLEY&&q.skill==K_CHAIN&&lead==0&&remaining>=14&&remaining<90&&full&&land(p)&&
                p.y>=6150&&land(q)&&dy<-4900&&q.en>=2900&&immunity(q)==0){
            if(remaining>=45&&p.plat>=0&&p.y>9000)return use(FALL,-d);
            if(remaining==30&&p.plat>=0&&p.y>5400&&p.y<=8800)return use(FALL,-d);
            if(remaining==17&&p.plat>=0&&p.y>4450)return use(FALL,-d);
            return use(WAIT);
        }
        if(SURGE&&remaining>37&&q.skill==K_RUSH&&p.en>=3000&&q.en<2850&&dx<=5980&&q.st==S_SKILL&&q.sub!=2&&q.f<16&&q.face*d<0&&ay<1750){
            return use(ULT);
        }
        if(TOP&&q.skill!=K_BLINK&&dy<-1800&&p.y>=4500&&p.en>=2080&&p.plat>=0&&lead>0&&q.st!=S_SKILL&&
            g.M().plats[p.plat].x0<g.xmax()&&g.M().plats[p.plat].x1>g.xmin()&&q.vy<=0&&remaining>30&&dx>=1550){
            auto&z=g.M().plats[p.plat];
            int center=g.M().w/2;
            if(z.x0<=center&&z.x1>=center&&ay>=3100&&land(q)){
                int aim=iclamp(center-d*900,z.x0+160,z.x1-160);
                if(abs(aim-p.x)>245)return use(GO,dir(aim-p.x));return use(WAIT);
            }
        }
        if(FINISHER&&remaining>21&&remaining<60&&q.skill!=K_BLINK&&q.skill!=K_COUNTER&&
            dy<=-2800&&q.hp==p.hp&&full&&land(p)&&land(q)&&dx<3500&&q.en<2700&&q.dcd==0&&
            dashes[k]>1&&p.plat>=0&&T-lastjump[k]>240){
            if(remaining==31&&ay<=4800)return use(FALL);
        }
        return false;
    }

    // Terrain preference for a single fighter holding off a team.
    static constexpr int FORT=1;
    static constexpr int AA=1;
    static constexpr int STAND=1;
    static constexpr int HOLDHP=230;
    static constexpr int MAXRANGE=1350;
    static constexpr int EDGE=490;
    static constexpr int CLIMB=1;
    static constexpr int SOLOSK=0;
    int refuge=-2;
    void findRefuge(const GameInfo&in){
        int mid=in.M().w/2;
        double best=0;
        int idx=0;
        for(auto &s:in.M().plats){
            double v=s.y+.1*imin(6400,s.x1-s.x0)-3.3*imax(0,imax(s.x0-mid,mid-s.x1));
            if(s.x0<=mid-1050&&s.x1>=mid+1050)v+=3100;
            if(v>best)best=v,refuge=idx;
            ++idx;
        }
    }
    int climber=-1;
    bool stepUp(const Game&g,int target,Cmd&answer){
        const auto&p=g.p[I];const auto&q=g.p[target];
        auto&a=g.M().plats[refuge];const auto&cf=g.cf;
        int center=(a.x0+a.x1)/2,near=dir(q.x-p.x),dx=abs(center-int(p.x)),ax=iabs(p.x-q.x);
        int dy=a.y-p.y,sep=gap(p,q);
        if(p.plat==refuge)return false;
        int start=space(g,p,near);
        if(land(p)){
            int h=p.y;int x=int(p.x);
            bool jumpOK=dy<=5160&&dx<=6600+(a.x1-a.x0)/2;
            int aim=center;
            if(!jumpOK){
                float best=-1e7f;
                for(auto&b:g.M().plats)if(b.y>h&&b.y<=h+5200&&b.x0<g.xmax()-10&&b.x1>g.xmin()+10){
                    int z=iclamp(center,b.x0+225,b.x1-225);
                    z=iclamp(z,g.xmin(),g.xmax());
                    float v=.5f*b.y-abs(z-center)-.39f*abs(z-x);
                    if(b.y>=a.y-5100)v+=3600;
                    if(abs(z-x)>7400)v-=4700;
                    if(b.y<=a.y-5600)v-=2100;
                    for(int j=0;j<N;j++)if(j!=I&&g.alive(j)){
                        auto&r=g.p[j];if(abs(int(b.y-r.y))<=1600&&abs(z-int(r.x))<2350)v-=1520;
                    }
                    if(v>best)best=v,aim=z;
                }
            }
            if(sep<=2100&&q.y-p.y<=1600&&immunity(q)<6&&!p.inv)return false;
            if(dx<900&&dy>5000&&p.plat==-1&&g.xmax()-g.xmin()<4000)aim=iclamp(center-near*1200,g.xmin(),g.xmax());
            climber=aim;
            int d=dir(aim-x);
            answer=abs(aim-x)>6900?mv(GO,d):Cmd{abs(aim-x)>450?d:0,1,0,near};
            return true;
        }
        bool onTrack=dy<=2050||p.vy>0&&dy<=2250+p.vy*p.vy/60;
        int aim=onTrack?center:climber;
        if(aim<0)aim=center;
        int steer=aim-int(p.x)-2*p.vx;
        bool need=dy>0||dx>2700||p.y<2500;
        bool jump=!p.jumps&&p.jt>=4&&p.vy<=41&&p.vy>=-410&&need&&(!onTrack?dy<=2750||p.y<2700:true);
        if(dy<=0&&p.x>=a.x0&&p.x<=a.x1)jump=false;
        if(sep<2200&&immunity(p)<4&&immunity(q)<=5&&q.y>=p.y-600&&q.y<=p.y+1500&&!jump)return false;
        answer={abs(steer)<260?0:dir(steer),jump?1:0,0,near};
        return true;
    }
    bool fortress(const Game&g,int k,int dt,Cmd&answer){
        if(!FORT||!solo||foes<2||refuge<0||dt<4||!can_act(g.p[I]))return false;
        const Player&p=g.p[I];auto&b=g.M().plats[refuge];
        auto cmd=[&](int a,int d){answer=mv(a,d);return true;};
        int d=dir(g.p[k].x-p.x),near=100000,tk=k,minhp=100000,threat=0,attacked=0,within=0;
        int score=0,intercept=k,meet=0;
        for(int j=0;j<N;j++)if(j!=I&&g.alive(j)&&immunity(g.p[j])<=6){
            auto&q=g.p[j];
            int dx=iabs(p.x-q.x),dy=q.y-p.y,dist=gap(p,q);
            if(dx<=2100&&abs(dy)<1800)within++;
            if(dist<near)near=dist,tk=j;
            minhp=min(minhp,int(q.hp));
            if(q.st==S_SKILL||q.st==S_SUPER)attacked++;
            if(is_attack(q.st)&&!q.hit&&dx<2500&&dy>-1700&&dy<3800)threat++;
            if(land(p)&&!land(q)&&q.st!=S_AIRHIT&&dy>-800&&dy<4550){
                int ex=iabs(q.x+q.vx*5-p.x),ey=dy+q.vy*5-450;
                int v=ex<=1350&&ey>=-580&&ey<=3100?17:0;
                if(q.st==S_SLAM&&dx<=1200)v+=26;
                if(dy>0&&dy<3000&&dx<=MAXRANGE&&q.vy<=80&&q.vy>=-500)v+=14;
                if(dy>250&&dy<2300&&dx<=1400&&q.vy>0&&q.vy<230)v+=9;
                if(q.vy>240&&dy>1400)v-=18;
                if(v>score)score=v,intercept=j,meet=dir(q.x+q.vx*5-p.x);
            }
        }
        auto&q=g.p[tk];
        int dx=iabs(p.x-q.x),dy=q.y-p.y;
        bool shelf=p.plat==refuge;
        if(p.en>=3000&&p.skill==K_BLINK){
            int t=g.nearest(I);
            if(t>=0&&immunity(g.p[t])<=7&&gap_x(p,g.p[t])<5800&&g.p[t].st!=S_AIRHIT&&
               (busy(g.p[t])>=10||t==tk&&near<2300||!land(g.p[t]))&&
               (g.p[t].hp<=HOLDHP||!shelf&&within>0||lead<0&&remaining<230))return cmd(ULT,d);
        }
        if(AA&&score>=18&&land(p)&&(!within||score>=30||within==1))return cmd(ANTI,meet);
        if(land(p)&&p.skill==K_COUNTER&&p.en>=1000&&!p.scd&&(score>=14||within>=2||threat>0)){
            return cmd(p.en==3000?ULT:SPECIAL,d);
        }
        if(remaining<116&&lead<=0)return false;
        if(!shelf){
            if(CLIMB&&p.y<=b.y+2400&&(!land(p)||near>2450||p.inv>2||immunity(q)>8)){
                if(q.st==S_SKILL&&q.skill==4&&abs(dy)<1800&&iabs(q.x-p.x)<5800)return false;
                if(stepUp(g,tk,answer))return true;
            }
            return false;
        }
        if(!STAND)return false;
        if(within<=1&&attacked&&abs(dy)<1800&&q.st==S_SKILL&&dx<2800)return false;
        if(threat&&abs(dy)<1200&&q.st!=S_THROW&&p.gd>250&&dx<1670&&dy<450&&immunity(p)<3)return cmd(BLOCK,dir(q.x-p.x));
        if(within&&near<2550)return false;
        if(score>=14&&AA>=2)return cmd(ANTI,meet);
        if(near<2050&&q.y<p.y-1300&&dx<1800&&q.vy>100)return cmd(ANTI,dir(q.x-p.x));
        if(near>2080){
            int lo=imax(b.x0+EDGE,g.xmin()),hi=imin(b.x1-EDGE,g.xmax()),center=(b.x0+b.x1)/2;
            if(lo>hi)return false;
            int want=center;
            if(q.y<p.y-1200&&abs(dy)>2500)want=iclamp(center-d*1050,lo,hi);
            else if(dx<2700)want=iclamp(p.x-d*300,lo,hi);
            int v=want-p.x;
            if(abs(v)>195)return cmd(GO,dir(v));
            if(p.gd>500&&abs(dy)<2200&&dx<3100)return cmd(BLOCK,d);
            return cmd(WAIT,d);
        }
        return false;
    }

    // The range and shape of the last platform matter when both players wait.
    static constexpr int HIGHCONTROL=1;
    static constexpr int BAIT_AT=21;
    int dashes[6]={},leaps[6]={},casts[6]={},blows[6]={},stride[6]={},lastjump[6]={},firstX[6]={},poke[6]={};
    int zoneExit=-500;
    void track(const Obs&o){
        for(int j=0;j<N;j++){
            auto&p=o.p[j];
            if(T==0)firstX[j]=p.x;
            if(T<=DE)continue;
            const Player&z=hist[(T-1)%16].p[j];
            if(p.st==S_DASH&&z.st!=S_DASH)dashes[j]++;
            if(p.st==S_JUMPSQ&&z.st!=S_JUMPSQ)leaps[j]++,lastjump[j]=T;
            if(p.st==S_SKILL&&z.st!=S_SKILL)casts[j]++;
            if((is_attack(p.st)||p.st==S_THROW)&&p.st!=z.st)blows[j]++;
            if(p.st==S_IDLE&&p.vx)stride[j]++;
            if(p.st==S_SUPER&&p.st!=z.st)poke[j]++;
        }
    }
    bool intercept(const Game&g,int k,Cmd&a){
        const Player&p=g.p[I];const Player&q=g.p[k];
        int dx=iabs(p.x-q.x),d=dir(q.x-p.x),dy=q.y-p.y,ay=abs(dy);
        int dist=dx+ay;
        auto move=[&](int m,int side=0){a=mv(m,side?side:d);return true;};
        if(!can_act(p))return false;
        bool nearEnd=remaining<350,won=lead>=1,full=p.en>=g.cf.en_max;
        if(foes==1&&remaining<17&&won&&full&&q.st!=S_SUPER&&remaining<=10)return move(ULT);
        if(foes==1&&remaining<=12&&full&&lead==0&&q.skill==K_BLINK&&q.en>=2900&&I>k&&dx<6000&&
           dashes[k]+leaps[k]+blows[k]+casts[k]+poke[k]==0&&stride[k]<4&&remaining==11)return move(ULT);
        if(foes==1&&q.skill==K_BLINK&&lead>=0&&dx<=6200&&full&&blows[k]+casts[k]+leaps[k]+dashes[k]+poke[k]==0&&T>700&&stride[k]<4)return move(ULT);
        if(foes==1&&q.skill==K_BLINK&&p.en>=2970&&q.en>=2920&&dx<6900&&q.st!=S_SUPER&&lead==0&&remaining<27&&remaining>=12){
            if(dx>1540&&ay<=1500&&land(p))return move(BACK);
            return move(land(p)?BLOCK:WAIT);
        }
        if(!HIGHCONTROL||besiege||remaining<=12||foes>1||q.skill==K_BLINK||q.st==S_SUPER)return false;
        if(foes==1&&p.en==3000&&lead>=0&&q.skill==K_CHAIN&&remaining<=34&&remaining>=12&&dy<=-1900){
            if(lead==0&&remaining==12)return move(land(p)?BLOCK:WAIT);
            if(lead==0&&land(p)&&remaining==BAIT_AT&&ay>=3600&&ay<6300)return move(FALL);
            if(lead==0&&!land(p)&&p.vy<0&&ay<1900&&remaining<=13)return move(ULT);
            return move(WAIT);
        }
        if(land(p)&&p.plat>=0&&p.y>=3300&&dy<=-2400&&land(q)&&p.en>1250&&dx<=6400){
            auto &s=g.M().plats[p.plat];int mid=g.M().w/2;
            if(q.skill==K_CHAIN&&remaining<=BAIT_AT&&lead==0&&full&&ay<6450){
                if(remaining>14&&ay<4150)return move(FALL);
                return move(WAIT);
            }
            if(s.x0<=mid&&mid<=s.x1&&(lead>=0||remaining>150)){
                int goal=iclamp(mid-d*min(800,int(s.x1-s.x0)/4),s.x0+125,s.x1-125);
                if(q.skill==K_CHAIN&&ay<=3300&&dx<2000&&space(g,p,-d)>500&&stride[k]>0)return false;
                if(T>1200&&ay<3500&&q.skill==K_CHAIN&&q.vx*d<0&&dx<1200)return move(JUMP,-d);
                if(iabs(p.x-goal)>180)return move(GO,dir(goal-p.x));
                return move(WAIT);
            }
        }
        if(lead>0&&dx+ay>2000&&remaining<65&&q.st!=S_SKILL&&q.st!=S_DASH&&ay>2050){
            if(dy>=2050&&dy<3400&&dx<1300&&q.vy<0)return false;
            if(p.plat>=0||land(p))return move(WAIT);
            if(!p.jumps&&p.jt>=5&&p.vy<0&&dy<0)return move(JUMP,-d);
        }
        if(full&&lead>=0&&foes==1&&dx<5900&&dy<-3450&&q.st==S_IDLE&&
            (q.vy>=-150||q.y<=1000)&&T>=600&&remaining>=55){
            if(land(p)&&p.plat>=0&&ay>3550)return move(WAIT);
            if(lead>0&&q.en>=2680&&q.skill==4&&dy<-4150&&p.vy>-175)return move(WAIT);
        }
        return false;
    }

    // Snow line: platform search with re-planning, punish windows, and a dedicated endgame.
    static constexpr int HEIGHT=1;
    static constexpr int DELAYBREAK=1;
    static constexpr bool AIRCHASE=true;
    int takeoff=-500, follow=-1, jumpSide=0, reserved=-1, enemyLast=0, early=0,runUntil=0;
    Cmd running{};
    bool okFlight(const Player&q)const{
        return q.skill!=K_BLINK||q.en<2500||lead<-80||remaining<45;
    }
    // Landing evaluation for a family of ballistic routes, including walking off edges.
    Cmd route(const Game&g,int k,bool high)const{
        auto &p=g.p[I];auto &q=g.p[k];const auto&cf=g.cf;
        int d=dir(q.x-p.x),dx=iabs(q.x-p.x),ay=iabs(p.y-q.y);
        bool air=!land(p),race=lead<0&&foes==1&&remaining<190;
        int aim=high?11100:0;
        if(q.skill==K_BLINK&&q.en>2550&&foes==1&&lead<=0)aim=0;
        float best=-1e8f;Cmd answer=mv(WAIT,d);
        auto tryPath=[&](int mx,int my,int turn,int mx2,int jump){
            int x=p.x,y=p.y,vx=p.vx,vy=p.vy,plat=p.plat,ignore=p.dropk,ign=p.dropt;
            bool can2=!p.jumps;int jt=p.jt;
            int squat=0,landlag=0;
            if(my==1){
                if(air)vy=cf.jump2_v,can2=false;
                else squat=cf.jump_pre;
            }else if(my==-1){ignore=plat;ign=cf.drop_t;plat=-2;vy=0;--y;jt=0;}
            float v=0;int maxT=44;
            for(int t=1;t<=maxT;t++){
                int m=t<=turn?mx:mx2;
                if(squat){
                    if(--squat)continue;
                    else plat=-2,vy=cf.jump_v,vx=mx*cf.air_v,jt=0,can2=true;
                }
                if(plat==-2){
                    if(t==jump&&can2&&jt>=cf.jump2_gap)vy=cf.jump2_v,can2=false;
                    vx+=iclamp(m*cf.air_v-vx,-cf.air_acc,cf.air_acc);
                    vy=max(int(-cf.fall_max),vy-int(cf.grav));jt++;
                }else {vx=landlag?0:m*cf.walk_v;vy=0;if(landlag)landlag--;}
                int lo=shrink_lo(cf,g.M().w,T+t)+cf.half_w;
                x=iclamp(x+vx,lo,g.M().w-lo);
                int py=y;y+=vy;
                if(y>g.M().h-cf.body_h)y=g.M().h-cf.body_h,vy=0;
                if(plat>=0){
                    auto&f=g.M().plats[plat];
                    if(x<f.x0||x>f.x1)plat=-2,jt=0,can2=true;
                }
                if(plat==-2&&vy<=0){
                    int a=y<=0?-1:-2,by=y<=0?0:-1000;
                    for(int ii=0;ii<(int)g.M().plats.size();ii++){
                        auto&b=g.M().plats[ii];
                        if(ii==ignore&&ign>t)continue;
                        if(x>=b.x0&&x<=b.x1&&b.y<=py&&b.y>=y&&b.y>by)a=ii,by=b.y;
                    }
                    if(a>=-1)y=by,vy=0,plat=a,landlag=cf.jump_land;
                }
                if(t!=6&&t!=11&&t!=17&&t!=24&&t!=33&&t!=maxT)continue;
                float sc=0;int near=40000,nl=0,nr=0;
                for(int j=0;j<N;j++)if(j!=I&&g.alive(j)){
                    auto&b=g.p[j];
                    int xx=iclamp(b.x+b.vx*min(8,t),lo,g.M().w-lo), yy=b.y;
                    if(!land(b))yy=max(0,int(yy+b.vy*min(8,t)-cf.grav*min(8,t)*min(8,t)/2));
                    int dy=y-yy,ax=abs(x-xx),ad=abs(dy);
                    int dist=ax+min(7500,ad)*14/10;
                    bool risk=immunity(b)<t+5;
                    near=min(near,dist);
                    if(dist<3000&&risk){if(xx<x)nl++;else nr++;}
                    if(ad<1900&&risk){
                        sc-=max(0,3400-ax)*.009f;
                        if(b.skill==K_CHAIN&&b.en+t*cf.en_tick>=cf.en_bar&&b.scd<t+6){
                            sc-=max(0,11000-ax)*.0014f;
                            if(ax<3000||plat==-2||p.dcd>t)sc-=22;
                        }
                        if(b.skill==K_RUSH||b.skill==K_WAVE)sc-=max(0,7400-ax)*.0011f;
                    }
                    if(plat==-2&&land(b)&&dy>0&&dy<3200&&ax<2000&&risk)sc-=22;
                    if(b.en>2600&&b.skill==K_BLINK&&ax<7300&&plat==-2&&!blinkable(p)&&p.en<2850)sc-=28;
                    if(plat>=-1&&dy<=-2000&&ad<=3850&&ax<2200&&b.skill!=4)sc+=3;
                    if(j==k){
                        if(race){
                            if(p.en+remaining*6>=3000)sc-=max(0,ax-3950)*.006f;
                            else sc-=.009f*dist;
                        }else if(p.en>=2600&&lead<=0)sc-=max(0,ax-4880)*.005f;
                    }
                }
                if(nl&&nr)sc-=14;
                sc+=huntScore(x,y,int(g.M().w/2),g,t)*(SNIPE?1.8f:1.f);
                if(!race)sc+=min(7900,near)*.0027f;
                if(plat!=-2){
                    sc+=6+(t==maxT?4:0);
                    if(plat>=0){
                        auto&b=g.M().plats[plat];
                        sc+=min(1400,int(min(x-b.x0,b.x1-x)))*.0022f;
                    }
                }
                sc+=min(2600,int(imin(x-lo,g.M().w-lo-x)))*.0008f;
                if(high&&!race){
                    sc+=min(11000,y)*.0019f;
                    if(plat>=0&&y>=3600){
                        int mid=g.M().w/2;
                        const auto&f=g.M().plats[plat];
                        if(f.x0<=mid&&f.x1>=mid)sc+=7.0f;
                        sc+=min(5.f,max(0,9500-abs(x-mid))*.00055f);
                    }
                }
                if(!high&&plat==-1)sc+=3;
                if(high&&y<=0&&t>=24)sc-=2;
                v+=sc*(t==maxT?1.35f:1.f);
            }
            if(mx==0&&my==0)v+=.65f;
            if(my&&!air)v-=3;
            if(air&&my==1)v-=.55f;
            if(v>best)best=v,answer={mx,my,0,mx?mx:d};
        };
        for(int x:{0,-d,d}){
            for(int m:{0,1,-1}){
                if(m==1&&air&&(p.jumps||p.jt<cf.jump2_gap))continue;
                if(m==-1&&p.plat<0)continue;
                tryPath(x,m,44,x,-1);
                tryPath(x,m,11,0,-1);
                if(m==1&&!air){
                    for(int count:{13,17}){
                        tryPath(x,m,44,x,count);
                        tryPath(x,m,18,0,count);
                        tryPath(x,m,9,-x,count);
                    }
                }
                if(m==0&&air&&!p.jumps)tryPath(x,m,18,0,iclamp(p.vy/cf.grav,1,13));
                if(x)tryPath(x,m,14,-x,-1);
            }
        }
        return answer;
    }
    // The last second of an equal-health standoff is a short, finite game.
    // A regular action can land before a reactive dash, but a late commitment
    // can also leave no time for a second attempt. Pick a plan once per standoff.
    int closePlan=0;
    bool lastBeat(const Obs&o,const Game&g,int k,Cmd&out){
        const Player&p=g.p[I];const Player&q=o.p[k];
        if(N!=2||remaining>125||remaining<11||p.skill!=K_BLINK||p.hp!=q.hp||
           p.en<g.cf.en_max||q.en<2900||immunity(q)>8||q.st==S_SUPER||p.st==S_HIT)return false;
        int d=dir(q.x-p.x),h=q.y-p.y,dx=iabs(p.x-q.x);
        if(dx>4900)return false;
        auto play=[&](int a,int side=0){out=mv(a,side?side:d);return true;};
        if(!closePlan&&land(p)&&land(q)&&can_act(p)){
            if(q.skill==K_CHAIN&&p.plat>=0&&q.st==S_IDLE&&h<=-6150){
                if(h<=-9000)closePlan=1;
                else if(h>=-7350)closePlan=2;
            }
            if(q.skill==K_BLINK&&remaining<=74&&q.f>75&&(q.st==S_IDLE||q.st==S_GUARD)){
                if(iabs(h)<850&&dx>=1950&&I>k)closePlan=3;
                if(h<=-3400&&h>=-5200&&p.plat>=0)closePlan=I<k?4:5;
                if(h>=3500&&h<=5000&&q.st==S_GUARD)closePlan=7;
            }
        }
        if(!closePlan)return false;
        if(remaining==11){
            if(can_act(p)||safeCancel(p))return play(ULT);
            return false;
        }
        if(closePlan<=2){
            if(q.st==S_SKILL||q.st==S_DASH||q.st==S_UPPER)return false;
            int go=closePlan==1?32:25;
            if(remaining==go&&p.plat>=0){out={0,-1,0,d};return true;}
            if(remaining>=go&&h>-4000)return false;
            return play(WAIT);
        }
        if(closePlan==3){
            if(remaining>24)return play(WAIT);
            if(remaining>19)return play(dx>840?GO:WAIT);
            if(remaining==19&&dx<=1400&&land(p)){pressure=T;return play(ANTI);}
            if(p.st==S_UPPER&&p.hit)return false;
            return false;
        }
        if(closePlan==4)return play(WAIT);
        if(closePlan==5){
            if(remaining==34)return play(FALL);
            if(remaining<34&&dx>850&&land(q))return play(GO);
            return play(WAIT);
        }
        if(closePlan==7){
            if(remaining>67)return play(WAIT);
            if(remaining==67||remaining==51){out={0,1,0,d};return true;}
            if(remaining>=28){
                if(land(p)&&iabs(h)<=550&&dx<1050&&q.st==S_GUARD&&can_act(p))return play(GRAB);
                if(dx>980)return play(GO);
                return play(WAIT);
            }
        }
        return false;
    }

    // When a single other player has survived, the rank bonus may not
    // cover their previous kills. Spend part of a large health lead to pursue.
    bool pursuit(const Game&g,int k,int dt,Cmd&answer)const{
        const auto&p=g.p[I];const auto&q=g.p[k];
        if(!ffa||N!=4||foes!=1||remaining<14||p.hp<q.hp+215||p.hp<=380||
           q.hp>575||q.st==S_KO||p.skill!=K_BLINK||q.st==S_SUPER||dt<7)return false;
        int d=dir(q.x-p.x),dx=iabs(q.x-p.x),dy=p.y-q.y,ay=abs(dy);
        if(dx>6850||burst(p))return false;
        auto use=[&](int m){answer=mv(m,d);return true;};
        if(p.en>=3000&&(can_act(p)||safeCancel(p))){
            bool vulnerable=q.skill!=K_COUNTER||q.en<920||q.scd>=12;
            if(dx<5800&&q.hp<=275&&vulnerable){
                if(q.st==S_DOWN&&left(q)<=2)return use(ULT);
                if(q.st==S_GETUP&&q.f<=2)return use(ULT);
                if(immunity(q)<9&&q.st!=S_GETUP&&q.st!=S_DOWN&&q.st!=S_THROWN&&
                   q.st!=S_LOCKED&&q.st!=S_AIRHIT&&!burst(q)){
                    if(q.st==S_JUMPSQ||busy(q)>10||q.dcd>=11||
                       (!land(q)&&q.vy>-130)||q.hp<=55||remaining<=54)
                        return use(ULT);
                }
            }
        }
        if(!can_act(p)||q.skill==K_BLINK&&q.en>2860||q.skill==K_CHAIN&&q.en>2750&&lead<385||
           p.hp<q.hp+310||q.st==S_SKILL||q.st==S_UPPER||remaining<32)return false;
        if(dy>=2800&&p.plat>=0&&land(q)){
            if(dx>2000)return use(GO);
            answer={0,-1,0,d};return true;
        }
        if(ay>=2000&&!land(p)&&dy>0&&q.vy<165){
            answer={dx>790?d:0,0,0,d};return true;
        }
        if(land(p)&&dy<-2100&&land(q)&&q.skill!=K_CHAIN){
            if(dx>=2750)return use(GO);
            answer={dx>1150?d:0,1,0,d};return true;
        }
        if(dy<-1750&&!land(p)&&q.skill!=K_CHAIN){
            bool j=p.vy<90&&p.vy>=-140&&!p.jumps&&p.jt>=4;
            answer={dx>1020?d:0,j?1:0,0,d};return true;
        }
        if(ay<1150&&dx>2450&&land(p)&&land(q)&&q.skill!=K_CHAIN&&q.st<=S_GUARD)return use(GO);
        return false;
    }

    // With a life lead, use reachable shelves near the shrinking centre to
    // break the line of a chain. Finish the jump before looking for a punish.
    int crestUntil=-1,crestX=0,crestY=0;
    bool keepEdge(const Game&g,int k,int dt,Cmd&out){
        if(N!=2||lead<121||remaining<18||dt<=4)return false;
        const auto &p=g.p[I],&q=g.p[k];
        if(p.skill!=K_BLINK||!can_act(p)||q.st==S_SUPER||q.st==S_SKILL)return false;
        int d=dir(q.x-p.x),dy=p.y-q.y,dx=iabs(p.x-q.x),mid=g.M().w/2;
        if(q.skill==K_BLINK&&p.en<1540&&q.en<2100&&remaining<=590&&land(p)&&land(q)
           &&dy<=-3400&&q.plat>=0&&dx<=3500){
            out=mv(dx<1980&&space(g,p,-d)>200?BACK:WAIT,d);return true;
        }
        if(q.skill!=K_CHAIN||q.y>700||!land(q))return false;
        if(!land(p)&&T<=crestUntil){
            int dest=crestX-p.x,delta=crestY-p.y;
            int steer=dest-2*p.vx;
            bool jump=!p.jumps&&p.jt>=4&&p.vy<100&&p.vy>-250&&
                    (delta>-370||abs(dest)>2500);
            out={abs(steer)<=145?0:dir(steer),jump?1:0,0,d};return true;
        }
        if(dy>=3300&&p.plat>=0){
            const auto&s=g.M().plats[p.plat];
            if(s.x0<=mid&&s.x1>=mid){
                int target=iclamp(mid-d*750,s.x0+150,s.x1-150);
                out=mv(iabs(p.x-target)>245?GO:WAIT,dir(target-p.x));return true;
            }
        }
        if(dy>=2000&&dy<=3100&&p.plat>=0&&remaining>110&&T>450&&p.en<2350){
            for(const auto&s:g.M().plats)if(s.x0<mid-350&&s.x1>mid+350&&s.y-p.y>1300&&s.y-p.y<=4750){
                int dest=iclamp(p.x,s.x0+335,s.x1-335);
                if(iabs(p.x-dest)>7120)continue;
                crestUntil=T+52;crestX=dest;crestY=s.y;
                out={dir(dest-p.x),1,0,d};return true;
            }
        }
        return false;
    }

    Cmd selectMove(const Obs&o,const Game&b,const Game&g,int k){
        auto&p=g.p[I];auto&q=g.p[k];
        int dx=iabs(p.x-q.x),dy=q.y-p.y,ad=abs(dy),d=dir(q.x-p.x);
        int from=1,dt=danger(g,I,from);
        task(g);
        Cmd finish;
        if(lastBeat(o,g,k,finish))return finish;
        if(keepEdge(g,k,dt,finish))return finish;
        if(finisher(g,finish)||steal(g,finish))return finish;
        if(pursuit(g,k,dt,finish))return finish;
        if(dt>4&&safety(g,k,finish))return finish;
        if(AIRCHASE&&q.st==S_AIRHIT&&q.kd&&(can_act(p)||(p.st==S_UPPER&&p.hit==1))){
            Cmd answer;if(juggle(g,k,answer))return answer;
        }
        if(p.st==S_UPPER&&p.hit==1)return {};
        if(foes==1&&dt>5&&p.inv>=0&&q.st!=S_KO){
            Cmd answer;if(deliberate(g,k,answer))return answer;
        }
        Cmd special;if(fortress(g,k,dt,special))return special;if(reaction(o,g,k,dt,special))return special;
        if(mirrorEnd(g,k,special))return special;
        if(dt>4&&intercept(g,k,special))return special;
        if(burst(p)&&DELAYBREAK&&foes==1){
            if(p.st==S_HIT&&p.f<4&&p.combo==1&&p.hp>90)return {};
            if(p.st==S_PULLED&&(!p.sub||frames_left(p)>15)&&p.hp>60)return {};
            return mv(ESC,d);
        }
        if(foes==1&&p.en>=gi->cf.en_max&&remaining<=12&&can_act(p)&&q.skill==K_BLINK&&I>k&&lead==0&&dx<6000){
            if(remaining<=4&&dodgeable(p))return mv(DIN,d);
            if(remaining<=5&&blinkable(p))return mv(SPECIAL,d);
            if(q.st==S_SUPER&&q.f>=8&&11-q.f<=3)return evade(g,I,d,11-q.f);
            return land(p)?mv(BLOCK,d):mv(WAIT,d);
        }
        if(foes==1&&q.skill!=K_BLINK&&can_act(p)&&p.en==3000&&dt>4&&remaining>12&&lead>=0&&ad>=2000&&p.y>q.y&&q.vy==0&&land(q)){
            if(land(p)&&ad>=3800&&dx<=5600&&p.plat>=0){
                const auto& shelf=g.M().plats[p.plat];
                int center=int(g.M().w/2);
                if(center>=shelf.x0&&center<=shelf.x1){
                    if(remaining<=BAIT_AT&&remaining>14&&ad<6600&&lead==0&&q.skill==K_CHAIN)return mv(FALL,d);
                    if(dx<2200&&ad<3600&&space(g,p,-d)>600)return mv(BACK,d);
                    if(iabs(p.x-center)>400)return mv(GO,dir(center-p.x));
                    return mv(WAIT,d);
                }
            }
        }
        if(HEIGHT&&can_act(p)&&!besiege&&dt>4&&remaining>12){
            bool risky=(q.st==S_SKILL||q.st==S_SUPER)&&q.sub<2&&ad<1900&&dx<10000;
            bool far=(dx>3000||ad>3300||(dy<-1800&&dx>1800)||(dy>=2150&&land(q)&&land(p)&&ad>=2100));
            if(!risky&&far&&(!spend(g,k)||!shouldUlt(g,I,k))&&okFlight(q)&&!(q.st==S_SKILL&&q.skill==0)){
                bool room=foes>1||q.skill==4||q.skill==3||q.skill==1||lead>70;
                if(q.skill==4&&p.en==3000&&ad>=1900&&foes==1&&lead>=0&&p.y>q.y&&remaining>=145)room=true;
                if(room&&(lead>=0||remaining>190||p.en+remaining*6>=3000)){
                    if(T<runUntil&&huntUrgency<3)return running;
                    auto a=route(g,k,true);
                    runUntil=T+3;
                    running={a.mx,0,0,a.d};
                    return a;
                }
            }
        }
        return fightNow(o,b,g,k);
    }

    Action decide(const Obs&o){
        start=Time::now();T=o.t; remaining=int(gi->cf.steps)-T;
        hist[T%16]=o;track(o);const Player&p=o.me();
        int mine=0,other=0;foes=0;
        for(int j=0;j<N;j++){
            if(!ally(j)){
                if(o.alive(j))foes++;
                if(T>DE)style[j].update(o.p[j],hist[(T-1)%16].p[j],hist[(T-DE-1)%16].me());
                if(ffa)other=max(other,int(o.p[j].hp));else other+=int(o.p[j].hp);
            }else mine+=int(o.p[j].hp);
        }
        lead=mine-other;
        Cmd c{};
        if(foes&&(active(p)||p.st==S_UPPER)){
            Game b=frame(o),g=b;rewindPlay(g,o);int k=choose(g,I);
            if(k<0)k=o.nearest();
            if(k>=0){tgt=k;c=selectMove(o,b,g,k);}
        }
        past[T%16]=c;Action a=c.out();
        if(teamplay&&tgt>=0)a.msg={c.a==3?4:c.a==5?2:1,0,tgt};
        if(T==0){
            a.say=solo?"一起上吧，雪要停了。":"来，借我六帧。";
            a.last_words="这一步，算漏了。";a.victory="雪落无声，胜负已分。";
        }else if(c.a==7)a.say="一念，千山雪。";
        else if(p.hit==1)a.say="听见了。";
        return a;
    }
};
}
FIGHT_MAIN(snow::Bot)
