/* HUNT panel, sensor and transport adapter for the original FM-1. */
#include "hunt.h"
#include "panel.c"

HPanel ui;
const uint8_t h_pages[H_PAGES]={B_HOME,B_ARP,B_EDIT,B_ENV,B_LFO,B_FX,B_GLO,B_SEQ};
const char *const h_presets[H_FACTORY+1]={
    "NIGHT INSECTS","BARE TEETH","LOOSE SPRINGS","RAIN GLASS","SWARM","SLOW LANTERN","SNAPSHOT"
};
static const HPatch night={
    .v={{107,25,50,50},{2,2,12,100},{80,80,80,80},{50,50,60,70},
        {50,50,0,50},{375,63,79,75},{100,0,0,0},{100,100,100,4}},
    .homeB={164,25,50,50},.morph=64,.drone=1
};
static HPatch captured;
static uint32_t redraw,quiet,flashed[2],last_strike[2];
static char notice[32];
static int fresh;
static void hint(const char *s){
    ui.message=s;ui.message_end=plat_ms()+1150;
}
static void wings_reset(void){
    ui.wing[0]=0;ui.wing[1]=50;ui.wing[2]=20;ui.wing[3]=40;
    memset(ui.pin,0,sizeof ui.pin);
}
/* The probe row measures velocity. The two analog rows also report lean.
 * Weight chords by strike, crossfade from the knob, preserve unit sum using
 * cumulative rounding. A pin captures this target, independent of the tail. */
