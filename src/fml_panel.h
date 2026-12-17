// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#if APP_CANVAS_PX < 14400
#error "Wi-Fi setup needs a 240 x 60 pixel canvas"
#endif
#ifndef FML_PANEL_COLOR
#define FML_PANEL_COLOR RGB(24,24,30)
#endif
static int fml_clamp(int x,int lo,int hi) { return x<lo ? lo : x>hi ? hi : x; }
static unsigned fml_text_len(const char *s) { unsigned i=0; while(s[i]) ++i; return i; }
static void fml_text_cpy(char *dst,const char *s,unsigned n) {
    while(n>1 && *s) { *dst++=*s++; --n; }
    *dst=0;
}
static int fml_text_same(const char *a,const char *b,unsigned n) {
    while(n--) { if(*a!=*b) return 0; if(!*a) break; ++a; ++b; }
    return 1;
}
static void fml_text_cat(char *dst,const char *s) {
    dst+=fml_text_len(dst);
    while(*s) *dst++=*s++;
    *dst=0;
}
static void fml_int_text(int v,char *out) {
    char t[11]; unsigned k=0,u=v<0 ? 0u-(unsigned)v : (unsigned)v;
    if(v<0) *out++='-';
    do { t[k++]=(char)('0'+u%10); } while((u/=10));
    while(k) *out++=t[--k];
    *out=0;
}
// Wi-Fi setup owns the panel while open. Never route passphrase gestures to MIDI.
enum { FML_PAGE_CLOSED, FML_PAGE_STATUS, FML_PAGE_SCAN, FML_PAGE_LIST, FML_PAGE_KEY, FML_PAGE_JOIN, FML_PAGE_SAVED, FML_PAGE_FORGET, FML_PAGE_CHANGE };
static struct {
    uint8_t page, row, count, bank, letter, len, redraw, requested, error, hidden;
    uint32_t since, drew, sweeps, failures;
    char name[33], pass[64];
} fml_panel PLAT_POOL;
static const char *const fml_panel_chars[] = {
    "abcdefghijklmnopqrstuvwxyz ", "ABCDEFGHIJKLMNOPQRSTUVWXYZ ",
    "0123456789!@#$%^&*()-_=+.,?", "[]{}<>/\\|:;'\"~`"
};
static const char *const fml_panel_states[] = {"OFF","STARTING","READY","JOINING","GETTING IP","CONNECTED","FAILED"};
static void fml_panel_clear(void) {
    volatile char *p = fml_panel.pass;
    for (unsigned i = 0; i < sizeof fml_panel.pass; i++) p[i] = 0;
    fml_panel.len = 0;
}
static void fml_panel_page(int page) {
    fml_panel_clear();
    fml_panel.page = page;
    fml_panel.since = plat_ms();
    fml_panel.row = fml_panel.hidden = fml_panel.error = fml_panel.requested = fml_panel.bank = fml_panel.letter = 0;
    fml_panel.redraw = 1;
    FML_INVALIDATE();
}
static void fml_panel_auto(void) {
    if (FML_ENABLED()) plat_wifi_mode(WIFI_MODE_AUTO);
}
static void fml_panel_scan(void) {
    if (!FML_ENABLED()) FML_SELECT(1);
    plat_wifi_mode(WIFI_MODE_MAN);
    if (plat_wifi_state() >= WIFI_ON) plat_wifi_leave();
    fml_panel_page(FML_PAGE_SCAN);
}
static void fml_panel_join(const char *key) {
    if (plat_wifi_join(fml_panel.name, key)) { fml_panel.error = 3; return; }
    fml_panel.failures = plat_wifi_fails();
    fml_panel_page(FML_PAGE_JOIN);
}
static void fml_panel_tick(void) {
    if (fml_panel.page == FML_PAGE_SCAN) {
        if (!fml_panel.requested && !plat_wifi_scan()) {
            fml_panel.requested = 1;
            fml_panel.sweeps = plat_wifi_scans();
        }
        if (fml_panel.requested && fml_panel.sweeps != plat_wifi_scans()) {
            fml_panel.count = 0;
            while (fml_panel.count < 64 && plat_wifi_found(fml_panel.count, 0, 0, 0)) fml_panel.count++;
            fml_panel_page(FML_PAGE_LIST);
        } else if (plat_ms() - fml_panel.since > 12000) {
            fml_panel_page(FML_PAGE_STATUS); fml_panel.error = 3; fml_panel_auto();
        }
    } else if (fml_panel.page == FML_PAGE_JOIN) {
        if (plat_wifi_state() == WIFI_CONNECTED) {
            fml_panel_page(FML_PAGE_STATUS); fml_panel_auto();
        } else if (plat_wifi_fails() != fml_panel.failures || plat_ms() - fml_panel.since > 30000) {
            plat_wifi_leave();
            fml_panel_page(FML_PAGE_STATUS); fml_panel.error = 4; fml_panel_auto();
        }
    }
}
static void fml_panel_append(char c) {
    if (fml_panel.len >= 63) { fml_panel.error = 2; return; }
    fml_panel.pass[fml_panel.len++] = c;
    fml_panel.error = 0;
}
static void fml_panel_input(uint32_t down, uint32_t keys) {
    int d = plat_enc(EN_SELECT), group = plat_enc(EN_K1);
    for (int k = 0; k < NE; k++) if (k != EN_SELECT && k != EN_K1) (void)plat_enc(k);
    if (d || group || down || keys) fml_panel.redraw = 1;
    if (down & ((1u<<B_HOME)|(1u<<B_GLO))) {
        int page = fml_panel.page;
        if (page == FML_PAGE_JOIN) plat_wifi_leave();
        if (page == FML_PAGE_KEY) { fml_panel_page(FML_PAGE_LIST); return; }
        fml_panel_page(page == FML_PAGE_STATUS ? FML_PAGE_CLOSED : FML_PAGE_STATUS);
        fml_panel_auto();
        return;
    }
    if (FML_BUSY()) {
        if (down & (1u<<B_PLAY)) FML_STOP();
        return;
    }
    int sel = down & (1u<<B_SEL), edit = down & (1u<<B_EDIT), save = down & (1u<<B_SAVE);
    switch (fml_panel.page) {
    case FML_PAGE_STATUS:
        if (sel) {
            if (plat_wifi_state() == WIFI_CONNECTED) fml_panel_page(FML_PAGE_CHANGE);
            else fml_panel_scan();
        } else if (edit) {
            fml_panel.count = 0;
            while (plat_wifi_saved(fml_panel.count, 0)) fml_panel.count++;
            fml_panel_page(FML_PAGE_SAVED);
        } else if (save) {
            FML_SELECT(!FML_ENABLED());
            fml_panel.error = 0;
        }
        break;
    case FML_PAGE_CHANGE:
        if (sel) fml_panel_scan();
        break;
    case FML_PAGE_SAVED:
        if (!fml_panel.count) break;
        fml_panel.row = fml_clamp(fml_panel.row+d, 0, fml_panel.count-1);
        if (edit && plat_wifi_saved(fml_panel.row,fml_panel.name)) fml_panel_page(FML_PAGE_FORGET);
        break;
    case FML_PAGE_FORGET:
        if (save) {
            for (int i=0; i<4; i++) {
                char name[33];
                if (plat_wifi_saved(i,name) && fml_text_same(name,fml_panel.name,33)) {
                    if (plat_wifi_joined_slot()==i) plat_wifi_leave();
                    plat_wifi_forget(i);
                    break;
                }
            }
            fml_panel_page(FML_PAGE_STATUS);
        }
        break;
    case FML_PAGE_LIST:
        if (down & (1u<<B_FX)) { fml_panel_scan(); break; }
        if (!fml_panel.count) break;
        fml_panel.row = fml_clamp(fml_panel.row+d, 0, fml_panel.count-1);
        if (d) fml_panel.error = 0;
        if (sel || edit) {
            struct plat_wifi_ap a;
            if (!plat_wifi_found_ap(fml_panel.row,&a) || a.sec != PLAT_WIFI_SEC_PSK ||
                !a.ssid_len || !plat_wifi_found(fml_panel.row,fml_panel.name,0,0) || fml_text_len(fml_panel.name)!=a.ssid_len) {
                fml_panel.error = 5;
            } else if (sel && plat_wifi_kept(fml_panel.name)) fml_panel_join(0);
            else fml_panel_page(FML_PAGE_KEY);
        }
        break;
    case FML_PAGE_KEY: {
        if (down & (1u<<B_FX)) fml_panel.hidden ^= 1;
        if (group) { fml_panel.bank = (fml_panel.bank + group) & 3; fml_panel.letter = 0; }
        const char *bank = fml_panel_chars[fml_panel.bank];
        int n = (int)fml_text_len(bank);
        fml_panel.letter = ((fml_panel.letter+d)%n+n)%n;
        if (edit && fml_panel.len) { fml_panel.pass[--fml_panel.len] = 0; fml_panel.error=0; }
        if (sel) fml_panel_append(bank[fml_panel.letter]);
        for (int i=0; i<n; i++) if (keys & (1u<<i)) fml_panel_append(bank[i]);
        if (save) {
            if (fml_panel.len < 8) fml_panel.error = 1;
            else fml_panel_join(fml_panel.pass);
        }
        break;
    }
    }
}
static void fml_panel_text(int x,int y,const char *s,uint16_t c) {
    cv_text(x,y,&FONT_XS,s,c);
}
static void fml_panel_name(int y,const char *s,uint16_t c) {
    char a[17];
    fml_text_cpy(a,s,17);
    cv_text(10,y,&FONT_B,a,c);
    if (fml_text_len(s)>16) cv_text(10,y+17,&FONT_B,s+16,c);
}
// Only real actions are mid-lit. GLO stays bright throughout the modal panel.
static uint32_t fml_panel_actions(void) {
    uint32_t b = 1u << B_HOME;
    if (FML_BUSY()) return b | (1u << B_PLAY);
    switch (fml_panel.page) {
    case FML_PAGE_STATUS: return b | (1u<<B_SEL) | (1u<<B_EDIT) | (1u<<B_SAVE);
    case FML_PAGE_LIST: return b | (1u<<B_FX) | (fml_panel.count ? (1u<<B_SEL) | (1u<<B_EDIT) : 0);
    case FML_PAGE_SAVED: return b | (fml_panel.count ? 1u<<B_EDIT : 0);
    case FML_PAGE_FORGET: return b | (1u<<B_SAVE);
    case FML_PAGE_CHANGE: return b | (1u<<B_SEL);
    case FML_PAGE_KEY:
        return b | (1u<<B_FX) | (fml_panel.len < 63 ? 1u<<B_SEL : 0) |
               (fml_panel.len ? 1u<<B_EDIT : 0) | (fml_panel.len >= 8 ? 1u<<B_SAVE : 0);
    default: return b;
    }
}
static void fml_panel_lights(void) {
    uint32_t b = fml_panel_actions();
    uint32_t keys = fml_panel.page == FML_PAGE_KEY && (b & (1u<<B_SEL)) ?
                    (1u << fml_text_len(fml_panel_chars[fml_panel.bank])) - 1u : 0;
    plat_lights(1u<<B_GLO,0,0,0,0);
    plat_lights_mid(b,keys);
}
// 21 cells per row, including real spaces. Never format the passphrase into a log or speech buffer.
static void fml_panel_field(void) {
    cv_rect(4,29,232,55,FML_PANEL_COLOR);
    for (int i=0; i<fml_panel.len; ++i) {
        int x=5+11*(i%21), y=30+18*(i/21);
        char glyph[2]={fml_panel.hidden ? '*' : fml_panel.pass[i],0};
        if (glyph[0]==' ') cv_rect(x+2,y+15,6,1,C_HI);
        else cv_text(x,y,&FONT_B,glyph,C_WHITE);
    }
    if (fml_panel.len<63) cv_rect(6+11*(fml_panel.len%21),32+18*(fml_panel.len/21),2,14,C_HI);
}
static void fml_panel_draw(void) {
    static const char *const errors[] = {"","MINIMUM 8 CHARACTERS","LIMIT 63 CHARACTERS","RADIO BUSY - RETRY",
                                         "JOIN FAILED - CHECK KEY","NEED WPA2 / VISIBLE NAME"};
    char t[48], v[16];
    if (!fml_panel.redraw && plat_ms()-fml_panel.drew<250) return;
    fml_panel.redraw = 0;
    fml_panel.drew = plat_ms();
    for (int band=0; band<4; band++) {
        cv_begin(240,60,C_BLACK);
        cv_oy = -band*60;
        cv_rect(0,0,240,27,FML_PANEL_COLOR);
        cv_text(9,5,&FONT_B,"WI-FI",C_HI);
        fml_panel_text(fml_panel.page==FML_PAGE_KEY ? 84 : 114,6,fml_panel.page==FML_PAGE_KEY ? "PASSWORD" : "ABLETON LINK",C_WHITE);
        const char *hint = "", *hint2 = "", *back = "PRESS HOME TO GO BACK";
        if (fml_panel.page == FML_PAGE_STATUS) {
            int st = plat_wifi_state();
            cv_text(10,36,&FONT_M,fml_panel_states[st],C_WHITE);
            fml_panel_name(65,plat_wifi_ssid(),C_HI);
            if (st == WIFI_CONNECTED) {
                fml_int_text(plat_wifi_rssi(),t); fml_text_cat(t," dBm");
                fml_panel_text(10,105,t,C_WHITE);
            } else if (st == WIFI_FAILED) fml_panel_text(10,105,plat_wifi_why(),C_AMB);
            fml_int_text((int)plat_link_peers(),t); fml_text_cat(t,plat_link_peers()==1 ? " PEER" : " PEERS");
            fml_panel_text(145,105,t,FML_PEER() ? C_HI:C_GRAY);
            fml_panel_text(10,130,fml_store_error==2 ? "OLD DATA - RAM ONLY" : fml_store_error ? "SAVE FAILED" :
                    fml_store_dirty ? "SAVE PENDING" : FML_ENABLED() ? "LINK ON" : "LINK OFF",C_AMB);
            hint = st == WIFI_CONNECTED ? "PRESS HOME TO EXIT" : "PRESS SEL TO SCAN";
            hint2 = st == WIFI_CONNECTED ? "PRESS SEL TO CHANGE NETWORK" : "PRESS EDIT FOR SAVED NETWORKS";
            back = st == WIFI_CONNECTED ? "EDIT SAVED    SAVE TURNS OFF" : FML_ENABLED() ? "SAVE TURNS OFF     HOME EXITS" : "SAVE TURNS ON     HOME EXITS";
        } else if (fml_panel.page==FML_PAGE_LIST || fml_panel.page==FML_PAGE_SAVED) {
            int saved = fml_panel.page==FML_PAGE_SAVED;
            fml_panel_text(10,35,saved ? "SAVED NETWORKS" : "CHOOSE A NETWORK",C_WHITE);
            if (fml_panel.count) {
                fml_int_text(fml_panel.row+1,t); fml_text_cat(t," / "); fml_int_text(fml_panel.count,v); fml_text_cat(t,v);
                fml_panel_text(10,59,t,C_WHITE);
                fml_panel_text(87,59,"TURN SELECT TO BROWSE",C_HI);
                int rssi=0;
                t[0]=0;
                if (saved) plat_wifi_saved(fml_panel.row,t);
                else plat_wifi_found(fml_panel.row,t,&rssi,0);
                fml_panel_name(81,t,C_HI);
                if (!saved) {
                    int known = plat_wifi_kept(t);
                    if (known) fml_panel_text(10,125,"SAVED",C_WHITE);
                    hint = known ? "PRESS SEL TO CONNECT" : "PRESS SEL FOR PASSWORD";
                    hint2 = known ? "EDIT NEW PASSWORD    FX RESCAN" : "PRESS FX TO SCAN AGAIN";
                    fml_int_text(rssi,t); fml_text_cat(t," dBm"); fml_panel_text(157,125,t,C_WHITE);
                }
            } else fml_panel_text(10,88,"NO NETWORKS FOUND",C_AMB);
            if (saved) hint = fml_panel.count ? "PRESS EDIT TO FORGET" : "PRESS HOME TO GO BACK";
            else if (!fml_panel.count) hint = "PRESS FX TO SCAN AGAIN";
            if (saved && !fml_panel.count) back = "";
        } else if (fml_panel.page==FML_PAGE_KEY) {
            fml_int_text(fml_panel.len,t); fml_text_cat(t,"/63");
            fml_panel_text(196,6,t,C_WHITE);
            fml_panel_field();
            const char *s=fml_panel_chars[fml_panel.bank];
            for (int i=0; s[i]; i++) {
                int x=9+25*(i%9), y=87+20*(i/9);
                char ch[2]={s[i],0};
                if (i==fml_panel.letter) cv_rect(x,y,21,19,C_HI);
                cv_text(x+5,y+1,&FONT_B,ch,i==fml_panel.letter?C_BLACK:C_WHITE);
            }
            hint=fml_panel.len==63 ? "PRESS SAVE TO CONNECT" :
                 s[fml_panel.letter]==' ' ? "PRESS SEL TO ADD SPACE" : "PRESS SEL TO ADD";
            hint2=fml_panel.len>=8 ? "EDIT DELETES    SAVE CONNECTS" : fml_panel.len ? "EDIT DELETES    MIN 8 CHARACTERS" : "8 TO 63 CHARACTERS";
            back=fml_panel.hidden ? "FX SHOWS PASSWORD    HOME BACK" : "FX HIDES PASSWORD    HOME BACK";
            if (!fml_panel.error) fml_panel_text(10,152,"K1 CHANGES GROUP    TURN SELECT TO PICK",C_WHITE);
        } else if (fml_panel.page==FML_PAGE_FORGET || fml_panel.page==FML_PAGE_CHANGE) {
            fml_panel_name(56,fml_panel.page==FML_PAGE_FORGET?fml_panel.name:plat_wifi_ssid(),C_WHITE);
            hint = fml_panel.page==FML_PAGE_FORGET ? "PRESS SAVE TO FORGET" : "PRESS SEL TO DISCONNECT";
        } else {
            cv_text(10,50,&FONT_M,fml_panel.page==FML_PAGE_SCAN?"SCANNING":"CONNECTING",C_HI);
            hint="PRESS HOME TO CANCEL"; back="";
            if (fml_panel.page==FML_PAGE_JOIN) fml_panel_name(85,fml_panel.name,C_WHITE);
            else fml_panel_text(10,90,"2.4 GHz    WPA2",C_GRAY);
        }
        if (fml_panel.error) fml_panel_text(10,154,errors[fml_panel.error],C_AMB);
        if (FML_BUSY()) { hint = "PRESS PLAY TO STOP"; hint2 = ""; back="PRESS HOME TO GO BACK"; }
        cv_rect(0,175,240,65,FML_PANEL_COLOR);
        cv_rect(0,175,240,25,C_HI);
        cv_text(10,179,&FONT_B,hint,C_BLACK);
        fml_panel_text(10,202,hint2,C_WHITE); fml_panel_text(10,221,back,C_WHITE);
        cv_oy=0;
        cv_blit(0,band*60);
    }
}
