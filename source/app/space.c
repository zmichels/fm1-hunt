/* HUNT stereo space, after the Night Insects study. Audio thread only.
 * Keep the comb lengths in samples at the FM-1's native 44.1 kHz. */
#include "hunt.h"
#include "fastmath.h"
#ifdef PLAT_HOST
#include <string.h>
#else
extern void *memset(void *, int, unsigned);
#endif

enum { MAX_DELAY=33075, FADE=1024 };
static PLAT_POOL struct {
    int16_t lr[MAX_DELAY][2];       /* 750 ms */
    float line[1427+1613+1949+2153+2417+2797+3181+3527];
} memory;
_Static_assert(sizeof(memory) <= 218000u, "FX buffer budget");

typedef struct { float feedback, wet, verb, decay; } Mix;
static struct {
    float stages[157+353+569+211+389+619];
    int wp[6], pos[8];
    float lp[8], dc[8], echo[2];
    int head, delay, next, target, fade;
    Mix now, goal;
} fx;

void space_init(void){
    /* Boot only. Preset changes leave the tail and the write head alone. */
    memset(&memory,0,sizeof memory);
    memset(&fx,0,sizeof fx);
}

void space_set(int ms,float feedback,float wet,float verb){
    fx.target=(clamp(ms,40,750)*441+5)/10;
    fx.goal.feedback=fm_clampf(feedback,0.f,.88f);
    fx.goal.wet=fm_clampf(wet,0.f,1.f);
    fx.goal.verb=verb=fm_clampf(verb,0.f,.42f);
    /* Match the room lengths of Loose Springs, Rain Glass and Night Insects
     * at their original wet gains. Orthogonal loop gain stays below .965. */
    fx.goal.decay=verb<.168f ? .24f+verb*(.071f/.168f)
                 :verb<.198f ? .311f+(verb-.168f)*.4f
                 :verb<.30f  ? .323f+(verb-.198f)*(.009f/.102f)
                             : .332f+(verb-.30f)*.075f;
    if(!fx.delay){
        fx.delay=fx.target;
        fx.now=fx.goal;
    }
}

static inline float clean(float x){
    return fm_fabsf(x)<1.e-18f?0.f:x;
}
static inline int16_t store(float x){
    float v=x/(1.f+.56f*fm_fabsf(x));
    return (int16_t)(31800.f*fm_clampf(v,-1.f,1.f));
}
static inline float diffuse(int i,int start,int n,float x){
    int k=start+fx.wp[i];
    float v=fx.stages[k]-.65f*x;
    fx.stages[k]=clean(x+.65f*v);
    if(++fx.wp[i]==n)fx.wp[i]=0;
    return v;
}
static inline int read_index(int age){
    int k=fx.head-age;
    return k<0?k+MAX_DELAY:k;
}
static inline float smooth(float v,float target){
    return clean(v+.003f*(target-v));
}
static inline void pair(float *a,float *b){
    float x=*a,y=*b;
    *a=x+y;
    *b=x-y;
}

void space_sample(float *left,float *right){
    float a=*left,b=*right;
    fx.now.feedback=smooth(fx.now.feedback,fx.goal.feedback);
    fx.now.wet=smooth(fx.now.wet,fx.goal.wet);
    fx.now.verb=smooth(fx.now.verb,fx.goal.verb);
    fx.now.decay=smooth(fx.now.decay,fx.goal.decay);

    /* Finish one 23 ms crossfade before accepting the latest requested tap.
     * Both the wet mix and feedback use the same convex combination. */
    if(!fx.fade && fx.target!=fx.delay){
        fx.next=fx.target;
        fx.fade=FADE;
    }
    int i=read_index(fx.delay);
    float u=memory.lr[i][0],v=memory.lr[i][1];
    if(fx.fade){
        int j=read_index(fx.next);
        float f=1.f-fx.fade*(1.f/FADE);
        f=f*f*(3.f-2.f*f);
        u+=f*(memory.lr[j][0]-u);
        v+=f*(memory.lr[j][1]-v);
        if(--fx.fade==0)fx.delay=fx.next;
    }
    float l=fx.echo[0]=clean(fx.echo[0]+.31f*(u*(1.f/32768.f)-fx.echo[0]));
    float r=fx.echo[1]=clean(fx.echo[1]+.31f*(v*(1.f/32768.f)-fx.echo[1]));
    memory.lr[fx.head][0]=store(.65f*a+fx.now.feedback*r);
    memory.lr[fx.head][1]=store(.65f*b+fx.now.feedback*l);
    if(++fx.head==MAX_DELAY)fx.head=0;
    a+=fx.now.wet*r;
    b+=fx.now.wet*l;

    float x=diffuse(2,510,569,diffuse(1,157,353,diffuse(0,0,157,a)));
    float y=diffuse(5,1679,619,diffuse(4,1290,389,diffuse(3,1079,211,b)));
    static const int length[]={1427,1613,1949,2153,2417,2797,3181,3527};
    float h[8];
    int start=0;
    for(int j=0;j<8;j++){
        float z=memory.line[start+fx.pos[j]];
        fx.lp[j]=clean(fx.lp[j]+.40f*(z-fx.lp[j]));
        fx.dc[j]=clean(fx.dc[j]+.009f*(fx.lp[j]-fx.dc[j]));
        h[j]=fx.lp[j]-fx.dc[j];
        start+=length[j];
    }
    *left=a+fx.now.verb*(h[0]+h[3]-h[4]+h[6]);
    *right=b+fx.now.verb*(h[1]-h[2]+h[5]-h[7]);

    /* Eight-way Hadamard matrix, with normalization folded into decay. */
    pair(h,h+1); pair(h+2,h+3); pair(h+4,h+5); pair(h+6,h+7);
    pair(h,h+2); pair(h+1,h+3); pair(h+4,h+6); pair(h+5,h+7);
    pair(h,h+4); pair(h+1,h+5); pair(h+2,h+6); pair(h+3,h+7);
    float send[8]={x,y,-y,x,-x,y,x,-y};
    start=0;
    for(int j=0;j<8;j++){
        memory.line[start+fx.pos[j]]=.54f*send[j]+fx.now.decay*h[j];
        if(++fx.pos[j]==length[j])fx.pos[j]=0;
        start+=length[j];
    }
}