static void wing_target(uint32_t held,uint32_t down,int pressure,uint8_t *dest){
    int k1=ui.wing[0],total=0;
    for(int i=0;i<4;i++){
        int d=k1-25*(i+1);
        dest[i]=(uint8_t)clamp(100-4*(d<0?-d:d),0,100);
        if(held>>(20+i)&1)total+=ui.hit[i];
    }
    if(total){
        int depth=100-(ui.wing[1]*70*(127-pressure)+6350)/12700;
        int cumulative=0,prior=0;
        for(int i=0;i<4;i++){
            int v=(held>>(20+i)&1)?ui.hit[i]:0;
            cumulative+=dest[i]*(100-depth)*total+100*depth*v;
            int next=(cumulative+50*total)/(100*total);
            dest[i]=(uint8_t)(next-prior);
            prior=next;
        }
    }
    if(down>>24&1){
        for(int i=0;i<4;i++)ui.pin[i]=total?dest[i]:0;
        hint(total?"COLOR PINNED":"PIN RELEASED");
    }
    if(!total&&hp_pinned())for(int i=0;i<4;i++)dest[i]=(uint8_t)ui.pin[i];
}
static void scene(int ix){
    wings_reset();
    ui.patch=ix;
    ui.freeze=0;
    HPatch *p=&ui.p;*p=night;
    if(ix>0&&ix<=4){
        p->drone=0;
        p->v[H_HOME][0]=200;p->homeB[0]=292;
        p->v[H_FX][3]=42;
    }
    if(ix==1){p->morph=0;}
    if(ix==2){p->morph=32;p->v[H_FX][1]=56;}
    if(ix==3){p->morph=100;p->v[H_FX][3]=50;}
    if(ix==4){
        p->morph=12;p->v[H_LFO][2]=66;p->v[H_LFO][1]=83;
        p->v[H_HOME][3]=72;p->homeB[3]=73;p->v[H_EDIT][3]=95;
    }
    if(ix==5){
        p->morph=82;p->v[H_HOME][0]=47;p->homeB[0]=86;
        p->v[H_ENV][0]=38;p->v[H_ENV][1]=73;p->v[H_ENV][3]=33;
        p->v[H_ARP][0]=7;p->v[H_ARP][1]=5;p->v[H_ARP][2]=17;
        p->v[H_FX][0]=565;p->v[H_FX][3]=87;
    }
    if(ix==H_FACTORY)*p=captured;
    ui.message=0;
    fresh=!ui.play;
}
static int h_cycle(int x,int n){return (x%n+n)%n;}
static void turn_value(int *v,int page,int k,int delta){
    static const int lo[H_PAGES][4]={
        {10,0,0,0},{0,0,1,0},{0},{0},{0},{40,0,0,0},{40,0,0,0},{0,0,0,1}
    };
    static const int hi[H_PAGES][4]={
        {900,100,100,100},{11,8,24,100},{100,100,100,100},{100,100,100,100},
        {100,100,100,100},{750,88,100,100},{220,7,7,7},{100,100,100,5}
    };
    int step=hi[page][k]>=88?2:1;
    if(page==H_GLO)step=1;
    if(!k&&page==H_FX)step=10;
    if(!k&&page==H_HOME)step=5;
    if(!k&&page==H_ARP)*v=h_cycle(*v+delta,12);
    else *v=clamp(*v+delta*step,lo[page][k],hi[page][k]);
}
static void turn_page(int k,int delta){
    int page=ui.page;
    if(ui.wings){
        ui.wing[k]=clamp(ui.wing[k]+delta*(k?2:5),0,100);
        if(!k)memset(ui.pin,0,sizeof ui.pin);
        ui.message=0;
        return;
    }
    if(page==H_HOME){
        if(ui.focus!=1){
            turn_value(&ui.p.v[page][k],page,k,delta);
            if(!k)ui.p.v[H_GLO][1]=0;
        }
        if(ui.focus!=0){
            turn_value(&ui.p.homeB[k],page,k,delta);
            if(!k)ui.p.v[H_GLO][2]=0;
        }
    }else{
        turn_value(&ui.p.v[page][k],page,k,delta);
        if(page==H_FX&&!k)ui.p.v[H_GLO][3]=0;
    }
    if(page==H_GLO&&hp_limit())hint("ECHO LIMIT 750 MS");
}
void app_init(void){
    memset(&ui,0,sizeof ui);redraw=quiet=0;
    for(int i=0;i<2;i++)flashed[i]=last_strike[i]=0;
    hunt_init();
    ui.saved=snap_load(&captured);scene(ui.saved?H_FACTORY:0);
    ctl.p=ui.p;ctl.velocity=100;
}
void app_render(int32_t *lr,uint32_t n,uint32_t master_q12){hunt_audio(lr,n,master_q12);}
void app_panic(void){
    ui.play=ui.freeze=0;wings_reset();
    uint32_t f=plat_lock();
    ctl.held=ctl.down=ctl.play=ctl.freeze=0;ctl.panic=1;
    plat_unlock(f);
}
void app_ui_init(void){touch_on(1);hunt_panel();}
void app_say(const char *a,const char *b){
    int i=0;
    while(a&&*a&&i<22)notice[i++]=*a++;
    if(b&&*b)notice[i++]=' ';
    while(b&&*b&&i<24)notice[i++]=*b++;
    notice[i]=0;hint(notice);
    if(ann_on())ann_say(notice,0,ANN_NOW);
}
void app_input_only(void){
    uint32_t packet;
    for(int i=0;i<64&&plat_midi_in(&packet,0);i++){}
    touch_poll();
    uint32_t buttons=plat_buttons(),keymask=touch_keys(),now=plat_ms();
    uint32_t press=buttons&~ui.buttons,down=keymask&~ui.held;
    unsigned velocity=0,pressure=0;
    for(int k=0;k<27;k++){
        if(down>>k&1){unsigned v=touch_vel(k);if(v>velocity)velocity=v;}
        if(k<20&&(keymask>>k&1)){
            unsigned p=touch_pressure(k);if(p>pressure)pressure=p;
        }
    }
    int m[NE],busy=0;
    for(int i=0;i<NE;i++){m[i]=clamp(plat_enc(i),-200,200);if(m[i])busy=1;}
    if(ui.play||ui.buttons||buttons||ui.held||keymask||busy)quiet=now;
    ui.buttons=buttons;ui.held=keymask;
    int was_wings=ui.wings;
    for(int i=0;i<H_PAGES;i++)if(press>>h_pages[i]&1){
        ui.wings=i==H_EDIT&&ui.page==H_EDIT&&!ui.wings;
        ui.page=i;ui.message=0;
    }
    /* A held key never changes role in mid-gesture. Require a fresh press. */
    const unsigned pads=31u<<20;
    ui.suppress&=keymask;
    if(was_wings!=ui.wings)ui.suppress|=keymask&~down&pads;
    if(m[EN_PRESET])scene(h_cycle(ui.patch+m[EN_PRESET],H_FACTORY+ui.saved));
    if(m[EN_SELECT]){
        ui.focus=h_cycle(ui.focus+m[EN_SELECT],3);
        hint(ui.focus==2?"BOTH   /   SHOW A":ui.focus?"FOLLOW B":"FOLLOW A");
    }
    if(m[EN_ALGO])ui.p.morph=clamp(ui.p.morph+4*m[EN_ALGO],0,100);
    for(int k=0;k<4;k++)if(m[EN_K1+k])turn_page(k,m[EN_K1+k]);
    uint8_t target[4];
    keymask&=~ui.suppress;
    int gesture=ui.wings&&((keymask>>20)&15);
    if(ui.wings){
        for(int i=0;i<4;i++)if(down>>(20+i)&1)ui.hit[i]=24+touch_vel(20+i);
        wing_target(keymask,down,(int)pressure,target);
        keymask&=~pads;down&=~pads;
    }else wing_target(0,0,0,target);
    if(press>>B_PLAY&1){ui.play^=1;ui.freeze=0;ui.message=0;}
    if(press>>B_SEL&1){
        if(ui.play){ui.freeze^=1;hint(ui.freeze?"CLOCKS HELD":"CLOCKS FREE");}
        else hint("PLAY FIRST");
    }
    if(press>>B_REC&1){
        down|=ui.focus==2?1u<<24:1u<<(20+ui.focus);
        hint(ui.focus==2?"DISTURB BOTH":ui.focus?"DISTURB B":"DISTURB A");
    }
    if(press>>B_OCTUP&1)ui.p.oct=clamp(ui.p.oct+1,-2,2);
    if(press>>B_OCTDN&1)ui.p.oct=clamp(ui.p.oct-1,-2,2);
    static const char *const labels[]={"DISTURB A","DISTURB B","PING A","PING B","BOTH CLOCKS","MORE CHAOS","CHILD SOLO"};
    for(int i=0;i<7;i++)if((down&keymask)>>(20+i)&1)hint(labels[i]);
    if(press>>B_SAVE&1){
        captured=ui.p;ui.saved=1;ui.failed=0;ui.queued=!snap_blocked();
        hint(ui.queued?(ui.play?"CAPTURED   STOP TO SAVE":"CAPTURED"):"RAM ONLY   FLASH BUSY");
    }
    /* No audio state is edited outside the interrupt. A quick press cannot
     * vanish if the panel is polled twice in the same block. */
    int reset=fresh&&(ui.play||down);
    if(reset)fresh=0;
    uint32_t f=plat_lock();
    ctl.p=ui.p;ctl.play=ui.play;ctl.freeze=ui.freeze;
    ctl.held=keymask;ctl.down|=down;ctl.pressure=pressure;
    for(int i=0;i<4;i++)ctl.color[i]=target[i];
    ctl.gesture=gesture;ctl.rise=ui.wing[2];ctl.fall=ui.wing[3];
    if(velocity)ctl.velocity=velocity;
    if(reset)ctl.reset=1;
    plat_unlock(f);
}
static void h_add(char *s,const char *word){
    unsigned n=0;while(s[n])n++;
    if(n&&n<189)s[n++]=' ';
    while(*word&&n<189)s[n++]=*word++;
    s[n]=0;
}
static void h_readout(void){
    char msg[192]={0},s[16];
    h_add(msg,ui.wings?"WINGS":h_page_names[ui.page]);h_add(msg,h_presets[ui.patch]);
    h_add(msg,ui.play?"PLAY":"STOP");h_add(msg,ui.freeze?"HOLD":"FREE");
    h_add(msg,ui.focus==2?"BOTH":ui.focus?"B":"A");
    h_add(msg,hunt_morph(ui.p.morph));h_add(msg,hp_num(s,ui.p.morph));
    for(int k=0;k<4;k++){
        h_add(msg,ui.wings?hp_wing_labels[k]:hp_labels[ui.page][k]);h_add(msg,hunt_value(k,s));
    }
    if(hp_pinned())h_add(msg,"PINNED");
    if(ui.message&&(int32_t)(ui.message_end-plat_ms())>0)h_add(msg,ui.message);
    if(ui.failed)h_add(msg,"FAILED");
    if(ui.queued)h_add(msg,"PENDING");
    if(snap_blocked())h_add(msg,"RAM ONLY");
    h_add(msg,"CPU");h_add(msg,hp_num(s,clamp((int)plat_cpu_pct(),0,999)));
    h_add(msg,"XRUN");h_add(msg,hp_num(s,clamp((int)plat_xruns(),0,9999999)));
    ann_say(msg,0,ANN_NOW);
}
void app_frame(void){
    app_input_only();
    uint32_t now=plat_ms();
    if(ui.queued&&!ui.failed&&!ui.play&&!ui.buttons&&!ui.held&&now-quiet>2600){
        if(!snap_write(&captured)){ui.queued=0;hint("SAVED");}
        else{ui.failed=1;hint("SAVE FAILED");}
    }
    if(!redraw||now-redraw>=34){
        uint32_t f=plat_lock();HView v=meters;plat_unlock(f);
        for(int i=0;i<2;i++){
            if(v.strikes[i]!=last_strike[i]){flashed[i]=now;last_strike[i]=v.strikes[i];}
            ui.flash[i]=last_strike[i]&&now-flashed[i]<95;
        }
        for(int t=0;t<3;t++){
            for(int j=0;j<H_TRACES-1;j++)ui.trace[t][j]=ui.trace[t][j+1];
            ui.trace[t][H_TRACES-1]=v.sample[ui.focus==1][t];
        }
        for(int i=0;i<4;i++)ui.level[i]=v.level[i];
        hunt_panel();redraw=now;
    }
    if(ann_on()&&ann_where())h_readout();
    ann_tick(now);
}
#ifdef PLAT_HOST
int app_expect(const char *name,int *got){
#define HX(what,v) if(!strcmp(name,what)){*got=(v);return 1;}
    HX("wings",ui.wings) HX("pinned",hp_pinned()) HX("clockheld",(ctl.held>>20)&3)
    HX("blend",ctl.color[0]+ctl.color[1]+ctl.color[2]+ctl.color[3])
    HX("wood",ctl.color[0]) HX("bell",ctl.color[1]) HX("reed",ctl.color[2]) HX("fold",ctl.color[3])
    HX("page",ui.page) HX("focus",ui.focus) HX("play",ui.play) HX("freeze",ui.freeze)
    HX("patch",ui.patch) HX("morph",ui.p.morph) HX("oct",ui.p.oct)
    HX("saved",ui.saved) HX("blocked",snap_blocked()) HX("queued",ui.queued) HX("failed",ui.failed)
    HX("rateA",ui.p.v[H_HOME][0]) HX("rateB",ui.p.homeB[0])
    HX("held",ui.held) HX("pressure",ctl.pressure) HX("countA",meters.strikes[0]) HX("countB",meters.strikes[1])
    HX("k1",hp_knob(0)) HX("k2",hp_knob(1)) HX("k3",hp_knob(2)) HX("k4",hp_knob(3))
#undef HX
    return 0;
}
#endif

#ifdef PLAT_WEB
#undef __attribute__
__attribute__((used,visibility("default"))) int *hunt_info(void){
    static int a[18];
    a[0]=ui.page;a[1]=ui.patch;a[2]=ui.play;a[3]=ui.focus;a[4]=ui.freeze;
    a[5]=ui.p.morph;a[6]=ui.wings;a[7]=hp_pinned();a[8]=snap_blocked();a[9]=ui.queued;
    for(int i=0;i<4;i++){a[10+i]=ui.wing[i];a[14+i]=ui.level[i];}
    return a;
}
#endif
