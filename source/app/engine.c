/* HUNT dev 2. Two interacting lagged clocks and phase-following pairs.
 * DSP state is private to the 256-frame render interrupt. The foreground
 * publishes ctl and reads meters with interrupts masked only for the copy. */
#include "hunt.h"
#include "bugmath.h"
#ifdef PLAT_HOST
#include <string.h>
#else
extern void *memset(void *,int,unsigned);
#endif
HInput ctl;
HView meters;
#define P ctl.p
#define V(i) (P.v[i])
#define FS 44100
#define TWO_PI 6.28318530718f
#define N 2048
#define CONTROL 16
#define PERIOD (16.f/44100.f)
static float table[N+1];
static float clip(float x,float a,float b){return x<a?a:x>b?b:x;}
static float sat(float x){return x/(1.f+.56f*fm_fabsf(x));}
static float sine(float p){
    if(p>=1.f)p-=1.f;
    float x=p*N;int i=(int)x;
    return table[i]+(x-i)*(table[i+1]-table[i]);
}
static float wrap(float x){return x>=1?x-1:x<0?x+1:x;}
static float hz(float m){return 440.f*fm_exp2f((m-69.f)*(1.f/12.f));}
static uint32_t word=0x5627238;
static float bipolar(void){
    word=word*1664525u+1013904223u;
    return (int)(word>>8)*(1.f/8388608.f)-1.f;
}
typedef struct {
    float clock,step,lag,smooth,kick,correction,error,miss;
    float ref,hunt,rate,hz1,hz2;
    int armed,timeout;
} Bug;
static Bug b[2];
/* A logic level plus the fractional position of its next edge in this sample.
 * A switch at 1 has zero effect. Subtracting the edge times gives the exact
 * duration of disagreement relative to the initial XOR state. */
typedef struct { float sign,edge; } Pulse;
static Pulse logic(float phase,float dp){
    int high=phase<.5f;
    float remaining=(high?.5f:1.f)-phase;
    return (Pulse){high?1.f:-1.f,remaining<dp?remaining/dp:1.f};
}
static float square(Pulse x){return x.sign*(2*x.edge-1);}
static float ring(Pulse x,Pulse y){
    return -x.sign*y.sign*(1-2*fm_fabsf(x.edge-y.edge));
}
static float ac(float x,float *z){
    *z+=.0044f*(x-*z);
    return x-*z;
}
/* Our shark fin, a curved rise with a fast return. */
static float fin(float phase){
    float u=phase<.85f ? phase*(1/.85f) : (1-phase)*(1/.15f);
    return 1.82f*u*(.40f+.60f*u)-.728f;
}
typedef struct { float fin,square,ring,child; } Outputs;
static Outputs out[2];
static float bias[4];
static void oscillators(void){
    Pulse ref[2],hunt[2];
    for(int i=0;i<2;i++){
        Bug *p=b+i;
        float d=p->hz1/FS,h=p->hz2/FS;
        ref[i]=logic(p->ref,d);
        hunt[i]=logic(p->hunt,h);
        out[i].fin=fin(wrap(p->ref+.5f*d));
        out[i].square=square(hunt[i]);
        out[i].ring=ac(ring(ref[i],hunt[i]),&bias[i]);
        p->ref=wrap(p->ref+d);
        p->hunt=wrap(p->hunt+h);
    }
    out[0].child=ac(ring(ref[0],ref[1]),&bias[2]);
    out[1].child=ac(ring(hunt[0],hunt[1]),&bias[3]);
}
/* Each of the four faders weights the corresponding tap on every route.
 * The morph is deliberately upstream of the wet returns and downstream
 * of the phase detector, so it never reseeds a sequence. */
