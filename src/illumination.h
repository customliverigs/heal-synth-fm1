// SPDX-License-Identifier: GPL-3.0-only
// The lake is a single RGB565 plate. Light, surface waves and the scope run
// only on the display thread. No frame queue or audio-driven frame pacing.
#define NIGHT RGB(3,10,23)
#define CREAM RGB(255,245,214)
#define GOLD RGB(255,201,122)
#define MIST RGB(156,221,221)
#define AQUA RGB(74,219,207)
#define SCARLET RGB(255,76,85)
static uint16_t hs_blend(uint16_t a,uint16_t b,unsigned t){
    unsigned r=((a>>11)*(255-t)+(b>>11)*t+127)/255;
    unsigned g=(((a>>5)&63)*(255-t)+((b>>5)&63)*t+127)/255;
    unsigned v=((a&31)*(255-t)+(b&31)*t+127)/255;
    return (uint16_t)((r<<11)|(g<<5)|v);
}
static void hs_typeset(unsigned idx,int top,uint16_t ink){
    uint16_t palette[16];
    for(int i=0;i<16;i++)palette[i]=swap16(hs_blend(NIGHT,ink,i*17));
    unsigned px=top*240;
    for(unsigned n=hs_off[idx];n<hs_off[idx+1];n++){
        unsigned run=hs_art[n],end=px+(run&4095),c=run>>12;
        if(!c)px=end;
        else while(px<end)cv_px[px++]=palette[c];
    }
}
static void hs_glint(int x,int y,uint16_t ink,int a){
    if((unsigned)x>=240||(unsigned)y>=cv_h||a<=0)return;
    uint16_t *p=cv_px+240*y+x;
    *p=swap16(hs_blend(swap16(*p),ink,a>255?255:a));
}
static void hs_spark(int x,int y,uint16_t ink,int a){
    hs_glint(x,y,CREAM,a);
    for(int i=1;i<=3;i++){
        hs_glint(x-i,y,ink,a>>(i+1));hs_glint(x+i,y,ink,a>>(i+1));
        hs_glint(x,y-i,ink,a>>i);hs_glint(x,y+i,ink,a>>i);
    }
}
static float hs_wave(unsigned n){return hs_sin[n&2047];}
static void hs_lake(unsigned frame){
    unsigned pulse=frame*16; // 6.4 s breath at 20 frames/s
    int inhale=(int)(128+127*hs_wave(pulse));
    int power=FML_HOST_PLAYING()?255:154;
    uint8_t rim[256];
    // A narrow edge of light with a diffuse halo beyond the engraved sun.
    int radius=109+inhale/5;
    for(int i=0;i<256;i++){
        int d=i-radius;
        if(d<0)d=-d;
        int bright=d<6?134-d*21:0;
        if(d<36)bright+=(36-d)*(55+inhale/7)/36;
        rim[i]=(uint8_t)((bright*power)>>8);
    }
    for(int top=0;top<102;top+=51){
        cv_begin(240,51,NIGHT);
        memcpy(cv_px,hs_scene+top*240,51*240*2);
        for(int j=0;j<51;j++){
            int y=top+j;
            if(y<69){
                for(int x=0;x<64;x++){
                    int a=rim[hs_radius[y*64+x]];
                    if(a){hs_glint(119-x,j,GOLD,a);hs_glint(120+x,j,GOLD,a);}
                }
            }
            // Receding wave fronts on the lake, with perspective-dependent spacing.
            if(y>=78){
                int dy=y-78;
                float wave=hs_wave(dy*174-frame*38);
                int spread=32+dy*3,offset=(int)(12*hs_wave(y*377+frame*18));
                for(int x=-spread;x<=spread;x++){
                    int falloff=spread-(x<0?-x:x);
                    int a=(int)((.5f+.5f*wave)*(24+inhale/3)*falloff/spread);
                    hs_glint(120+x+offset,j,CREAM,a);
                }
                if(dy>=13)for(int x=0;x<240;x++)hs_glint(x,j,NIGHT,(dy-13)*25);
            }
            if(y<4)for(int x=0;x<240;x++)hs_glint(x,j,NIGHT,(4-y)*55);
        }
        // Fine orbiting light on the crown; leave the figure unobstructed.
        for(int n=0;n<28;n++){
            unsigned turn=frame*4+73*n;
            int x=120+(int)(40*hs_wave(turn+512));
            int y=44+(int)(40*hs_wave(turn));
            if(y>5&&y<54)hs_spark(x,y-top,GOLD,(int)(108+82*hs_wave(3*turn+pulse)));
        }
        for(int i=0;i<36;i++){
            unsigned life=(frame*(1u+(i%2))+i*83)&127;
            int side=i&1?1:-1;
            int x=120+side*(31+(int)((i*37u)%80)+(int)(4*hs_wave(frame*11+i*45)));
            int y=77-(int)(life*72/128);
            int a=(int)((100+80*hs_wave(i*806+frame*27))*hs_wave(life*8));
            hs_spark(x,y-top,(i%3)?GOLD:AQUA,a);
        }
        // The heart light rises gently with the expanding halo.
        for(int j=-5;j<=5;j++)for(int i=-5;i<=5;i++){
            int d=i*i+j*j;
            if(d<=25)hs_glint(120+i,53+j-top,GOLD,(25-d)*(inhale+28)/42);
        }
        hs_spark(120,53-top,CREAM,85+inhale);
        for(int i=0;i<8;i++){
            int y=80+2*i-top;
            int x=120+(int)(hs_wave(frame*16+i*443)*(14+3*i));
            int a=(int)(80+78*hs_wave(frame*31+i*460));
            for(int k=-4;k<=4;k++)hs_glint(x+k,y,CREAM,a*(5-(k<0?-k:k))/5);
        }
        cv_blit(0,50+top);
    }
}
// A continuous shape stays readable even at high rates. A bright bead follows
// the actual phase. The same fold law drives the audio and the trace.
static void hs_ribbon(unsigned frame){
    int l=ui_hs.lfo;
    int scope=ui_hs.page==HS_LFO || ui_hs.page==HS_VOICE;
    const hs_lfo *lf=&ui_hs.sound.tone.lfo[l];
    uint32_t phase=hs_scope_pos[l];
    int cursor=12+(int)((phase>>16)*215u>>16);
    int last[3]={25,25,25};
    cv_begin(240,50,NIGHT);
    for(int x=12;x<=227;x++){
        int i=x-12;
        float window=hs_wave(i*1024/215);
        for(int line=0;line<3;line++){
            float wave;
            if(scope){
                float z=hs_wave(512+i*2048/215);
                if(l==2)z=hs_fold(z,ui_hs.sound.tone.fold);
                wave=z*(.43f+.57f*lf->depth*.01f);
                if(line<2)wave*=.52f+.2f*line;
            }else{
                wave=window*(.74f*hs_wave(frame*13+i*14+line*306)+.26f*hs_wave(i*32-frame*9));
            }
            int y=25-(int)(wave*19);
            uint16_t ink=line==2?GOLD:line==1?AQUA:RGB(92,117,209);
            int a=line==2?(scope&&!lf->on?85:250):85+line*45;
            int start=last[line];
            if(x==12)start=y;
            int dir=start<=y?1:-1;
            for(int r=start;;r+=dir){
                hs_glint(x,r,ink,a);
                hs_glint(x,r-1,ink,a/4);hs_glint(x,r+1,ink,a/4);
                if(r==y)break;
            }
            last[line]=y;
            if(line==2 && scope && lf->on && x==cursor){
                for(int j=-5;j<=5;j++)for(int k=-5;k<=5;k++)
                    hs_glint(x+k,y+j,GOLD,157-6*(k*k+j*j));
                hs_spark(x,y,CREAM,255);
            }
        }
    }
    cv_blit(0,50);
}
