#include "features.h"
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
