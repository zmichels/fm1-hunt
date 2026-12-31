/* HUNT • 240 x 240 FM-1 scope. Included by app.c in the gfx.c unity unit. */
#include "hunt.h"
#define HP_INK RGB(9,17,21)
#define HP_WELL RGB(18,31,36)
#define HP_GRID RGB(31,51,58)
#define HP_MID RGB(52,74,80)
#define HP_DIM RGB(164,188,192)
#define HP_GOLD RGB(255,196,100)
#define HP_SEA RGB(84,236,203)
#define HP_FIRE RGB(255,127,112)
#define HP_LIME RGB(211,250,127)
static const uint16_t hp_color[4]={HP_GOLD, HP_SEA, HP_FIRE, HP_LIME};
static const uint16_t hp_low[3]={RGB(103,77,43), RGB(33,95,87), RGB(110,55,53)};

static void hp_center(int x,int y,const felucca_font_t *f,const char *s,uint16_t c){
    cv_text(x-text_w(f,s)/2,y,f,s,c);
}
static void hp_right(int x,int y,const felucca_font_t *f,const char *s,uint16_t c){
    cv_text(x-text_w(f,s),y,f,s,c);
}
static void hp_bug(void){
    /* Mirrored beetle, one byte per half-row. */
    static const uint8_t wing[]={0x20,0x10,0x0b,0x07,0x67,0x10,0x0f,0x1f,0x1f,
        0xdf,0x1f,0x1f,0x1f,0x2f,0x47,0x03};
    for(int y=0;y<16;y++)for(int x=0;x<8;x++)if((wing[y]>>x)&1){
        cv_pset(13-x,6+y,HP_LIME);
        cv_pset(15+x,6+y,HP_LIME);
    }
}

const char *const h_page_names[H_PAGES]={"HOME","ARP","EDIT","ENV","LFO","FX","GLO","SEQ"};
static const char *const hp_labels[H_PAGES][4]={
    {"RATE HZ","CLUSTER","SLEW","HUNT"}, {"ROOT","SCALE","SPAN","PULL"},
    {"FIN","SQUARE","RING","CHILD"},     {"BRIGHT","DECAY","RETURN","BURST"},
    {"A > B","B > A","CHAOS","DRIFT"},   {"TIME MS","FEEDBK","DELAY","REVERB"},
    {"BPM","CLK A","CLK B","ECHO"},      {"DENS A","DENS B","ROLL","HITS"}
};
static const char *const hp_roots[]={"C","C#","D","EB","E","F","F#","G","AB","A","BB","B"};
static const char *const hp_scales[H_SCALE_COUNT]={"FREE","CHROM","MIN P","MAJ P","MINOR","DORIAN","MAJOR","PHRYG","WHOLE"};
static const char *const hp_beats[]={"FREE","1/2","1/4","1/8.","1/8","1/8T","1/16","1/32"};
static const char *const hp_algos[]={"BARE","LOOSE","NIGHT","GLASS"};
static const char *const hp_wing_labels[4]={"COLOR","TOUCH","RISE","FALL"};
static const char *const hp_colors[5]={"DRY","WOOD","BELL","REED","FOLD"};
static int hp_zone(int a){return a<16?0:a<48?1:a<82?2:3;}
const char *hunt_morph(int morph){return hp_algos[hp_zone(morph)];}

