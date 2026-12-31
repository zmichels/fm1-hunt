#pragma once
#include "plat.h"
enum { H_HOME,H_ARP,H_EDIT,H_ENV,H_LFO,H_FX,H_GLO,H_SEQ,H_PAGES };
enum { H_TRACES=96,H_FACTORY=6,H_SCALE_COUNT=9 };
/* HOME per focus A, B, or BOTH. All other pages global.
 HOME  rate hundredths of Hz (10..900), cluster, slew, hunt (0..100)
 ARP   root (0=C), scale (0 free,1 chrom,2 min p,3 major p,4 minor,5 dorian,6 major,7 phryg,8 whole), span 1..24 semitones, pull 0..100
 EDIT  fin, square, ring, child (0..100, mix trims)
 ENV   brightness, decay, return, burst (0..100)
 LFO   A>B, B>A, chaos, drift (0..100)
 FX    ms (40..750), feedback (0..88), delay, reverb (0..100)
 GLO   bpm 40..220, A and B clock (0 free,1 .. 7 half,quarter,dotted eighth,eighth,triplet eighth,sixteenth,32nd), delay sync 0..7 same
 SEQ   density A, density B, chance of roll (0..100), repeats (1..5)
*/
typedef struct { int v[H_PAGES][4],homeB[4],morph,oct,drone; } HPatch;
typedef struct {
    HPatch p;
    int page,patch,focus,play,freeze,saved,queued,failed;
    uint32_t held,buttons,message_end;
    const char *message;
    /* signed -100..100, oldest to newest */
    int8_t trace[3][H_TRACES];
    int flash[2];
    /* Performance state stays out of HPatch. This preserves dev 1 storage. */
    int wings,wing[4],pin[4],level[4],hit[4];
    unsigned suppress;
} HPanel;
extern HPanel ui;
extern const uint8_t h_pages[H_PAGES];
extern const char *const h_presets[H_FACTORY+1];
void hunt_panel(void);
const char *hunt_value(int k,char *scratch);
const char *hunt_morph(int morph);
extern const char *const h_page_names[H_PAGES];
/* Audio receives a complete snapshot and takes pending press bits once. */
typedef struct {
    HPatch p;
    unsigned play,freeze,held,down,pressure,velocity;
    unsigned reset,panic;
    uint8_t color[4],rise,fall,gesture;
} HInput;
typedef struct { int8_t sample[2][3]; unsigned strikes[2]; uint8_t level[4]; } HView;
void hunt_init(void);
void hunt_audio(int32_t *lr,unsigned n,unsigned master);
extern HInput ctl;
extern HView meters;
void space_init(void);
void space_set(int ms,float feedback,float wet,float verb);
void space_sample(float *left,float *right);
int snap_load(HPatch *dst);
int snap_blocked(void);
int snap_write(const HPatch *p);
