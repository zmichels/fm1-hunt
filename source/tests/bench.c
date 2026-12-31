/* HUNT standalone audio bench. Direct snapshots emulate the panel at valid
 * extremes. The host times are for regression only. Check XRUN on the FM-1. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "hunt.h"
#include "app.h"

enum { FS=44100, FULL=8388607, MAX_BLOCKS=40000 };
#define BLOCKS(seconds) (((seconds)*FS+APP_BLOCK-1)/APP_BLOCK)
static uint64_t timings[MAX_BLOCKS];
static unsigned blocks;
static uint32_t digest=2166136261u;
static int32_t output[2*APP_BLOCK];
static int peak;
static const HPatch base={
    .v={{107,24,50,45}, {2,2,13,100}, {73,72,75,70}, {63,57,85,67},
        {43,32,22,21}, {375,63,79,74}, {100,0,0,0}, {100,100,80,4}},
    .homeB={164,25,34,49}, .morph=100,.drone=1
};
static uint64_t nanoseconds(void){
    struct timespec ts;
    if(clock_gettime(CLOCK_MONOTONIC,&ts)!=0)abort();
    return (uint64_t)ts.tv_sec*1000000000ull+(uint64_t)ts.tv_nsec;
}
static int by_time(const void *x,const void *y){
    uint64_t a=*(const uint64_t *)x,b=*(const uint64_t *)y;
    return (a>b)-(a<b);
}
static int render(unsigned gain){
    /* Any unwritten sample will also trip the signed 24-bit check. */
    for(unsigned i=0;i<2*APP_BLOCK;i++)output[i]=INT32_MAX;
    assert(blocks<MAX_BLOCKS);
    uint64_t start=nanoseconds();
    hunt_audio(output,APP_BLOCK,gain);
    timings[blocks++]=nanoseconds()-start;
    int top=0;
    for(unsigned i=0;i<2*APP_BLOCK;i++){
        int32_t s=output[i];
        assert(s>=-FULL && s<=FULL);
        digest=(digest^(uint32_t)s)*16777619u;
        if(abs(s)>top)top=abs(s);
    }
    if(top>peak)peak=top;
    return top;
}
static void boot(int morph){
    hunt_init();
    ctl=(HInput){.p=base,.play=1,.reset=1,.velocity=100};
    ctl.p.morph=morph;
}
static void release(void){
    ctl.play=ctl.held=ctl.down=ctl.pressure=ctl.freeze=0;
    for(unsigned b=0;b<BLOCKS(10);b++)render(4096);
    int tail=0;
    for(unsigned b=0;b<BLOCKS(1);b++){
        int n=render(4096);
        if(n>tail)tail=n;
    }
    printf("  peak after 10s release %d / %d\n",tail,FULL);
    /* Below -60 dBFS over the whole last second, including any repeats. */
    assert(tail<FULL/1000);
}
static void anchors(void){
    static const int positions[]={0,32,64,100};
    static int8_t trace[BLOCKS(4)][2][3];
    static int32_t previous[BLOCKS(4)][2*APP_BLOCK];
    for(unsigned k=0;k<4;k++){
        boot(positions[k]);
        double power=0,delta=0;
        for(unsigned b=0;b<BLOCKS(4);b++){
            render(4096);
            for(int side=0;side<2;side++)for(int t=0;t<3;t++){
                if(k)assert(meters.sample[side][t]==trace[b][side][t]);
                trace[b][side][t]=meters.sample[side][t];
            }
            for(unsigned i=0;i<2*APP_BLOCK;i++){
                double s=output[i]/(double)FULL;
                double d=(output[i]-previous[b][i])/(double)FULL;
                power+=s*s;
                delta+=d*d;
                previous[b][i]=output[i];
            }
        }
        double count=BLOCKS(4)*APP_BLOCK*2.;
        assert(power>1e-8*count && delta>1e-8*count);
        printf("Morph %3d   RMS %6.1f dBFS",positions[k],10*log10(power/count));
        if(k)printf("   difference from prior %6.1f dBFS",10*log10(delta/count));
        putchar('\n');
    }
    puts("PASS  Shared motion at four morph anchors, distinct active audio");
    release();
}
static void colors(void){
    static int8_t trace[BLOCKS(5)][2][3];
    static int32_t original[BLOCKS(5)][2*APP_BLOCK];
    for(unsigned k=0;k<5;k++){
        boot(64);
        ctl.p.v[H_FX][2]=ctl.p.v[H_FX][3]=0;
        if(k)ctl.color[k-1]=100;
        double power=0,change=0,slope=0;
        int top=0;
        for(unsigned b=0;b<BLOCKS(5);b++){
            int t=render(4096);
            if(t>top)top=t;
            for(int side=0;side<2;side++)for(int a=0;a<3;a++){
                if(k)assert(meters.sample[side][a]==trace[b][side][a]);
                trace[b][side][a]=meters.sample[side][a];
            }
            for(unsigned i=0;i<2*APP_BLOCK;i++){
                double s=output[i]/(double)FULL;
                if(!k)original[b][i]=output[i];
                double d=(output[i]-original[b][i])/(double)FULL;
                double h=i>1?(output[i]-output[i-2])/(double)FULL:0;
                power+=s*s;change+=d*d;slope+=h*h;
            }
        }
        double count=BLOCKS(5)*APP_BLOCK*2.;
        assert(power>1e-6*count && (!k || change>1e-5*count));
        if(k)assert(meters.level[k-1]==100);
        printf("Color %u RMS %.1f dBFS peak %.1f dBFS slope %.1f dB, diff %.1f dBFS\n",k,
           10*log10(power/count),20*log10(top/(double)FULL),10*log10(slope/power),10*log10((change+.00001)/count));
    }
    boot(64);
    for(unsigned b=0;b<1000;b++){
        for(unsigned i=0;i<4;i++)ctl.color[i]=i==b/9%4?100:0;
        ctl.rise=b%101;ctl.fall=100-b%101;
        ctl.panic=b%17==1;
        ctl.play=(b%17)>5;
        render(4096);
        int sum=0;for(int i=0;i<4;i++)sum+=meters.level[i];
        assert(sum<=102);
    }
    for(unsigned i=0;i<4;i++)ctl.color[i]=0;
    ctl.fall=0;
    release();
    puts("PASS  Color changes preserve both bugs, manual bypass, held silence and panic");
}
static void extremes(void){
    boot(32);
    ctl.p=(HPatch){
        .v={{900,0,0,100},{11,8,24,100},{100,100,100,100},{100,100,100,100},
            {100,100,100,100},{750,88,100,100},{220,7,7,0},{100,100,100,5}},
        .homeB={900,0,0,100},.oct=2
    };
    ctl.pressure=ctl.velocity=127;
    for(int i=0;i<4;i++)ctl.color[i]=25;
    for(unsigned b=0;b<BLOCKS(10);b++){
        /* Dense upper keys, tempo division extremes, live moves with
         * feedback, change the delay faster than its two heads can fade. */
        unsigned held=((b/10u)&1u)?0x03ffffffu:0x00080081u;
        if((b/123u)%6u==1)held|=1u<<26;
        ctl.down=held&~ctl.held;
        ctl.held=held;
        int sweep=(b/4u)%200u;
        ctl.p.morph=sweep>100?200-sweep:sweep;
        ctl.p.v[H_FX][0]=(b/2u)&1u?40:750;
        ctl.p.v[H_GLO][3]=(b/64u)%8u;
        ctl.p.v[H_GLO][0]=b<800?220:40;
        ctl.p.oct=(b/256u)&1u?2:-2;
        render(4096);
    }
    /* Test the quiet end of the gain ramp while the engines run hot. */
    for(unsigned b=0;b<BLOCKS(2);b++)render(0);
    assert(render(0)<FULL/1000);
    puts("PASS  Dense clocks, rolls, full mixer and feedback, gain to zero");
}
static uint32_t seed=0x7ab6d12bu;
static int pick(int lo,int hi){
    seed=1664525u*seed+1013904223u;
    return lo+(int)((seed>>8)%(unsigned)(hi-lo+1));
}
static void soak(void){
    static const int lo[H_PAGES][4]={{10},{0,0,1},{0},{0},{0},{40},{40},{0,0,0,1}};
    static const int hi[H_PAGES][4]={
        {900,100,100,100},{11,H_SCALE_COUNT-1,24,100},{100,100,100,100},{100,100,100,100},
        {100,100,100,100},{750,88,100,100},{220,7,7,7},{100,100,100,5}};
    boot(100);
    for(unsigned b=0;b<7200;b++){
        if(b%3u==0){
            for(int j=0;j<2;j++){
                int p=pick(0,H_PAGES-1),k=pick(0,3);
                int *row=p==H_HOME&&pick(0,1)?ctl.p.homeB:ctl.p.v[p];
                row[k]=pick(lo[p][k],hi[p][k]);
            }
            if(!pick(0,12))ctl.p.morph=pick(0,100);
            if(!pick(0,32))ctl.p.oct=pick(-2,2);
            if(!pick(0,48))ctl.p.drone^=1;
            unsigned held=pick(0,5)?ctl.held^(1u<<pick(0,NKEYS-1)):0;
            ctl.down=held&~ctl.held;
            ctl.held=held;
            for(int i=0;i<4;i++)ctl.color[i]=pick(0,25);
            ctl.rise=pick(0,100);ctl.fall=pick(0,100);
            ctl.pressure=pick(0,127);
            ctl.velocity=pick(1,127);
            ctl.freeze=!(b%96u);
            ctl.play=b%317u>12;
            ctl.panic=!(b%1203u);
            if(!(b%891u))ctl.reset=1;
        }
        render(4096);
    }
    puts("PASS  2400 deterministic key and control scans, starts, stops, holds and panic");
    ctl.p=base;
    release();
}
int main(void){
    anchors();
    colors();
    extremes();
    soak();
    qsort(timings,blocks,sizeof *timings,by_time);
    printf("PASS  %u blocks, %.2f s, peak %d / %d, digest %08x\n",
           blocks,blocks*APP_BLOCK/(double)FS,peak,FULL,digest);
    printf("Host timing per block (us)   median %.1f   p99 %.1f   max %.1f\n",
           timings[blocks/2]/1000.,timings[blocks*99/100]/1000.,timings[blocks-1]/1000.);
    return 0;
}
