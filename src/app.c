// SPDX-License-Identifier: GPL-3.0-only
#include "plates.h"
typedef struct { uint8_t level,pan,amp[3],move[3]; } hs_voice;
typedef struct { uint8_t on,sync,rate,div,depth; } hs_lfo;
typedef struct {
    hs_voice v[11];
    hs_lfo lfo[3];
    uint8_t fold,transition;
    // Preserve the on-disk layout of 0.1.0. Both retired timing bytes are ignored.
    uint8_t reserved[2];
} hs_patch;
_Static_assert(sizeof(hs_patch)==107,"Keep the 0.1.0 patch layout");
typedef struct {
    hs_patch patch;
    uint16_t local;
    uint8_t root;
} hs_slot;
typedef struct {
    uint32_t tag;
    hs_slot slot[8];
    uint8_t present,last;
} hs_memory;
typedef struct {
    hs_patch tone;
    uint16_t bpm;
    uint8_t root,gate,mute;
} hs_sound;
static hs_sound hs_bus[2];
static volatile unsigned hs_current;
static const uint8_t whites[]=PLAT_WHITE_KEYS,blacks[]=PLAT_BLACK_KEYS;
// Remap the panel only. Voice indices in DSP and saved sounds stay stable.
static const uint8_t key_voice[]={9,0,1,2,3,4,5,10,6,7,8};
static const uint8_t quick[]={0,1,5,6};
enum { HS_HOME,HS_MIX,HS_VOICE,HS_LFO,HS_TRANSITION,HS_MEM,HS_TEMPO };
static struct {
    hs_sound sound;
    hs_memory disk;
    int initial;
    uint32_t keys,buttons,expires;
    int page,pending,voice,lfo,focus,slot,dirty,drone,blocked,wait_up,changed;
    const char *message;
} ui_hs;
static void hs_publish(void){
    unsigned next=1-hs_current;
    hs_bus[next]=ui_hs.sound;
    __asm__ volatile("" ::: "memory");
    hs_current=next;
    ui_hs.dirty=1;
}
static void hs_stop(void){
    ui_hs.drone=ui_hs.sound.gate=0;
    hs_publish();
}
#define FML_STORE_OBJECT OBJ_NETWORKS
#define FML_FOLLOW_TRANSPORT 0
#define FML_HOST_PLAYING() (ui_hs.sound.gate || hs_midi || hs_tail)
#define FML_HOST_STOP() hs_stop()
#define FML_INVALIDATE() (ui_hs.dirty=1)
#define FML_PANEL_COLOR RGB(24,55,42)
static volatile uint8_t hs_tail,hs_midi;
#include "fm1_wifi_link.h"
#include "engine.h"

