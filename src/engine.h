// SPDX-License-Identifier: GPL-3.0-only
// Independent embedded implementation. The hardware divides a 24 MHz clock by 544.
#ifdef PLAT_HOST
#define HS_FS 44100.f
#else
#define HS_FS ((float)FM1_AUDIO_RATE_NUM / (float)FM1_AUDIO_RATE_DEN)
#endif
#define HS_Q32 4294967296.f
typedef struct {
    uint32_t phase[11],step[11];
    float weight[11];
    uint8_t root;
} hs_bank;
static struct {
    hs_bank osc[2];
    int active;
    uint32_t left, total;
    float env, master, gain[11][2], delta[11][2];
    uint32_t free_phase[3];
    float bar;
    volatile float period;
    int linked;
    uint8_t midi[128], velocity;
#ifdef PLAT_HOST
    float phase[3];
    unsigned blocks;
    int64_t block_us;
    float beat_step;
#endif
} audio_hs;
// Single writer from the audio interrupt. The UI only samples the latest phase.
static volatile uint32_t hs_scope_pos[3];
static volatile uint8_t hs_fading;
static float hs_bound(float x) {return x<0?0:x>1?1:x;}
static float hs_sine(uint32_t p) {
    unsigned i=p>>21;
    float f=(float)(p&2097151u)*(1.f/2097152);
    return hs_sin[i]+f*(hs_sin[i+1]-hs_sin[i]);
}
static float hs_voice_hz(unsigned root,unsigned voice) {
    static const float ratio[11]={.5f,1,1.12246f,1.25992f,1.33484f,1.49831f,2,2.24492f,4,.25f,1.681793f};
    return hs_hz[root]*ratio[voice];
}
static void hs_tune(hs_bank *b,unsigned root) {
    b->root=root;
    for(int v=0;v<11;v++){
        float hz=hs_voice_hz(root,v);
        b->step[v]=(uint32_t)(hz*(HS_Q32/HS_FS)+.5f);
        // sqrt(400/f) by bounded iteration, outside the oscillator loop.
        float x=400.f/hz,w=1;
        if(x<1) for(int i=0;i<5;i++)w=.5f*(w+x/w);
        b->weight[v]=w;
    }
}
static void hs_notes(void) {
    uint32_t msg; int port,changed=0;
    while(plat_midi_in(&msg,&port)){
        int s=(msg>>8)&240,k=(msg>>16)&127,vel=(msg>>24)&127;
        if(s==144||s==128){audio_hs.midi[k]=s==144?vel:0;changed=1;}
        if(s==176&&(k==120||k==123)){memset(audio_hs.midi,0,128);changed=1;}
    }
    if(changed){
        uint8_t m=0;
        for(unsigned i=0;i<128;i++) if(audio_hs.midi[i]>m)m=audio_hs.midi[i];
        hs_midi=audio_hs.velocity=m;
    }
}
// Use Link's continuous musical timeline, independent of remote transport.
// Read one published snapshot, extrapolate it to block time and coast on loss.
static float hs_clock(const hs_sound *s, unsigned n) {
    fml_frame f=fml_status();
    uint32_t age=(uint32_t)plat_link_now()-f.us;
    if(!fml_enabled()){audio_hs.linked=0;audio_hs.period=0;}
    float adjust=0;
    if(fml_enabled() && f.valid && age<250000 && f.period>=200000 && f.period<=1500000){
        audio_hs.period=(float)f.period;
        float target=f.phase*.000001f+age/audio_hs.period;
        if(target>=4)target-=4;
        if(!audio_hs.linked){audio_hs.bar=target;audio_hs.linked=1;}
        float e=target-audio_hs.bar;
        if(e>2)e-=4;
        if(e< -2)e+=4;
        // Follow small clock corrections gradually. Large timeline changes
        // re-anchor immediately, with the same smoothed voice gains as edits.
        if(e>.1f||e<-.1f)audio_hs.bar=target;
        else adjust=e*.125f/n;
    }
    return (audio_hs.period>0?1000000.f/audio_hs.period:s->bpm/60.f)/HS_FS+adjust;
}
static inline float hs_fold(float y,unsigned amount){
    float z=y*(1.f+.11f*amount)+13.f;
    z-=4.f*(int)(z*.25f);
    return z<2?z-1:3-z;
}
static void hs_controls(const hs_sound *s,unsigned len,float beat_step) {
    float mod[3];
    for(int l=0;l<3;l++){
        const hs_lfo *p=s->tone.lfo+l;
        float ph=audio_hs.bar*(.25f*(1u<<p->div));
        ph-=(unsigned)ph;
        uint32_t pos=p->sync?(uint32_t)(ph*HS_Q32):audio_hs.free_phase[l];
        hs_scope_pos[l]=pos;
        float y=hs_sine(pos+0x40000000u);
        if(l==2)y=hs_fold(y,s->tone.fold);
        mod[l]=p->on?y*p->depth:0;
        audio_hs.free_phase[l]+=(uint32_t)(hs_rates[p->rate]*(HS_Q32/HS_FS)*len+.5f);
#ifdef PLAT_HOST
        audio_hs.phase[l]=pos*(1.f/HS_Q32);
#endif
    }
    audio_hs.bar+=beat_step*len;
    if(audio_hs.bar>=4)audio_hs.bar-=4;
    if(audio_hs.bar<0)audio_hs.bar+=4;
    for(int v=0;v<11;v++){
        const hs_voice *p=s->tone.v+v;
        float a=p->level,b=p->pan;
        for(int l=0;l<3;l++){
            if(p->amp[l])a+=mod[l];
            if(p->move[l])b+=mod[l];
        }
        a=hs_bound(a*.01f);
        uint32_t pan=(uint32_t)(hs_bound(b*.01f)*1073741824.f);
        for(int c=0;c<2;c++){
            float g=a*hs_sine(c?pan:0x40000000u-pan);
            audio_hs.delta[v][c]=(g-audio_hs.gain[v][c])*(100.f/HS_FS);
        }
    }
}
static float hs_sample(hs_bank *b,int v) {
    uint32_t p=b->phase[v];
    b->phase[v]+=b->step[v];
    return hs_sine(p+0x40000000u)*b->weight[v];
}
void app_render(int32_t *lr,uint32_t n,uint32_t master) {
    if(!n)return;
    const hs_sound *s=&hs_bus[hs_current];
    __asm__ volatile("" ::: "memory");
    hs_notes();
    float target=s->gate/7.f,velocity=audio_hs.velocity*(1.f/127);
    if(velocity>target)target=velocity;
    if(s->mute)target=0;
    // Keep the digital master at zero until playback. The pot sets the live gain.
    if(!target&&!hs_tail)master=0;
    // Fixed 10 ms full-scale ramp keeps playback and note edges click-free.
    const float speed=100.f/HS_FS;
    float step=hs_clock(s,n);
    if(!audio_hs.left && audio_hs.osc[audio_hs.active].root!=s->root){
        int dest=1-audio_hs.active;
        hs_tune(&audio_hs.osc[dest],s->root);
        audio_hs.left=audio_hs.total=(uint32_t)(HS_FS*hs_times[s->tone.transition]);
        if(!audio_hs.left || (audio_hs.env==0 && !hs_tail)){audio_hs.active=dest;audio_hs.left=0;}
    }
    float inv=audio_hs.left?1073741824.f/audio_hs.total:0;
    for(unsigned i=0;i<n;i++){
        if(!(i&7))hs_controls(s,n-i<8?n-i:8,step);
        float t=target-audio_hs.env;
        audio_hs.env+=t>speed?speed:t< -speed?-speed:t;
        audio_hs.master+=(master*(1.f/4096)-audio_hs.master)*.004f;
        int bank=audio_hs.active;
        float a=1,b=0,L=0,R=0;
        if(audio_hs.left){
            uint32_t p=(uint32_t)(audio_hs.left*inv);
            a=hs_sine(p);b=hs_sine(0x40000000u-p);
        }
        for(int v=0;v<11;v++){
            float x=hs_sample(&audio_hs.osc[bank],v)*a;
            if(audio_hs.left)x+=hs_sample(&audio_hs.osc[1-bank],v)*b;
            L+=x*(audio_hs.gain[v][0]+=audio_hs.delta[v][0]);
            R+=x*(audio_hs.gain[v][1]+=audio_hs.delta[v][1]);
        }
        if(audio_hs.left && !--audio_hs.left)audio_hs.active=1-bank;
        float scale=audio_hs.master*audio_hs.env*(8300000.f/11.f);
        *lr++=(int32_t)(L*scale);*lr++=(int32_t)(R*scale);
    }
    hs_tail=audio_hs.env>0;hs_fading=!!audio_hs.left;
#ifdef PLAT_HOST
    audio_hs.blocks++;
    audio_hs.block_us=plat_link_now();
    audio_hs.beat_step=step;
#endif
}
