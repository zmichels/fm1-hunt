/* SPDX-License-Identifier: MPL-2.0
 * WINGS, a second playable axis after the oscillator/gate mix and before
 * stereo space. The four resonances listen to the same performance. They
 * never generate clock events, consume random numbers or change the pitch map.
 * Included by engine.c only. No allocation, trig or division in the sample loop. */
typedef struct {
    float bore[256], chime[1536];
    float body, hollow, air, band, formant, soft, prev, top, shine;
    unsigned index;
} WingSide;
static struct {
    WingSide side[2];
    float mix[4], delta[4], goal[4],rise,fall;
    float carrier,step,throat,drive;
    unsigned pos,tail,frame,returning,active;
    int bore[2];
} wings;

static void wing_setup(void){
    /* Time to travel about 90% of the distance spans 9 ms .. 1.5 s
     * on the way in, and 20 ms .. 3.2 s on the way out. */
    if(ctl.gesture)wings.returning=0;
    else if(wings.active)wings.returning=1;
    else for(int i=0;i<4;i++)if((int)(wings.goal[i]*100+.5f)!=ctl.color[i])wings.returning=0;
    wings.active=ctl.gesture;
    float r=.01f*ctl.rise,f=.01f*ctl.fall;
    wings.rise=1.f-fm_expf(-.000835f/(.009f+1.5f*r*r*r));
    wings.fall=1.f-fm_expf(-.000835f/(.020f+3.2f*f*f*f));
    for(int i=0;i<4;i++)wings.goal[i]=.01f*ctl.color[i];
    float root=hz(48.f+V(H_ARP)[0]);
    wings.bore[0]=clamp((int)(FS/(root*2.f)+.5f)-5,20,245);
    wings.bore[1]=clamp((int)(FS/(root*3.f)+.5f)-5,20,245);
    wings.step=4.01f*root/FS;
}
static void wing_control(void){
    /* A single vector glide keeps crossfades convex, even when switching
     * directly from a slow-release pad to a short-attack one. */
    float goal=0,now=0;
    for(int i=0;i<4;i++){
        goal+=wings.goal[i];
        now+=wings.mix[i];
    }
    float a=(wings.returning||(!wings.active&&goal+.0001f<now))?wings.fall:wings.rise;
    for(int i=0;i<4;i++){
        float d=wings.goal[i]-wings.mix[i];
        wings.delta[i]=d*(fm_fabsf(d)<.0001f?1.f:a)*(1.f/CONTROL);
        if(!wings.goal[i]&&wings.mix[i]<.000001f)wings.delta[i]=wings.mix[i]=0;
    }
    /* The hidden tails run out before suspension. No stale comb when a
     * finger returns after a long silence. */
    if(goal>0||now>.000001f)wings.tail=FS*2;
    wings.throat=.116f+.054f*b[1].smooth+.033f*b[0].smooth;
    wings.drive=6.8f+5.f*b[0].miss+3.f*b[1].miss;
}
static float wing_sample(WingSide *s,int i,float x,float carrier,float base){
    unsigned n=wings.pos;
    /* A short low-passed wooden bore, tuned to a root and a fifth. */
    float reflection=s->bore[(n-(unsigned)wings.bore[i])&255u];
    s->body+=.16f*(.46f*x+.71f*reflection-s->body);
    s->bore[n&255u]=s->body;
    s->hollow+=.085f*(s->body-s->hollow);
    float wood=.28f*s->hollow+1.24f*(s->body-.20f*reflection);
    /* Sidebands from a near-harmonic sine into two different recirculation
     * lengths. Soft damping lets the metallic high tones hang over a pluck. */
    unsigned k=s->index;
    s->index=k+1u==(i?1277u:1117u)?0:k+1u;
    float old=s->chime[k];
    s->shine+=.68f*(old-s->shine);
    float bell=(x-.65f*s->hollow)*carrier;
    s->chime[k]=.43f*bell+.89f*s->shine;
    bell=1.16f*bell+.78f*old+.16f*x;
    /* An asymmetric saturating reed excites a moving vowel formant.
     * Chamberlin state variable filter, f in [.029,.203], damping .34. */
    s->air+=.032f*(x-s->air);
    float jet=clip(2.5f*(x-.7f*s->air),-.72f,.91f);
    s->formant+=wings.throat*s->band;
    s->band+=wings.throat*(jet-s->formant-.34f*s->band);
    float reed=.16f*jet+.51f*s->band+.19f*s->formant;
    /* Two triangular folds. Evaluate midpoint as well, then low pass.
     * The phase trackers' disagreement opens up extra folds. */
    float y=clip(x*wings.drive,-3.f,3.f);
    float half=.5f*(y+s->prev);
    s->prev=y;
    y=fm_fabsf(fm_fabsf(y+1.f)-2.f)-1.f;
    half=fm_fabsf(fm_fabsf(half+1.f)-2.f)-1.f;
    s->soft+=.60f*(.5f*(half+y)-s->soft);
    s->top+=.65f*(s->soft-s->top);
    float fold=-.32f*s->top+.06f*x;
    return x*base+wings.mix[0]*wood+wings.mix[1]*bell+wings.mix[2]*reed+wings.mix[3]*fold;
}
static void wing_pair(float *l,float *r){
    if(!(wings.frame++%CONTROL))wing_control();
    if(!wings.tail)return;
    --wings.tail;
    float dry=1.f;
    for(int i=0;i<4;i++){wings.mix[i]+=wings.delta[i];dry-=wings.mix[i];}
    wings.carrier=wrap(wings.carrier+wings.step);
    float carrier=sine(wings.carrier);
    *l=wing_sample(&wings.side[0],0,*l,carrier,dry);
    *r=wing_sample(&wings.side[1],1,*r,carrier,dry);
    ++wings.pos;
}
