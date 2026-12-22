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