static char *hp_num(char *s, int v){
    char digits[12];
    int n=0;
    char *p=s; if(v<0){*p++='-';v=-v;}
    do{digits[n++]=(char)('0'+v%10);v/=10;}while(v);
    while(n)*p++=digits[--n];
    *p=0;
    return s;
}
static int hp_knob(int k){
    if(ui.wings)return ui.wing[k];
    return ui.page==H_HOME&&ui.focus==1 ? ui.p.homeB[k] : ui.p.v[ui.page][k];
}
static int hp_sync(void){
    if(ui.page==H_HOME)return ui.p.v[H_GLO][ui.focus==1?2:1];
    if(ui.page==H_FX)return ui.p.v[H_GLO][3];
    return 0;
}
static int hp_limit(void){
    static const int ms_bpm[]={0,120000,60000,45000,30000,20000,15000,7500};
    return ms_bpm[ui.p.v[H_GLO][3]]>750*ui.p.v[H_GLO][0];
}
const char *hunt_value(int k,char *s){
    if(ui.wings){
        int v=ui.wing[k];
        return !k && !(v%25) ? hp_colors[clamp(v/25,0,4)] : hp_num(s,v);
    }
    if(((k==0&&ui.page==H_FX)||(k==3&&ui.page==H_GLO))&&hp_limit())return "750MS";
    int v=hp_knob(k);
    if(k==0&&hp_sync())return hp_beats[hp_sync()];
    if(ui.page==H_HOME&&k==0){
        s[0]='0'+v/100;s[1]='.';s[2]='0'+v/10%10;s[3]='0'+v%10;s[4]=0;
        return s;
    }
    if(ui.page==H_GLO&&k)return hp_beats[v];
    if(ui.page==H_ARP&&k<2)return k?hp_scales[v]:hp_roots[v];
    return hp_num(s,v);
}

static void hp_header(void){
    hp_bug();
    const char *title=h_presets[ui.patch];
    int big=text_w(&FONT_M,title)<=155;
    cv_text(27,big?2:6,big?&FONT_M:&FONT_B,title,C_WHITE);
    uint16_t color=!ui.play?HP_DIM:ui.freeze?HP_GOLD:HP_LIME;
    cv_rect(185,5,50,18,color);
    if(!ui.play)cv_rect(190,11,6,6,HP_INK);
    else if(ui.freeze){
        cv_rect(189,10,2,8,HP_INK);
        cv_rect(193,10,2,8,HP_INK);
    }else for(int i=0;i<5;i++)cv_rect(191+i,10+i,1,9-2*i,HP_INK);
    hp_center(215,6,&FONT_B,!ui.play?"STOP":ui.freeze?"HOLD":"PLAY",HP_INK);
    /* Focus uses fill. Either bug can fire its lamp, independent of focus. */
    for(int i=0;i<2;i++){
        int x=5+i*28,focus=ui.focus==i||ui.focus==2;
        cv_rect(x,28,26,16,focus?HP_LIME:HP_GRID);
        cv_text(x+4,28,&FONT_B,i?"B":"A",focus?HP_INK:HP_DIM);
        cv_rect(x+16,33,6,6,focus?HP_INK:HP_MID);
        if(ui.flash[i])cv_rect(x+17,34,4,4,C_WHITE);
    }
    int *pitch=ui.p.v[H_ARP];
    const char *key=hp_roots[pitch[0]],*scale=hp_scales[pitch[1]];
    int u=cv_text(67,28,&FONT_B,key,HP_SEA);
    u=cv_text(u+4,28,&FONT_B,scale,HP_DIM);
    char s[16];
    if(ui.p.oct){
        if(ui.p.oct>0)u=cv_text(u+5,28,&FONT_B,"+",HP_SEA);
        else u+=5;
        cv_text(u,28,&FONT_B,hp_num(s,ui.p.oct),HP_SEA);
    }
    cv_text(176,29,&FONT_XS,"ALGO",HP_DIM);
    hp_right(233,28,&FONT_B,hp_num(s,ui.p.morph),HP_LIME);
}

/* The three strips share one time axis. Preserve the discontinuities of the
 * sample-and-hold. The second stroke and bright tip keep the small LCD legible. */
