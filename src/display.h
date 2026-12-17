// SPDX-License-Identifier: GPL-3.0-only
#include "illumination.h"
static void hs_text(int cx,int y,const felucca_font_t *font,const char *s,uint16_t ink){
    if(text_w(font,s)>222)font=&FONT_B;
    if(text_w(font,s)>222)font=&FONT_XS;
    cv_text(cx-text_w(font,s)/2,y,font,s,ink);
}
static void hs_num(char *s,int n){char a[14];fml_int_text(n,a);fml_text_cat(s,a);}
static void hs_dec(char *s,float x,int digits){
    int d=1;for(int k=0;k<digits;k++)d*=10;
    int n=(int)(x*d+.5f);
    hs_num(s,n/d);
    if(d>1)fml_text_cat(s,".");
    while(d>1){d/=10;hs_num(s,(n/d)%10);}
}
static void hs_field_ink(int i,const char *label,const char *value,uint16_t ink){
    int x=30+i*60;
    const felucca_font_t *font=text_w(&FONT_M,value)<=46?&FONT_M:text_w(&FONT_B,value)<=46?&FONT_B:&FONT_XS;
    hs_text(x,6,ui_hs.page==HS_VOICE?&FONT_XS:&FONT_B,label,MIST);
    hs_text(x,36-font->h/2,font,value,ink);
    if(ui_hs.focus==i){
        cv_rect(x-27,1,54,2,SCARLET);cv_rect(x-27,51,54,2,SCARLET);
        cv_rect(x-27,1,2,52,SCARLET);cv_rect(x+25,1,2,52,SCARLET);
    }else cv_rect(x-16,51,32,2,RGB(40,112,115));
}
static void hs_field(int i,const char *label,const char *value){
    hs_field_ink(i,label,value,CREAM);
}
static void hs_switch(int i,const char *label,int enabled){
    hs_field_ink(i,label,enabled?"ON":"OFF",enabled?AQUA:RGB(148,169,182));
}
static void hs_fields(void){
    hs_patch *p=&ui_hs.sound.tone;
    hs_voice *v=&p->v[ui_hs.voice];hs_lfo *l=&p->lfo[ui_hs.lfo];
    const char *mix[]={"SUB","ROOT","5TH","OCT"};
    const char *div[]={"1 BAR","1/2","1/4","1/8","1/16"};
    char s[20]="";
    cv_begin(240,55,NIGHT);
    switch(ui_hs.page){
    case HS_MIX:
        for(int i=0;i<4;i++){fml_int_text(p->v[quick[i]].level,s);hs_field(i,mix[i],s);}
        break;
    case HS_VOICE:
        fml_int_text(v->level,s);hs_field(0,"LEVEL",s);
        s[0]=0;
        if(v->pan==50)fml_text_cat(s,"C");
        else {fml_text_cat(s,v->pan<50?"L":"R");hs_num(s,v->pan<50?100-2*v->pan:2*v->pan-100);}
        hs_field(1,"PAN",s);
        hs_switch(2,"VOL LFO",v->amp[ui_hs.lfo]);
        hs_switch(3,"PAN LFO",v->move[ui_hs.lfo]);
        break;
    case HS_LFO:
        hs_field(0,"LFO",l->on?"ON":"OFF");hs_field(1,"SYNC",l->sync?"ON":"OFF");
        if(l->sync)hs_field(2,"BEAT",div[l->div]);
        else {float hz=hs_rates[l->rate];hs_dec(s,hz,hz<.001f?5:hz<.01f?4:hz<.1f?3:2);hs_field(2,"HZ",s);}
        fml_int_text(l->depth,s);hs_field(3,"DEPTH",s);
        break;
    case HS_TRANSITION:
        hs_dec(s,hs_times[p->transition],2);
        fml_text_cat(s," S");
        hs_text(120,11,&FONT_L,s,CREAM);
        if(ui_hs.focus==2){
            cv_rect(54,3,132,2,SCARLET);cv_rect(54,50,132,2,SCARLET);
            cv_rect(54,3,2,49,SCARLET);cv_rect(184,3,2,49,SCARLET);
        }
        break;
    case HS_MEM:
        hs_text(120,11,&FONT_M,ui_hs.disk.present&(1<<ui_hs.slot)?"SAVED SOUND":"FACTORY SOUND",CREAM);
        break;
    case HS_TEMPO:
        fml_int_text(hs_session_bpm(),s);hs_field(0,"BPM",s);
        for(int i=1;i<4;i++){fml_text_cpy(s,"LFO ",sizeof s);hs_num(s,i);hs_field(i,s,p->lfo[i-1].sync?"SYNC":"FREE");}
        break;
    }
    cv_blit(0,100);
}
static void hs_source_picker(void){
    const hs_lfo *l=&ui_hs.sound.tone.lfo[ui_hs.lfo];
    int offset=l->on&&l->depth?17:0;
    hs_text(62+offset,32,&FONT_B,"SELECT LFO",MIST);
    for(int i=0;i<3;i++){
        int x=116+offset+27*i,selected=i==ui_hs.lfo;
        if(selected)cv_rect(x-11,30,22,18,GOLD);
        hs_text(x,32,&FONT_B,(const char *[]){"1","2","3"}[i],selected?NIGHT:CREAM);
    }
    if(!l->on||!l->depth)hs_text(208,32,&FONT_B,!l->on?"OFF":"0%",SCARLET);
}
static void hs_routes(void){
    const hs_voice *v=&ui_hs.sound.tone.v[ui_hs.voice];
    hs_text(60,12,&FONT_B,"ASSIGNED LFO",MIST);
    for(int pan=0;pan<2;pan++){
        const uint8_t *routes=pan?v->move:v->amp;
        int x=150+60*pan;
        for(int i=0;i<3;i++){
            const hs_lfo *src=&ui_hs.sound.tone.lfo[i];
            int on=routes[i];
            int cx=x+16*(i-1);
            hs_text(cx,12,&FONT_B,on?(const char *[]){"1","2","3"}[i]:"-",
                    !on?RGB(116,141,156):src->on&&src->depth?AQUA:GOLD);
            if(ui_hs.lfo==i)cv_rect(cx-5,27,10,1,GOLD);
        }
    }
}
static void hs_draw(unsigned frame,int full){
    static const char *names[]={"Calm octave","Pure tone","Low foundation","Open fifth","Garden","Slow motion","Folded orbit","Silent"};
    static const char *titles[]={"Grounding","Restoration","Release","Change","Love","Connection","Clarity","Intuition","Oneness"};
    char s[48]="";
    int pg=ui_hs.page,pending=ui_hs.pending!=ui_hs.sound.root;
    int active=FML_HOST_PLAYING();
    if(!full){
        if(pg==HS_HOME)hs_lake(frame);else hs_ribbon(frame);
        return;
    }
    cv_begin(240,50,NIGHT);
    if(pg==HS_HOME){
        hs_typeset(ui_hs.pending,2,GOLD);
        hs_typeset(9+ui_hs.pending,29,CREAM);
        cv_blit(0,0);
        hs_lake(frame);
        cv_begin(240,43,NIGHT);
        hs_typeset(18+ui_hs.pending,0,pending?GOLD:CREAM);
        for(int side=-1;side<=1;side+=2){
            int x=120+side*86;
            hs_spark(x,23,GOLD,220);
            for(int j=6;j<22;j++)hs_glint(x+side*j,23,GOLD,165-j*7);
        }
        cv_blit(0,152);
    }else{
        int title=pg==HS_MIX?0:pg==HS_VOICE?ui_hs.voice+1:pg==HS_LFO?12+ui_hs.lfo:pg==HS_TRANSITION?15:pg==HS_MEM?16:17;
        hs_typeset(27+title,1,GOLD);
        if(pg==HS_MIX)fml_text_cat(s,titles[ui_hs.sound.root]);
        if(pg==HS_MEM){hs_num(s,ui_hs.slot+1);fml_text_cat(s,"   ");fml_text_cat(s,names[ui_hs.slot]);}
        if(pg==HS_TRANSITION)fml_text_cat(s,"BETWEEN FREQUENCIES");
        if(pg==HS_TEMPO||pg==HS_LFO){
            fml_text_cat(s,!fml_enabled()?"LOCAL   ":fml_status().valid?"LINK   ":audio_hs.period?"COAST   ":"NO PEER   ");
            hs_num(s,hs_session_bpm());fml_text_cat(s," BPM");
        }
        if(pg==HS_VOICE)hs_source_picker();else hs_text(120,32,&FONT_B,s,MIST);
        cv_blit(0,0);
        hs_ribbon(frame);
        hs_fields();
        cv_begin(240,40,NIGHT);
        const char *hint=pg==HS_MIX?"UPPER KEY   EDIT VOICE":
            pg==HS_TEMPO?"GLO   WI-FI + LINK":pg==HS_LFO?"LFO   NEXT     SEQ   TEMPO":pg==HS_TRANSITION?"ALGORITHM  /  KNOB 3":
            "SAVE   STORE THIS SLOT";
        if(pg==HS_VOICE)hs_routes();
        else if(pg==HS_LFO && ui_hs.lfo==2){
            fml_text_cpy(s,"ALGORITHM    FOLD   ",sizeof s);
            hs_num(s,ui_hs.sound.tone.fold);fml_text_cat(s,"%");
            hs_text(120,12,&FONT_B,s,GOLD);
            if(ui_hs.focus==4){
                cv_rect(30,5,180,2,SCARLET);cv_rect(30,33,180,2,SCARLET);
                cv_rect(30,5,2,30,SCARLET);cv_rect(208,5,2,30,SCARLET);
            }
        }else hs_text(120,12,&FONT_B,hint,MIST);
        cv_blit(0,155);
    }
    cv_begin(240,45,NIGHT);
    s[0]=0;
    if(ui_hs.message)fml_text_cat(s,ui_hs.message);
    else if(pending || pg!=HS_HOME){
        if(pending)fml_text_cat(s,"SEL TO APPLY     ");
        fml_text_cat(s,hs_fading?"TO ":active?"PLAYING ":"READY ");
        hs_num(s,hs_hz[ui_hs.sound.root]);fml_text_cat(s," HZ");
    }else if(ui_hs.initial&&!ui_hs.changed){
        fml_text_cat(s,active?"K2   RAISE ROOT":"K2   ROOT     PLAY   DRONE");
    }else fml_text_cat(s,hs_fading?"TRANSITION":ui_hs.drone?"DRONE ON":active?"PLAYING":"PLAY   START DRONE");
    if(pg==HS_VOICE && !ui_hs.message){
        char pitch[16]="";
        hs_dec(pitch,hs_voice_hz(ui_hs.sound.root,ui_hs.voice),1);
        fml_text_cat(pitch," HZ");
        hs_text(120,0,&FONT_M,pitch,GOLD);
    }else{
        if(pending||ui_hs.message)cv_rect(8,0,224,21,RGB(146,57,17));
        hs_text(120,2,&FONT_B,s,pending||ui_hs.message?CREAM:AQUA);
    }
    s[0]=0;fml_text_cat(s,fml_enabled()?(fml_status().valid?"LINK":audio_hs.period?"COAST":"NO PEER"):"LOCAL");
    fml_text_cat(s,"  ");hs_num(s,hs_session_bpm());fml_text_cat(s," BPM     ");
    if(pg==HS_VOICE){
        fml_text_cat(s,"ROOT ");hs_num(s,hs_hz[ui_hs.sound.root]);fml_text_cat(s," HZ");
    }else if(ui_hs.initial)fml_text_cat(s,"INIT");
    else {fml_text_cat(s,"SLOT ");hs_num(s,ui_hs.slot+1);}
    if(ui_hs.changed)fml_text_cat(s," *");
    hs_text(120,24,&FONT_XS,s,MIST);cv_blit(0,195);
}
static void hs_lights(void){
    uint32_t b=ui_hs.drone?LED_PLAY_GREEN:0,keys=1u<<whites[ui_hs.sound.root],dim=0;
    if(ui_hs.pending!=ui_hs.sound.root){
        b|=1u<<B_SEL;
        if(plat_ms()%740<370)keys|=1u<<whites[ui_hs.pending];
        else dim|=1u<<whites[ui_hs.pending];
    }
    for(int i=0;i<9;i++)dim|=1u<<whites[i];
    for(int i=0;i<11;i++){
        int voice=key_voice[i];
        if(ui_hs.sound.tone.v[voice].level)dim|=1u<<blacks[i];
        if(ui_hs.page==HS_VOICE&&ui_hs.voice==voice)keys|=1u<<blacks[i];
    }
    if(ui_hs.page==HS_LFO)b|=1u<<B_LFO;
    if(ui_hs.page==HS_TEMPO)b|=1u<<B_SEQ;
    if(ui_hs.page==HS_TRANSITION)b|=1u<<B_ENV;
    if(ui_hs.page==HS_MIX)b|=1u<<B_EDIT;
    if(fml_status().valid)b|=1u<<B_GLO;
    plat_lights(b,keys|ui_hs.keys,ui_hs.changed?1u<<B_SAVE:0,dim,1);
}
void app_frame(void){
    static int old;
    static unsigned last_frame;
    hs_input();
    if(fml_frame_ui())return;
    if(ui_hs.message&&(int32_t)(plat_ms()-ui_hs.expires)>=0){ui_hs.message=0;ui_hs.dirty=1;}
    int status=hs_session_bpm()*32+16*fml_enabled()+8*fml_status().valid+4*hs_fading+2*hs_tail+!!hs_midi;
    unsigned frame=plat_ms()/50;
    int full=ui_hs.dirty||status!=old;
    if(full||frame!=last_frame){
        ui_hs.dirty=0;old=status;last_frame=frame;
        hs_draw(frame,full);
    }
    hs_lights();
}