static void hs_page(int pg){
    ui_hs.page=pg;ui_hs.focus=-1;
    ui_hs.pending=ui_hs.sound.root;
    ui_hs.dirty=1;
}
void app_say(const char *a,const char *b){
    (void)b;
    if(!a)return;
    static char msg[26];
    fml_text_cpy(msg,a,sizeof msg);
    ui_hs.message=msg;ui_hs.expires=plat_ms()+1500;ui_hs.dirty=1;
}
static int hs_blank(unsigned offset){
    const uint8_t *p=plat_data(offset);
    if(!p)return 0;
    for(unsigned i=0;i<8192;i++)if(p[i]!=255)return 0;
    return 1;
}
#define HS_TAG 0x314c4148u
static int hs_valid(const hs_memory *m){
    if(m->tag!=HS_TAG||m->last>=8||!(m->present&(1u<<m->last)))return 0;
    for(int k=0;k<8;k++)if(m->present&(1u<<k)){
        const hs_slot *r=m->slot+k;
        if(r->root>8||r->local<40||r->local>300)return 0;
        const uint8_t *p=(const uint8_t *)&r->patch;
        for(unsigned i=0;i<sizeof(hs_patch);i++)if(p[i]>100)return 0;
        for(int l=0;l<3;l++)if(r->patch.lfo[l].div>4||r->patch.lfo[l].sync>1||r->patch.lfo[l].on>1)return 0;
    }
    return 1;
}
// Original standalone session, independent of saved patches and factory banks.
static void hs_initial(void){
    hs_sound *s=&ui_hs.sound;
    s->root=4;s->bpm=120;
    ui_hs.initial=1;
    s->tone.transition=60; // 1.20 seconds
    for(int v=0;v<11;v++)s->tone.v[v].pan=50;
    for(int l=0;l<3;l++)s->tone.lfo[l]=(hs_lfo){0,0,55+7*l,l,20};
}
static void hs_load(int slot){
    hs_sound *s=&ui_hs.sound;
    hs_patch *p=&s->tone;
    ui_hs.slot=slot;ui_hs.changed=0;
    ui_hs.initial=0;
    if(ui_hs.disk.present&(1u<<slot)){
        const hs_slot *r=ui_hs.disk.slot+slot;
        *p=r->patch;s->bpm=r->local;
        // A recalled tuning is a proposal, never a live retune.
        // Legacy FM-1 patches used proportional sends. Upgrade in RAM only.
        for(int v=0;v<11;v++)for(int l=0;l<3;l++){
            p->v[v].amp[l]=p->v[v].amp[l]?100:0;
            p->v[v].move[l]=p->v[v].move[l]?100:0;
        }
        ui_hs.pending=r->root;
    }else{
        memset(p,0,sizeof *p);
        p->transition=60;
        for(int v=0;v<11;v++)p->v[v].pan=50;
        static const uint8_t mix[8][4]={{24,80,42,18},{0,90,0,0},{42,75,0,25},{0,78,56,0},
            {36,64,32,22},{20,66,45,12},{24,80,28,35},{0,0,0,0}};
        for(int i=0;i<4;i++)p->v[quick[i]].level=mix[slot][i];
        for(int l=0;l<3;l++)p->lfo[l]=(hs_lfo){1,1,55+7*l,l,30};
        if(slot==0||slot==4||slot==5||slot==6){
            p->v[1].amp[0]=p->v[5].move[1]=p->v[6].amp[2]=100;
        }
        if(slot==4){p->v[3].level=25;p->v[8].level=10;}
        if(slot==5)for(int l=0;l<3;l++)p->lfo[l].sync=0;
        if(slot==6)p->fold=42;
        ui_hs.pending=s->root;
    }
}
static void hs_save(void){
    if(FML_HOST_PLAYING()){app_say("STOP TO SAVE","");return;}
    if(ui_hs.blocked){app_say("OTHER DATA - RAM ONLY","");return;}
    if(ui_hs.pending!=ui_hs.sound.root){app_say("SEL OR HOME FIRST","");return;}
    static hs_memory copy;
    copy=ui_hs.disk;
    copy.tag=HS_TAG;copy.last=ui_hs.slot;copy.present|=1u<<copy.last;
    hs_slot *r=&copy.slot[copy.last];
    r->patch=ui_hs.sound.tone;r->root=ui_hs.sound.root;r->local=ui_hs.sound.bpm;
    static hs_memory check;
    if(plat_store_save(OBJ_PATCH,&copy,sizeof copy) ||
       plat_store_load(OBJ_PATCH,&check,sizeof check)!=sizeof check ||
       memcmp(&check,&copy,sizeof copy)){app_say("SAVE FAILED","");return;}
    ui_hs.disk=copy;ui_hs.initial=0;ui_hs.changed=0;app_say("SLOT SAVED","");
}
void app_init(void){
    memset(&ui_hs,0,sizeof ui_hs);
    memset(&audio_hs,0,sizeof audio_hs);
    hs_current=hs_tail=hs_fading=hs_midi=0;
    hs_initial();
    if(plat_store_size(OBJ_PATCH)>0){
        if(plat_store_size(OBJ_PATCH)!=sizeof ui_hs.disk||plat_store_load(OBJ_PATCH,&ui_hs.disk,sizeof ui_hs.disk)!=sizeof ui_hs.disk||!hs_valid(&ui_hs.disk)){
            ui_hs.blocked=1;memset(&ui_hs.disk,0,sizeof ui_hs.disk);
        }
    }else ui_hs.blocked=!hs_blank(HS_SLOT);

    hs_tune(&audio_hs.osc[0],ui_hs.sound.root);
    hs_page(HS_HOME);
    hs_publish();
    fml_init();
    if(plat_store_size(OBJ_NETWORKS)<=0&&!hs_blank(HS_NET))fml_store_error=2;
}
void app_ui_init(void){fml_restore();ui_hs.dirty=1;}
void app_loop(void){fml_update();}
void app_panic(void){
    hs_stop();ui_hs.sound.mute=1;hs_publish();
    memset(audio_hs.midi,0,128);audio_hs.velocity=hs_midi=0;
}
static int hs_session_bpm(void){
    fml_frame f=fml_status();
    if(f.valid && f.period)return (60000000u+f.period/2)/f.period;
    if(fml_enabled() && audio_hs.period>0)return (int)(60000000.f/audio_hs.period+.5f);
    return ui_hs.sound.bpm;
}
static void hs_adjust(uint8_t *p,int d,int hi){*p=fml_clamp(*p+d,0,hi);}
static void hs_knob(int k,int d){
    hs_patch *p=&ui_hs.sound.tone;
    hs_voice *v=&p->v[ui_hs.voice];
    hs_lfo *l=&p->lfo[ui_hs.lfo];
    if(ui_hs.page==HS_HOME||ui_hs.page==HS_MEM){
        if(ui_hs.pending!=ui_hs.sound.root)return;
        hs_page(HS_MIX);
    }
    switch(ui_hs.page){
    case HS_MIX:hs_adjust(&p->v[quick[k]].level,d,100);break;
    case HS_VOICE:{
        uint8_t *a[]={&v->level,&v->pan,&v->amp[ui_hs.lfo],&v->move[ui_hs.lfo]};
        if(k<2)hs_adjust(a[k],d,100);
        else *a[k]=d>0?100:0;
        break;
    }
    case HS_LFO:
        if(k==0)l->on=d>0;
        if(k==1)l->sync=d>0;
        if(k==2){if(l->sync)hs_adjust(&l->div,d,4);else hs_adjust(&l->rate,d,100);}
        if(k==3)hs_adjust(&l->depth,d,100);
        break;
    case HS_TRANSITION:
        if(k!=2)return;
        hs_adjust(&p->transition,d,100);
        break;
    case HS_TEMPO:
        if(k==0){
            int bpm=fml_clamp(hs_session_bpm()+d,40,300);
            if(fml_enabled()){
                if(!fml_request_tempo_x10(bpm*10))app_say("NO LINK PEER","");
            }else ui_hs.sound.bpm=bpm;
        }else p->lfo[k-1].sync=d>0;
        break;
    default:return;
    }
    ui_hs.focus=k;ui_hs.changed=1;
}
static void hs_input(void){
    uint32_t b=plat_buttons(),keys=plat_keys();
    uint32_t down=b&~ui_hs.buttons,hit=keys&~ui_hs.keys;
    ui_hs.buttons=b;ui_hs.keys=keys;
#define HS_BTN(x) (down&(1u<<B_##x))
    int open=HS_BTN(GLO)&&!keys;
    if(fml_input(down,hit,open)){
        if(!fml_active()||open){hs_page(HS_HOME);ui_hs.wait_up=1;}
        return;
    }
    if(ui_hs.wait_up){
        for(int i=0;i<NE;i++)(void)plat_enc(i);
        if(!keys&&!b)ui_hs.wait_up=0;
        return;
    }
    int sel=plat_enc(EN_SELECT),algo=plat_enc(EN_ALGO),pr=plat_enc(EN_PRESET);
    int k[4],any=0;
    for(int i=0;i<4;i++){k[i]=plat_enc(EN_K1+i);any|=k[i];}
    unsigned gate=0;
    for(int i=9;i<16;i++)if(keys&(1u<<whites[i]))gate=i-8;
    if(!down&&!hit&&!any&&!sel&&!algo&&!pr && (ui_hs.drone||gate==ui_hs.sound.gate))return;
    ui_hs.message=0;
    if(HS_BTN(PLAY))ui_hs.drone=!ui_hs.drone;
    ui_hs.sound.gate=ui_hs.drone?7:gate;
    if(HS_BTN(HOME)){hs_page(HS_HOME);hs_publish();return;}
    if(HS_BTN(EDIT))hs_page(HS_MIX);
    if(HS_BTN(ENV))hs_page(HS_TRANSITION);
    if(HS_BTN(SEQ))hs_page(HS_TEMPO);
    if(HS_BTN(LFO)){
        if(ui_hs.page==HS_VOICE||ui_hs.page==HS_LFO){ui_hs.lfo=(ui_hs.lfo+1)%3;ui_hs.focus=-1;}
        else hs_page(HS_LFO);
    }
    if(HS_BTN(OCTDN)||HS_BTN(OCTUP)){
        ui_hs.lfo=(ui_hs.lfo+(HS_BTN(OCTDN)?2:1))%3;
        if(ui_hs.page!=HS_VOICE)hs_page(HS_LFO);
    }
    if(pr){
        hs_page(HS_MEM);
        hs_load(fml_clamp(ui_hs.slot+pr,0,7));
        if(ui_hs.pending!=ui_hs.sound.root)ui_hs.page=HS_HOME;
    }
    if(algo){
        if(ui_hs.page==HS_LFO && ui_hs.lfo==2){
            hs_adjust(&ui_hs.sound.tone.fold,algo,100);
            ui_hs.focus=4;
        }else{
            if(ui_hs.pending==ui_hs.sound.root){hs_page(HS_TRANSITION);ui_hs.focus=2;}
            hs_adjust(&ui_hs.sound.tone.transition,algo,100);
        }
        ui_hs.changed=1;
    }
    for(int i=0;i<11;i++)if(hit&(1u<<blacks[i])){hs_page(HS_VOICE);ui_hs.voice=key_voice[i];}
    if(sel && ui_hs.page==HS_VOICE){
        ui_hs.lfo=fml_clamp(ui_hs.lfo+sel,0,2);ui_hs.focus=-1;
    }else if(sel){
        ui_hs.page=HS_HOME;
        ui_hs.pending=fml_clamp(ui_hs.pending+sel,0,8);
    }
    for(int i=0;i<9;i++)if(hit&(1u<<whites[i])){hs_page(HS_HOME);ui_hs.pending=i;}
    if(HS_BTN(SEL)&&ui_hs.page==HS_HOME&&ui_hs.pending!=ui_hs.sound.root && !sel && !hit && !pr){
        if(hs_fading)app_say("WAIT FOR TRANSITION","");
        else {ui_hs.sound.root=ui_hs.pending;ui_hs.changed=1;}
    }
    for(int i=0;i<4;i++)if(k[i])hs_knob(i,k[i]);
    if(HS_BTN(SAVE))hs_save();
    hs_publish();
#undef HS_BTN
}
void app_input_only(void){hs_input();}
#include "display.h"
#ifdef PLAT_HOST
#include "expect.h"
#endif
