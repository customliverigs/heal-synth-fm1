// SPDX-License-Identifier: GPL-3.0-only
int app_expect(const char *what,int *got){
#define HS_CHECK(w,x) if(!strcmp(w,what)){*got=(int)(x);return 1;}
    HS_CHECK("panel",fml_active())
    HS_CHECK("peer",fml_status().valid)
    HS_CHECK("sync_bpm",hs_session_bpm())
    HS_CHECK("local",ui_hs.sound.bpm)
    HS_CHECK("network",fml_enabled())
    HS_CHECK("page_id",ui_hs.page)
    HS_CHECK("pending",hs_hz[ui_hs.pending])
    HS_CHECK("confirmed",hs_hz[ui_hs.sound.root])
    HS_CHECK("playing_hz",hs_hz[audio_hs.osc[audio_hs.active].root])
    HS_CHECK("fading",hs_fading)
    HS_CHECK("gate",ui_hs.sound.gate)
    HS_CHECK("master_gain",audio_hs.master*4096)
    HS_CHECK("drone",ui_hs.drone)
    HS_CHECK("tail",hs_tail)
    HS_CHECK("fold",ui_hs.sound.tone.fold)
    HS_CHECK("transition",ui_hs.sound.tone.transition)
    HS_CHECK("depth",ui_hs.sound.tone.lfo[ui_hs.lfo].depth)
    HS_CHECK("focus",ui_hs.focus)
    HS_CHECK("voice",1+ui_hs.voice)
    HS_CHECK("source",1+ui_hs.lfo)
    HS_CHECK("vol_send",ui_hs.sound.tone.v[ui_hs.voice].amp[ui_hs.lfo])
    HS_CHECK("pan_send",ui_hs.sound.tone.v[ui_hs.voice].move[ui_hs.lfo])
    HS_CHECK("level",ui_hs.sound.tone.v[ui_hs.voice].level)
    HS_CHECK("pan",ui_hs.sound.tone.v[ui_hs.voice].pan)
    HS_CHECK("voice_tenths",hs_voice_hz(ui_hs.sound.root,ui_hs.voice)*10+.5f)
    HS_CHECK("lfo_enabled",ui_hs.sound.tone.lfo[ui_hs.lfo].on)
    HS_CHECK("rate_uhz",hs_rates[ui_hs.sound.tone.lfo[ui_hs.lfo].rate]*1000000+.5f)
    HS_CHECK("transition_ms",hs_times[ui_hs.sound.tone.transition]*1000+.5f)
    int assigned=0,partial=0;
    for(int v=0;v<11;v++)for(int l=0;l<3;l++){
        const hs_voice *voice=&ui_hs.sound.tone.v[v];
        assigned+=!!voice->amp[l]+!!voice->move[l];
        partial+=(voice->amp[l]&&voice->amp[l]!=100)+(voice->move[l]&&voice->move[l]!=100);
    }
    HS_CHECK("assigned",assigned)
    HS_CHECK("partial",partial)
    HS_CHECK("slot",ui_hs.slot+1)
    HS_CHECK("saved",ui_hs.disk.present)
    HS_CHECK("blocked",ui_hs.blocked)
    HS_CHECK("synced",ui_hs.sound.tone.lfo[ui_hs.lfo].sync)
    HS_CHECK("division",ui_hs.sound.tone.lfo[ui_hs.lfo].div)
    HS_CHECK("clocked",audio_hs.linked)
    HS_CHECK("renders",audio_hs.blocks)
    HS_CHECK("clock_bpm",audio_hs.period?(int)(60000000.f/audio_hs.period+.5f):0)
    HS_CHECK("midi_level",hs_midi)
    HS_CHECK("cuts",cv_cuts)
    HS_CHECK("network_protected",fml_store_error==2)
    if(!strcmp(what,"lfo_phase_us")){
        if(!fml_status().valid){*got=999999;return 1;}
        // Independent session reference at the start of the final control slice.
        int64_t time=audio_hs.block_us+((APP_BLOCK-8)*1000000LL)/44100;
        float beat=plat_link_phase(plat_link_beat_at(time),4000000)*.000001f;
        int worst=0;
        for(int l=0;l<3;l++){
            hs_lfo *p=&ui_hs.sound.tone.lfo[l];
            if(!p->sync)continue;
            float cycles=.25f*(1<<p->div);
            float err=audio_hs.phase[l]-beat*cycles;
            while(err<-.5f)err+=1;
            while(err>.5f)err-=1;
            int us=(int)((err<0?-err:err)*plat_link_mpb()/cycles);
            if(us>worst)worst=us;
        }
        *got=worst;return 1;
    }
#undef HS_CHECK
    return 0;
}