static void hp_scope(void){
    static const char *const names[]={"STEP","SMOOTH","WOGGLE"};
    cv_rect(5,49,230,77,HP_WELL);
    for(int j=0;j<3;j++){
        int mid=61+26*j;
        cv_text(9,mid-7,&FONT_XS,names[j],hp_color[j]);
        for(int x=54;x<=230;x+=4)cv_pset(x,mid,HP_MID);
        for(int x=54;x<=230;x+=22)cv_rect(x,mid-11,1,23,HP_GRID);
        int x0=54,y0=mid;
        for(int k=0;k<H_TRACES;k++){
            int x=54+(176*k+(H_TRACES-1)/2)/(H_TRACES-1);
            int y=mid-ui.trace[j][k]*9/100;
            if(k){
                if(!j){
                    cv_rect(x0,y0,x-x0,2,hp_color[j]);
                    if(y!=y0)cv_line(x,y0,x,y,hp_color[j]);
                }else{
                    cv_line(x0,y0+1,x,y+1,hp_low[j]);
                    cv_line(x0,y0,x,y,hp_color[j]);
                }
            }
            x0=x;y0=y;
        }
        cv_rect(x0-2,y0-2,5,5,hp_color[j]);
        cv_rect(x0-1,y0-1,3,3,C_WHITE);
    }
}
static int hp_pinned(void){
    return ui.pin[0]||ui.pin[1]||ui.pin[2]||ui.pin[3];
}
/* Fill the four wings from the root up. The meters show the audible
 * envelope, the keycaps show the fingers and the dots mark latched keys. */
static void hp_wings(void){
    static const char *const notes[]={"C#5","D5","D#5","E5"};
    static const int span[]={4,8,12,15,17,18,18,16,13,8};
    for(int k=0;k<4;k++){
        int x=30+60*k,held=(ui.held>>(20+k))&1;
        int v=clamp(ui.level[k],0,100);
        uint16_t c=hp_color[k];
        cv_rect(x-26,49,52,77,HP_WELL);
        hp_center(x,50,&FONT_B,hp_colors[k+1],c);
        for(int j=0;j<10;j++){
            int mid=x+(k%2?1:-1)*(j-4)*2;
            int n=span[j],y=104-4*j;
            int fill=clamp((v-10*j)*2*n/10,0,2*n);
            cv_rect(mid-n,y,2*n,3,HP_GRID);
            if(fill)cv_rect(mid-fill/2,y,fill,3,c);
        }
        cv_rect(x-26,109,52,17,held?c:HP_GRID);
        hp_center(x,109,&FONT_B,notes[k],held?HP_INK:C_WHITE);
        if(ui.pin[k])cv_rect(x+16,115,5,5,held?HP_INK:c);
    }
}
static void hp_morph(void){
    static const int positions[]={0,32,64,100};
    int m=ui.p.morph,zone=hp_zone(m);
    int x=22+(m*196+50)/100;
    cv_rect(22,134,196,3,HP_MID);
    cv_rect(22,134,x-22,3,HP_LIME);
    for(int i=0;i<4;i++){
        int pos=22+(positions[i]*196+50)/100;
        cv_rect(pos-1,132,3,7,pos<=x?HP_LIME:HP_DIM);
        hp_center(pos,141,&FONT_B,hp_algos[i],i==zone?HP_LIME:HP_DIM);
    }
    cv_rect(x-4,130,9,11,HP_INK);
    cv_rect(x-2,130,5,11,C_WHITE);
}