enum { VOICES=10 };
typedef struct {
    float phase,other,dp,dh,dc;
    float pan,level,energy,release,open,decay,cutoff,lo,lo2,strength;
    float live,night,glass,last;
    int wait,side,answer,roll;
} Gate;
static Gate voices[VOICES];
static unsigned random_gate,sub,previous,awake,opening;
static float tail[2],mix[4],weight[4],goal[4],drive,body,solo,low[2],dc[2],mastergain;
static float held_bias;
static int keys;
static float unit(float x){return clip(x,0.f,1.f);}
static int chance(int percent){
    random_gate=random_gate*1664525u+1013904223u;
    return (int)((random_gate>>16)*100u>>16)<percent;
}
static int transpose(void){return P.oct*12+V(H_ARP)[0]-2;}
static float melody(float x){
    static const unsigned short scales[]={
        4095,4095,0x4A9,0x295,0x5AD,0x6AD,0xAB5,0x5AB,0x555
    };
    const int *a=V(H_ARP);
    float best=999.f,n=x;
    if(keys){
        for(int k=0;k<20;k++)if(keys>>k&1){
            float y=(float)(53+k+12*P.oct);
            if(fm_fabsf(x-y)<best){n=y;best=fm_fabsf(x-y);}
        }
        return n;
    }
    if(!a[1]||!a[3])return x;
    int base=(int)x;
    for(int i=base-5;i<=base+5;i++){
        if(!(scales[a[1]]>>((i+120-a[0])%12)&1))continue;
        float d=fm_fabsf(x-i);
        if(d<best){best=d;n=(float)i;}
    }
    return x+(n-x)*(.01f*a[3]);
}
static Gate *new_gate(void){
    Gate *g=voices;
    for(int i=1;i<VOICES;i++)if(voices[i].energy<g->energy)g=&voices[i];
    /* Carry a stolen voice's last output through a tiny release. */
    tail[0]+=g->last*(1-g->pan);
    tail[1]+=g->last*(1+g->pan);
    memset(g,0,sizeof *g);
    g->open=g->energy=1;
    return g;
}
static void strike(int side,int answer,float vel,int key){
    Bug *p=b+side;
    const int *env=V(H_ENV),*seq=V(H_SEQ);
    float bright=.12f+.0176f*env[0];
    float time=fm_exp2f((env[1]-50)*.044f);
    float loose=weight[1],night=weight[2],glass=weight[3];
    /* At rest or in the raw zone, manual strikes may still play. */
    int manual=key!=-1;
    if(manual){
        if(key>=0){loose=0;night=0;glass=1;}
        else if(!ctl.play||weight[0]>.6f){loose=1;night=glass=0;}
    }
    if(answer){
        vel*=env[2]*(1.f/60);
        if(vel<.001f)return;
        if(night>.005f&&env[3]&&opening>=2*FS){
            int count=1;
            if(chance(seq[2]))count=clamp(2+(p->step>.04f)+(p->step>.49f)+(seq[3]==5),1,seq[3]);
            for(int k=0;k<count;k++){
                Gate *g=new_gate();
                g->wait=(int)(k*FS*(.068f+.042f*(1-p->step)));
                g->roll=1;g->side=k%2?1-side:side;
                g->pan=(side?.7f:-.7f)*(count==1?0:1-2.f*k/(count-1));
                g->strength=(.45f-.095f*k)*vel*night*(env[3]/70.f);
                g->release=fm_expf(-1.f/(FS*time*(.046f+.014f*k)));
                g->decay=fm_expf(-1.f/(FS*time*.021f));
                g->cutoff=clip(bright*(.63f-.10f*k),.01f,.94f);
            }
        }
        night=0;
    }else if(!side&&!manual)night=0;
    if(loose+night+glass<.004f)return;
    Gate *g=new_gate();
    g->side=side;g->answer=answer;
    g->live=loose;g->night=night;g->glass=glass;
    g->pan=(side?.40f:-.31f)*(answer?-1.26f:1)*(1-night)+.54f*p->step*night;
    g->strength=vel*(answer?.54f:1)*(1-.61f*drive)*(1-.08f*night);
    float seconds=answer?.063f:(side?.094f:.164f);
    seconds*=time*(.95f+.28f*p->smooth)*(1+.44f*glass)*(1-.83f*drive);
    g->release=fm_expf(-1.f/(FS*seconds));
    g->decay=fm_expf(-1.f/(FS*seconds*.34f));
    g->cutoff=clip(bright*(answer?.63f:(side?.50f:.40f))*(.42f+vel*.63f)*(1-.23f*night),.01f,.94f);
    if(night+glass>.0001f){
        float x=answer?.62f*p->step+.38f*p->smooth:p->step;
        float note=key>=0?53.f+key+P.oct*12:melody((side?70.f:54.f)+transpose()+
            (V(H_ARP)[2]+(side?0:1))*x+(answer&&!side?12.f:0));
        g->dp=hz(clip(note,19,102))/FS;
        g->dh=g->dp*(answer?2.004f:1.001f);
        g->other=.22f+.12f*p->step;
    }
}
static float source(Gate *g){
    Outputs *o=out+g->side;
    if(g->roll)return .63f*o->child+.39f*o->ring;
    float z=0;
    if(g->live>.0001f){
        float main=g->side?.55f*o->square+.20f*o->fin:o->fin+.12f*o->square;
        z=g->live*(g->answer?.5f*o->child+.29f*o->square:main+(.13f+.46f*drive)*o->ring);
    }
    if(g->dp){
        float d=g->dp*(1+.019f*g->open*g->open);
        float h=g->dh*(1+.025f*g->open*g->open);
        Pulse u=logic(g->phase,d),v=logic(g->other,h);
        float q=square(v)*mix[1],metal=ac(ring(u,v),&g->dc)*mix[2];
        if(g->glass>.0001f){
            float f=fin(wrap(g->phase+.5f*d))*mix[0];
            z+=g->glass*(g->answer?.48f*metal+.40f*f:
                g->side?.43f*q+.42f*f+.13f*g->open*metal:f+.11f*q);
        }
        z+=g->night*(.53f*q+.12f*metal*g->open);
        g->phase=wrap(g->phase+d);g->other=wrap(g->other+h);
    }
    return z;
}
static void plucks(float *l,float *r){
    *l+=tail[0];*r+=tail[1];
    for(int j=0;j<2;j++)tail[j]=fm_fabsf(tail[j])<1.e-12f?0:tail[j]*.96f;
    for(Gate *g=voices;g<voices+VOICES;g++){
        if(g->energy<.00015f){g->last=0;continue;}
        if(g->wait){--g->wait;continue;}
        g->level+=.023f*(g->energy-g->level);
        float k=.027f+g->cutoff*g->open;
        g->lo+=k*(source(g)-g->lo);
        g->lo2+=k*(g->lo-g->lo2);
        float v=g->last=g->strength*g->level*g->lo2;
        *l+=v*(1-g->pan);*r+=v*(1+g->pan);
        g->open*=g->decay;g->energy*=g->release;
    }
}

