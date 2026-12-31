/* One HUNT patch. Only the main loop should call these functions.
 * The SDK owns the A/B commit, CRC selection and post-write verification. */
#include "app.h"
#include "hunt.h"
#ifdef PLAT_HOST
#include <string.h>
#else
extern void *memcpy(void *,const void *,unsigned);
#endif

enum { TAG=0x544E5548u, VERSION=1, SECTOR_BYTES=4096, PAYLOAD=256 };
typedef struct {
    uint32_t tag,version,bytes;
    HPatch patch;
} Snapshot;
_Static_assert(sizeof(Snapshot)==168 && sizeof(Snapshot)<=PLAT_STORE_MAX,
               "Change snapshot version before changing the patch layout");
_Static_assert(HUNT_STORE_BASE>=PLAT_DATA_LO && HUNT_STORE_BASE+2*SECTOR_BYTES<=PLAT_DATA_HI &&
               !(HUNT_STORE_BASE&(SECTOR_BYTES-1)), "HUNT needs two complete data sectors");
static int blocked;

static int valid(const HPatch *p){
    static const int16_t lo[H_PAGES][4]={
        [H_HOME]={10,0,0,0},[H_ARP]={0,0,1,0},[H_FX]={40,0,0,0},
        [H_GLO]={40,0,0,0},[H_SEQ]={0,0,0,1}
    };
    static const int16_t hi[H_PAGES][4]={
        [H_HOME]={900,100,100,100},[H_ARP]={11,H_SCALE_COUNT-1,24,100},
        [H_EDIT]={100,100,100,100},[H_ENV]={100,100,100,100},
        [H_LFO]={100,100,100,100},[H_FX]={750,88,100,100},
        [H_GLO]={220,7,7,7},[H_SEQ]={100,100,100,5}
    };
    if(!p||p->oct < -2||p->oct>2||(unsigned)p->morph>100||(unsigned)p->drone>1)return 0;
    for(int i=0;i<=H_PAGES;i++){
        int page=i==H_PAGES?H_HOME:i;
        const int *v=i==H_PAGES?p->homeB:p->v[i];
        for(int j=0;j<4;j++)if(v[j]<lo[page][j]||v[j]>hi[page][j])return 0;
    }
    return 1;
}
static int recognized(const Snapshot *s){
    return s->tag==TAG && s->version==VERSION && s->bytes==sizeof *s && valid(&s->patch);
}
static int blank(const uint8_t *p,unsigned n){
    while(n--)if(*p++!=0xff)return 0;
    return 1;
}
/* The SDK can skip reading the older copy. Check its CRC too before
 * permitting an erase, using the store's CRC-32 polynomial. */
static uint32_t crc(const uint8_t *p,unsigned n){
    uint32_t v=0xffffffffu;
    while(n--){
        v^=*p++;
        for(int i=0;i<8;i++)v=(v>>1)^(0xedb88320u & (0u-(v&1u)));
    }
    return ~v;
}
/* An unrelated firmware may have used either offset. A valid winner can
 * still be recalled when the other sector is foreign or partially written.
 * Return -1 for read-only, 0 for both erased, 1 for an owned pair. */
static int inspect_pair(void){
    int present=0;
    for(unsigned k=0;k<2;k++){
        const uint8_t *p=plat_data(HUNT_STORE_BASE+k*SECTOR_BYTES);
        if(!p)return -1;
        if(blank(p,SECTOR_BYTES))continue;
        uint32_t h[8];
        Snapshot s;
        memcpy(h,p,sizeof h);
        if(h[0]!=0x30583058u||h[1]!=((k<<16)|OBJ_HUNT)||h[3]!=sizeof s||
           !blank(p+20,8)||!blank(p+sizeof h,PAYLOAD-sizeof h)||
           !blank(p+PAYLOAD+sizeof s,SECTOR_BYTES-PAYLOAD-sizeof s)||
           crc(p,28)!=h[7]||crc(p+PAYLOAD,sizeof s)!=h[4])return -1;
        memcpy(&s,p+PAYLOAD,sizeof s);
        if(!recognized(&s))return -1;
        present=1;
    }
    return present;
}

int snap_load(HPatch *dst){
    int state=inspect_pair(),n=plat_store_size(OBJ_HUNT);
    blocked=state<0;
    if(n<0){
        if(state!=0)blocked=1;
        return 0;
    }
    Snapshot s;
    if(n!=(int)sizeof s||plat_store_load(OBJ_HUNT,&s,sizeof s)!=n||!recognized(&s)){
        blocked=1;
        return 0;
    }
    if(dst)*dst=s.patch;
    return 1;
}
int snap_blocked(void){return blocked;}

static int same(const HPatch *p,const HPatch *q){
    const uint8_t *a=(const uint8_t *)p,*b=(const uint8_t *)q;
    for(unsigned i=0;i<sizeof *p;i++)if(a[i]!=b[i])return 0;
    return 1;
}
int snap_write(const HPatch *p){
    if(blocked||!valid(p))return -1;
    HPatch prev;
    int loaded=snap_load(&prev); /* Recheck ownership at the point of write. */
    if(blocked)return -1;
    if(loaded&&same(&prev,p))return 0;
    Snapshot s={TAG,VERSION,sizeof(Snapshot),*p};
    if(plat_store_save(OBJ_HUNT,&s,sizeof s)){
        if(inspect_pair()<0)blocked=1;
        return -1;
    }
    return 0;
}