static void hp_status(void){
    static const char *const hints[H_PAGES]={
        "SEL  FREEZE     REC  DISTURB","HOLD KEYS TO STEER","TAP EDIT FOR WINGS",
        "PLUCK AND BURST","CROSS MODULATION","DELAY AND REVERB","","STRIKES AND ROLLS"
    };
    int p=ui.page;
    cv_rect(5,161,48,18,HP_LIME);
    hp_center(29,162,&FONT_B,ui.wings?"WINGS":h_page_names[p],HP_INK);
    const char *tip=hints[p];
    uint16_t c=HP_DIM;
    if(ui.message&&(int32_t)(ui.message_end-plat_ms())>0){tip=ui.message;c=HP_GOLD;}
    else if(ui.failed){tip="SAVE FAILED";c=HP_FIRE;}
    else if(ui.queued){tip=ui.play?"STOP TO SAVE":"SAVING";c=HP_GOLD;}
    else if(ui.wings){
        if(ui.held&(15u<<20)){tip="HOLD + F5 TO PIN";c=HP_SEA;}
        else if(hp_pinned()){tip="PINNED    F5 TO CLEAR";c=HP_GOLD;}
        else tip="HOLD C#5 TO E5";
    }else if(p==H_GLO){
        char s[16];
        cv_text(67,162,&FONT_B,"CPU",HP_DIM);
        int x=cv_text(98,162,&FONT_B,hp_num(s,clamp((int)plat_cpu_pct(),0,999)),C_WHITE);
        cv_text(x,162,&FONT_B,"%",HP_DIM);
        cv_text(148,162,&FONT_B,"XRUN",HP_DIM);
        uint32_t missed=plat_xruns();
        hp_right(233,162,&FONT_B,hp_num(s,missed>99999?99999:(int)missed),missed?HP_FIRE:C_WHITE);
        return;
    }else if(p==H_HOME&&!ui.play)tip=ui.focus==2?"PLAY TO START   /   SHOW A":"PLAY TO START";
    else if(p==H_HOME&&ui.freeze)tip="SEL TO RELEASE";
    else if(p==H_HOME&&ui.focus==2)tip="EDIT BOTH   /   SHOW A";
    const felucca_font_t *f=text_w(&FONT_B,tip)<=174?&FONT_B:&FONT_XS;
    hp_center(147,162,f,tip,c);
}

static void hp_knobs(void){
    static const int hi[H_PAGES][4]={
        {900,100,100,100},{11,8,24,100},{100,100,100,100},{100,100,100,100},
        {100,100,100,100},{750,88,100,100},{220,7,7,7},{100,100,100,5}
    };
    int p=ui.page;
    for(int k=0;k<4;k++){
        int x=30+60*k;
        int v=hp_knob(k),end=hi[p][k],start=0;
        const char *caption=ui.wings?hp_wing_labels[k]:hp_labels[p][k];
        if(k==0){
            if(p==H_HOME)start=10;
            if(p==H_FX||p==H_GLO)start=40;
            if(hp_sync()){caption="SYNC";v=hp_sync();end=7;start=0;}
        }else if((p==H_SEQ&&k==3)||(p==H_ARP&&k==2))start=1;
        cv_rect(x-26,184,52,52,HP_WELL);
        hp_center(x,187,&FONT_XS,caption,hp_color[k]);
        char temp[16];
        const char *val=hunt_value(k,temp);
        int big=text_w(&FONT_M,val)<=49;
        hp_center(x,big?203:207,big?&FONT_M:&FONT_B,val,C_WHITE);
        cv_rect(x-26,233,52,3,HP_MID);
        cv_rect(x-26,233,clamp((v-start)*52/(end-start),0,52),3,hp_color[k]);
    }
}

void hunt_panel(void){
    cv_begin(240,240,HP_INK);
    hp_header();
    if(ui.wings)hp_wings();
    else hp_scope();
    hp_morph();
    hp_status();
    hp_knobs();
    uint32_t btn=ui.buttons|(1u<<h_pages[ui.page]);
    uint32_t lit=ui.held,dim=127u<<20;
    if(ui.play)btn|=LED_PLAY_GREEN;
    if(ui.freeze)btn|=1u<<B_SEL;
    if(ui.queued||ui.failed)btn|=1u<<B_SAVE;
    if(ui.p.oct)btn|=1u<<(ui.p.oct>0?B_OCTUP:B_OCTDN);
    if(ui.p.v[H_ARP][1])for(int k=0;k<20;k++)
        if((5+k)%12==ui.p.v[H_ARP][0])dim|=1u<<k;
    if(ui.wings){
        if(hp_pinned())lit|=1u<<24;
        for(int i=0;i<4;i++)if(ui.pin[i])lit|=1u<<(20+i);
    }else for(int i=0;i<2;i++)if(ui.flash[i])lit|=1u<<(20+i);
    plat_lights(btn,lit,0,dim,2);
    if(ui.wings){
        uint32_t glow=0;
        for(int i=0;i<4;i++)if(ui.level[i])glow|=1u<<(20+i);
        plat_lights_mid(0,glow);
    }
    cv_blit(0,0);
}