static float tick_hz(int div){
    static const float ratio[8]={0,.5f,1.f,4.f/3,2.f,3.f,4.f,8.f};
    return V(H_GLO)[0]*(1.f/60)*ratio[div];
}
static void sample_step(int i,int manual){
    Bug *p=b+i,*o=b+1-i;
    const int *home=i?P.homeB:V(H_HOME);
    float coupling=.02f*V(H_LFO)[1-i],old=p->step;
    float proposal=.77f*bipolar()+coupling*(.22f*sine(wrap(p->hunt-o->ref))+.32f*o->smooth);
    float hold=.0096f*home[1];
    float next=hold*old+(1-hold)*(0.93f/.76f)*proposal;
    if(keys)next+=(held_bias-next)*(.34f+.58f*ctl.pressure*(1.f/127));
    p->step=clip(next,-1,1);
    float jump=p->step-old;
    p->kick=clip(p->kick+jump*(i?52.f:39.f)*(1+drive*2.1f),-870,870);
    p->armed=fm_fabsf(jump)>.48f;
    p->timeout=0;
    meters.strikes[i]++;
    if(manual||((!i||p->step>-.64f)&&chance(V(H_SEQ)[i])))
        strike(i,0,.58f+clip(.32f*fm_fabsf(jump),0,.4f),manual?-2:-1);
}
#include "wings.h"
static void control(void){
    for(int k=0;k<4;k++){
        weight[k]+=.023f*(goal[k]-weight[k]);
        mix[k]+=.035f*(V(H_EDIT)[k]*(1.f/80)-mix[k]);
    }
    drive=unit(.008f*V(H_LFO)[2]+((ctl.held>>25&1)?.63f:0.f));
    for(int i=0;i<2;i++){
        Bug *p=b+i,*o=b+1-i;
        const int *home=i?P.homeB:V(H_HOME);
        int div=V(H_GLO)[1+i];
        float speed=1+drive*drive*(i?10.f:6.f);
        float bend=.28f*o->smooth+.18f*o->error+drive*(.63f*o->step+1.1f*o->error);
        float influence=clip(1+.02f*V(H_LFO)[3]*bend,.13f,2.8f);
        float freq=div?tick_hz(div):clip(.01f*home[0]*speed*influence,.02f,32.f);
        if(ctl.play&&!ctl.freeze&&!(ctl.held>>(20+i)&1)){
            p->clock+=freq*PERIOD;
            if(p->clock>=1){
                p->clock-=1;
                sample_step(i,0);
            }
        }
        /* Two cascaded lags, then a tracker nudged by wrapped phase error.
         * Slow slews and long hunt times independently affect the chase. */
        float lag=fm_exp2f((50-home[2])*.048f)*(1+drive*7);
        float time=fm_exp2f((50-home[3])*.045f);
        p->lag+=(p->step-p->lag)*PERIOD*(i?16:9)*lag;
        p->smooth+=(p->lag-p->smooth)*PERIOD*(i?12:7)*lag;
        p->error=p->ref-p->hunt;
        if(p->error>.5f)p->error-=1;
        if(p->error<-.5f)p->error+=1;
        p->correction+=PERIOD*(i?17.f:13.f)*time*((i?82.f:56.f)*p->error-p->correction);
        p->kick*=1-(i?.010f:.007f)*time;
        if(fm_fabsf(p->kick)<.00001f)p->kick=0;
        float note=(i?65.f:47.f)+p->smooth*(i?13.f:11.f)+drive*(i?4.f:11.f);
        if(P.drone&&!i)note=38.f+2.4f*p->smooth;
        p->hz1=hz(clip(note+transpose(),19,102));
        p->hz2=clip(p->hz1+p->correction+p->kick,18.f,3900.f);
        p->miss+=PERIOD*23.f*(fm_fabsf(p->error)-p->miss);
        if(p->armed){
            if(++p->timeout>16000)p->armed=0;
            else if(p->miss>.105f)p->armed=2;
            if(p->armed==2&&p->miss<.055f&&p->timeout*PERIOD>.092f){
                p->armed=0;
                if(ctl.play&&chance(V(H_SEQ)[i]))strike(i,1,.85f,-1);
            }
        }
    }
}
static void settings(void){
    wing_setup();
    const int *fx=V(H_FX);
    int m=P.morph;
    goal[0]=unit(1-m/32.f);
    goal[1]=unit(1-fm_fabsf(m-32)/32.f);
    goal[3]=unit((m-64)/36.f);
    goal[2]=unit(1-goal[0]-goal[1]-goal[3]);
    int ms=V(H_GLO)[3]?(int)(1000.f/tick_hz(V(H_GLO)[3])+.5f):fx[0];
    float wet=1-goal[0];
    space_set(ms,.01f*fx[1],wet*.01f*fx[2],wet*.004f*fx[3]);
    keys=ctl.held&0xfffff;
    held_bias=0;
    if(keys){
        int n=0;
        for(int k=0;k<20;k++)if(keys>>k&1){held_bias+=(k-9.5f)/9.5f;++n;}
        held_bias/=n;
    }
}
static void reset_pair(void){
    memset(b,0,sizeof b);
    memset(bias,0,sizeof bias);
    opening=0;
    b[0].clock=1;b[1].clock=.31f;
    word=0x5627238;random_gate=0x118dc2u;sub=0;
    for(int i=0;i<4;i++){weight[i]=goal[i];mix[i]=V(H_EDIT)[i]*(1.f/80);}
}
void hunt_init(void){
    memset(&ctl,0,sizeof ctl);memset(&meters,0,sizeof meters);
    memset(voices,0,sizeof voices);memset(b,0,sizeof b);
    for(int i=0;i<2;i++)tail[i]=low[i]=dc[i]=0;
    for(int i=0;i<=N;i++)table[i]=fm_sinf(i*TWO_PI/N);
    body=solo=drive=mastergain=0;
    previous=awake=sub=0;
    memset(&wings,0,sizeof wings);
    space_init();
}
static void commands(void){
    unsigned down=ctl.down;
    ctl.down=0;
    if(ctl.panic){
        ctl.panic=ctl.play=0;down=0;
        memset(voices,0,sizeof voices);tail[0]=tail[1]=0;
        body=solo=0;
        awake=0;
    }
    if(ctl.reset||(!awake&&(ctl.play||down))){
        reset_pair();ctl.reset=0;awake=1;
    }
    if(previous&&!ctl.play){
        for(int i=0;i<2;i++)b[i].armed=0;
        for(int i=0;i<VOICES;i++)if(voices[i].wait)voices[i].energy=0;
    }
    previous=ctl.play;
    if(!down)return;
    float velocity=.30f+.70f*ctl.velocity*(1.f/127);
    for(int k=0;k<20;k++)if(down>>k&1)strike(k>=8,0,velocity,k);
    for(int i=0;i<2;i++){
        if((down>>(20+i)&1)||(down>>24&1)){
            sample_step(i,1);b[i].clock=0;
        }
        if(down>>(22+i)&1){strike(i,0,velocity,-2);meters.strikes[i]++;}
    }
}
void hunt_audio(int32_t *lr,unsigned n,unsigned master){
    settings();commands();
    float target=(master>4096?4096:master)*(8388607.f/4096);
    for(unsigned j=0;j<n;j++){
        float l=0,r=0;
        if(awake){
            if(sub++%CONTROL==0)control();
            oscillators();
            for(int i=0;i<2;i++){
                Outputs *o=out+i;
                o->fin*=mix[0];o->square*=mix[1];o->ring*=mix[2];o->child*=mix[3];
                float z=(.65f*o->fin+.25f*o->square+.25f*o->ring)*(i?.65f:1.f)+.17f*o->child;
                float pan=i?.43f:-.36f;
                z*=.41f*weight[0]*body;
                l+=z*(1-pan);r+=z*(1+pan);
            }
            body+=.0012f*((float)ctl.play-body);
            if(body<1.e-9f)body=0;
            /* Let the first few plucks breathe as in Night Insects. */
            if(ctl.play&&opening<2*FS)opening++;
            float rise=unit(opening/(.8f*FS));
            float bed=.265f*out[0].fin*body*weight[2]*rise*rise*(3-2*rise);
            l+=bed;r+=.9f*bed;
            plucks(&l,&r);
            solo+=.003f*((float)(ctl.held>>26&1)-solo);
            l+=solo*(.28f*out[0].child-l);r+=solo*(.28f*out[1].child-r);
        }
        wing_pair(&l,&r);
        space_sample(&l,&r);
        mastergain+=.004f*(target-mastergain);
        float pair[2]={l,r};
        for(int i=0;i<2;i++){
            dc[i]+=.00165f*(pair[i]-dc[i]);
            low[i]+=.77f*(pair[i]-dc[i]-low[i]);
            float sample=.53f*sat(low[i]*1.4f);
            lr[j*2+i]=(int32_t)(sample*mastergain);
        }
    }
    for(int i=0;i<4;i++)meters.level[i]=(uint8_t)clip(100*wings.mix[i]+.5f,0,100);
    for(int i=0;i<2;i++){
        Bug *p=b+i;
        meters.sample[i][0]=(int8_t)(100*p->step);
        meters.sample[i][1]=(int8_t)(100*p->smooth);
        meters.sample[i][2]=(int8_t)clip(100*p->smooth+2*(p->kick+p->correction),-100,100);
    }
}
