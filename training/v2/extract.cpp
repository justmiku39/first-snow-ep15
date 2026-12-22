#include "features2.h"
#include <random>
#include <iostream>
#include <cstdio>
#include <string>
#include <fstream>
using namespace snow;
using namespace std;
struct Row { Player p[6]; int command[6][4]={}; };
int number(const char*&s){while(*s==' '||*s=='|') ++s;int f=*s=='-'?-1:1;if(f<0)s++;int a=0;while(*s>='0'&&*s<='9')a=a*10+*s++-'0';return a*f;}
int main(int argc,char**argv){
    FILE*out=fopen(argv[1],"wb");string path,line;long long count=0; Config c;
    mt19937 rgen(67943);
    while(getline(cin,path)){
        int me=path[0]-'0'; path.erase(0,2);
        ifstream f(path);if(!f)throw runtime_error("missing replay");
        int n=2,w=32000; vector<Row> v; v.reserve(1802);
        while(getline(f,line)){
            if(line.rfind("FIELD ",0)==0) w=atoi(line.c_str()+6);
            if(line.rfind("PLAYERS ",0)==0)n=atoi(line.c_str()+8);
            if(line.size()<2||line[1]!=' '||(line[0]!='S'&&line[0]!='A'))continue;
            const char*s=line.c_str()+2;int t=number(s);if(t>=int(v.size()))v.resize(t+1);
            if(line[0]=='S'){for(int i=0;i<n;i++){i64 z[30];for(auto& a:z)a=number(s);set_player_fields(v[t].p[i],z);}}
            else for(int i=0;i<n;i++)for(auto&a:v[t].command[i])a=number(s);
        }
        int end=int(v.size())-1;
        for(int t=0;t<end-6;t++)for(int i=0;i<n;i++){
            int j=-1;auto&p=v[t].p[i];if(p.hp<=0)continue;
            for(int k=0;k<n;k++) if(k!=i&&v[t].p[k].hp>0&&(j<0||gap(p,v[t].p[k])<gap(p,v[t].p[j])))j=k;
            if(j<0)continue;
            auto&q=v[t].p[j];
            const int distance=gap(p,q);
            int rate=distance<2850?42:distance<5200?21:distance<8600?9:3;
            if(!can_act(p)&&!burst(p)&&!p.hit)rate/=2;
            if(p.st==S_IDLE&&p.f>60&&q.st==S_IDLE&&q.f>60)rate/=3;
            if(n>2&&i!=me)rate/=2;
            if(t>1772)rate+=10;
            if((int)(rgen()%100)>=rate)continue;
            int d=dir(q.x-p.x),lo=shrink_lo(c,w,t)+350;
            float x[EXT+16]={}; int last=max(0,t-6);
            extra(x,p,q,v[last].p[i],v[last].p[j],v[t+6].p[j],t,n,lo,w-lo);float*z=x+EXT;
            int a=WAIT,at=6,mx=0,g=0,open=0;
            for(int h=0;h<6;h++){
                auto&u=v[t+h].p[i];auto&b=v[t+h].command[i];
                if(!can_act(u)&&!burst(u)&&!(is_attack(u.st)&&u.hit))continue;
                ++open;
                int m=b[0]*d,my=b[1],act=b[2];
                if(act==A_GUARD){g++;continue;}
                if(act==A_NONE&&!my){mx+=m;continue;}
                if(act==A_NONE)a=my>0?JUMP:FALL;
                if(act==A_LIGHT)a=JAB;
                if(act==A_HEAVY)a=my>0?ANTI:my<0?SLAM:HEAVY;
                if(act==A_THROW)a=GRAB;
                if(act==A_DASH)a=m>=0?DIN:DOUT;
                if(act==A_SKILL)a=SPECIAL;
                if(act==A_SUPER)a=ULT;
                if(act==A_BURST)a=ESC;
                at=h;break;
            }
            if(a==WAIT)a=g>1?BLOCK:mx>0?GO:mx<0?BACK:WAIT;
            z[0]=a;z[1]=at;z[2]=open>0;z[3]=n;
            for(int h=0;h<3;h++){
                auto&r=v[min(end,t+(h==0?8:h==1?21:38))];
                z[4+h*2]=float(p.hp-r.p[i].hp)/150; z[5+h*2]=float(q.hp-r.p[j].hp)/150;
            }
            z[10]=int(v[t+6].p[i].x-p.x)*d*.001f;z[11]=int(v[t+6].p[i].y-p.y)*.001f;
            z[12]=i==me;z[13]=j==me;
            z[14]=v[t+6].p[i].st; z[15]=v[t+6].p[i].f;
            int8_t weights[EXT];for(int l=0;l<EXT;l++)weights[l]=int8_t(lround(cut(x[l])*127.f));
            fwrite(weights,1,EXT,out);fwrite(z,sizeof(float),16,out);count++;
        }
    }
    fclose(out);cout<<count<<" samples\n";
}
