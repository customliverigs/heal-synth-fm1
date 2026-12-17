"""Render the illustrated user guide and standalone first page. Run from the repo root."""
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import simpleSplit
from reportlab.pdfbase.pdfmetrics import stringWidth
W,H=595,842
ink='#0B1C2B';teal='#006C67';cream='#FCFAF3';gold='#FAC470';sea='#70E4D0';muted='#496275';rule='#B7CDCA'
F='Helvetica';B='Helvetica-Bold';G='Times-Bold'
repo='https://github.com/customliverigs/heal-synth-fm1'
def box(x,y,w,h,color):
    c.setFillColor(HexColor(color));c.rect(x,H-y-h,w,h,stroke=0,fill=1)
def txt(x,y,s,size=11,font=F,color=ink,align='left'):
    c.setFillColor(HexColor(color));c.setFont(font,size)
    width=stringWidth(s,font,size)
    if align=='center':x-=width/2
    if align=='right':x-=width
    assert 0<=x and x+width<W+1,(x,y,s)
    c.drawString(x,H-y,s)
def para(x,y,s,w=505,z=11,h=15,color=ink):
    for line in simpleSplit(s,F,z,w):
        txt(x,y,line,z,F,color);y+=h
    return y
def pic(name,x,y,w):
    c.drawImage('docs/'+name+'.png',x,H-y-w,w,w)
def start(n,tag,title):
    c.bookmarkPage(tag);c.addOutlineEntry(title,tag)
    box(0,0,W,H,cream);box(0,0,W,104,ink)
    txt(40,32,'HEAL SYNTH    /    FM-1                                         '+tag,10,B,sea)
    txt(40,79,title,32,G,'#FFF7DF')
    box(40,802,515,1,rule)
    txt(40,821,'CUSTOM LIVE RIGS     /     HEAL SYNTH  0.1.4     /     FM-1',8.5,B,muted)
    txt(555,821,'QUICK START' if short else f'{n:02}   /   06',9,B,teal,'right')
    c.linkURL(repo,(40,12,325,34),relative=0)
def heading(y,text):
    txt(40,y,text,18,G,teal)
def row(y,name,s,split=149):
    box(40,y-15,515,.55,rule);txt(40,y,name,10.6,B,teal)
    return para(split,y,s,553-split,10.7,14)+12
def step(y,num,name,s,w=335):
    txt(40,y,num,11,B,teal);txt(65,y,name,13,B)
    return para(65,y+18,s,w,11.4,15)+14
def stop(y):
    assert y<800,y
    c.showPage()
def first():
    start(1,'QUICK START','Your first drone')
    pic('init',399,126,156)
    y=step(147,'01','Raise the root','INIT starts silent. Keep MASTER low. From HOME, turn K2 until ROOT reads 30.',305)
    y=step(y+3,'02','Listen','Press PLAY, then slowly raise MASTER. Press PLAY again to stop the drone.',305)
    y=step(y+3,'03','Add a fifth','Tap black key 7 from the left. Raise K1 to blend in the fifth. K2 now pans that voice. Press HOME.',305)
    heading(363,'Choose a tuning')
    para(40,385,'Tap a white key from 1 to 9. The large number previews the new root. Press SEL to apply it or HOME to cancel. The sound stays on the current root until you confirm.')
    for i,n in enumerate([174,285,396,417,528,639,741,852,963]):
        x=40+i*57.6
        box(x,429,54,48,ink if i==4 else '#E1EDE7')
        txt(x+27,445,str(i+1),9,B,sea if i==4 else teal,'center')
        txt(x+27,465,f'{n} Hz',11,B,cream if i==4 else ink,'center')
    heading(511,'Keep these controls handy')
    y=540
    for a,b in [('K1 to K4 at HOME','Sub, Root, Fifth and Octave levels. EDIT opens the same mixer.'),('Black keys','Select a harmonic. K1 sets its level and K2 sets its pan.'),('SELECT on a voice','Choose LFO 1, 2 or 3. Turn K3 right to assign it to volume or K4 right for pan. Turn left to remove that assignment.'),('HOME then LFO','K1 turns the source on. K2 sets sync, K3 rate and K4 depth. Press LFO to cycle through the sources.'),('ENV','Turn K3 for a shorter or longer transition between roots.'),('PRESETS','From INIT, turn left one click for slot 1. This replaces unsaved edits. SAVE from INIT writes slot 1.')]:
        y=row(y,a,b)
    box(40,742,515,47,ink)
    txt(53,761,'EARLY + LATER FM-1     /     ONE FILE FOR BOTH FLASH TYPES',10,B,gold)
    txt(53,778,'Puya 856014 and UC25HQ80 B36014. Separate tests on both revisions remain open.',10,F,cream)
    assert y<750,y
    stop(790)
def install():
    start(2,'INSTALLATION','Before you install')
    heading(144,'Choose the right file')
    y=para(40,168,'This is replacement firmware for the M-VAVE FM-1. One package supports the two known flash IDs. A purchase date or logo alone cannot reliably identify the chip.')
    y=row(y+16,'Earlier units','Puya P25Q80, flash ID 856014.')
    y=row(y+6,'Later units','UC25HQ80, flash ID B36014. Some later units still use Puya.')
    y=para(40,y+5,'The device upgrade and a subsequent switch away were verified on one FM-1. Its flash ID was unavailable. Separate tests on each revision, installation directly from stock V15 and interrupted-update recovery remain unverified.',510,10.8,15,muted)
    heading(y+28,'Install over USB')
    y=step(y+56,'01','Save your work','Use the current firmware’s backup tools first. Save your projects, samples and original installer. Heal Synth cannot import projects made on other firmware.',484)
    y=step(y,'02','Get the firmware','Download Heal-Synth-FM1-0.1.4.fwsc from the GitHub release. Check the SHA-256 against SHA256SUMS. The source ZIP is for developers.',484)
    y=step(y,'03','Connect the instrument','Connect a powered FM-1 using a USB data cable. Close programs using its MIDI port. Open a compatible FM-1 updater and choose the device and the .fwsc file.',484)
    y=step(y,'04','Wait for the restart','Start the update and leave the cable and power connected. Look for the 528 Hz INIT display. The device identity is FM-1_5289400.',484)
    heading(y+10,'Switching back')
    y=para(40,y+33,'Use the updater with your previous compatible file, or follow the manufacturer’s stock restore instructions. Preset and sample locations may overlap. Read the storage notes on page 6.')
    for x,label,url in [(40,'GitHub release',repo+'/releases/tag/v0.1.4'),(218,'M-VAVE downloads','https://www.m-vave.com/download'),(412,'Recovery guide','https://fm1-dev.github.io/wiki/Recovery.html')]:
        txt(x,777,label,11,B,teal);c.linkURL(url,(x,58,x+138,81),relative=0)
    assert y<760,y
    stop(790)
def keys():
    start(3,'KEYBOARD','Tunings and harmonics')
    pic('pending',40,126,138);pic('sixth',192,126,138)
    txt(346,149,'Read the two pitches',13,B)
    para(346,172,'On HOME, 852 Hz is queued and 528 Hz is still playing. On the harmonic page, 888.0 Hz is the major sixth of the 528 Hz root. The selected voice appears in gold.',207,11,15)
    heading(302,'Black keys select voices')
    para(40,324,'Count from the left, skipping white keys. Selecting a voice keeps its level unchanged. Raise K1 to hear it. K2 sets its position between the left and right channels.')
    for i,(name,hz) in enumerate(zip(['Deep Sub','Sub','Root','Major Second','Major Third','Perfect Fourth','Perfect Fifth','Major Sixth','Octave','Major Ninth','Two Octaves'],['132.0','264.0','528.0','592.7','665.2','704.8','791.1','888.0','1056.0','1185.3','2112.0'])):
        x=40+268*(i//6);y=389+29*(i%6)
        box(x,y-17,246,24,'#DEECE8' if i in (2,7) else '#F2F1E9')
        txt(x+9,y,f'{i+1:02}',10,B,teal);txt(x+38,y,name,11,B);txt(x+234,y,hz+' Hz',10.6,F,ink,'right')
    txt(309,534,'Examples with a 528 Hz root',10,B,teal)
    heading(579,'Change the root without sweeping')
    y=para(40,602,'Turn SELECT on HOME or tap one of the first nine white keys. The active key stays lit while the pending key pulses. SEL starts the crossfade. HOME cancels the preview. If a transition is underway, wait for it to end and confirm the next selection.')
    y=para(40,y+10,'ENV opens Transition. K3 or ALGORITHM sets 0 to 30 seconds. INIT uses 1.20 seconds. Set it to zero to switch immediately.')
    heading(y+21,'Play short notes')
    y=para(40,y+43,'With the drone off, hold any white key from 10 through 16. These keys play the same tuning at seven increasing levels. Key 16 is loudest. Release the key to stop.')
    stop(y)
def motion():
    start(4,'MODULATION','Give a voice movement')
    pic('routes',40,129,154);pic('fold',210,129,154);pic('free',380,129,154)
    for x,t in [(117,'Voice assignments'),(287,'Folded LFO 3'),(457,'Free rate')]:
        txt(x,303,t,10.5,B,teal,'center')
    heading(343,'Try a slow pan on the fifth')
    y=step(373,'01','Set up the source','Press HOME, then LFO. Press LFO again until the title says LFO 1. Turn K1 right for ON and K2 left for free rate. Start with K3 near 0.1 Hz and K4 at 20%.',480)
    y=step(y,'02','Route it to the fifth','Tap black key 7. Raise its level with K1 and center its pan with K2. Turn SELECT to highlight 1. Turn K4 right for PAN LFO ON. Listen in stereo.',480)
    y=step(y,'03','Add another source','Enable LFO 2 on its settings page. Return to the fifth, select 2 and turn K3 right for VOL LFO ON. Its volume now rises and falls while LFO 1 moves it left and right.',480)
    heading(y+10,'Read the assignments')
    y=para(40,y+32,'Gold highlights the selected LFO. The numbers below VOL LFO and PAN LFO show every assignment for this voice. A dash means unassigned. A gold number in that row means the source is off or its depth is zero. Turn the corresponding knob left to disconnect it.')
    y=para(40,y+9,'Each assignment uses the full depth of its source. Changing depth affects every destination of that LFO. Earlier saved amounts above zero become ON when loaded.')
    heading(y+18,'Fold and rate')
    y=para(40,y+40,'On the LFO 3 settings page, turn ALGORITHM to fold the sine wave into a more complex shape. At zero fold it stays smooth. Free rates span 0.0002 to 20 Hz. At the minimum one cycle lasts about 83 minutes.')
    stop(y)
def link():
    start(5,'WIRELESS SYNC','Play in time with Link')
    pic('shared',390,127,159)
    heading(148,'Join Wi-Fi')
    y=para(40,172,'Stop the drone, release all notes and press GLO. If CONNECTED is already visible, check the network and skip to Link. Otherwise press SEL to scan for a visible 2.4 GHz WPA2-Personal network.',325)
    y=para(40,y+9,'Turn SELECT to highlight the network and press SEL. FX scans again if the list is empty.',325)
    y=321
    for a,b in [('K1','Choose a group of characters.'),('SELECT and SEL','Turn SELECT to find a character and press SEL to enter it.'),('EDIT and FX','EDIT deletes one character. FX shows or hides the password.'),('SAVE','Join the network. Wait for CONNECTED and for SAVE PENDING to clear before switching off. Press HOME.')]:y=row(y,a,b)
    heading(y+14,'Sync one or more LFOs')
    y=para(40,y+36,'Enable Ableton Link in Live or another Link application on the same network. Check for a peer on the FM-1. Playback stays local. The LFOs can follow the shared tempo even when Live is stopped.')
    y=para(40,y+10,'Open SEQ. Turn K2, K3 or K4 right to sync LFO 1, 2 or 3 respectively. Turn left to return it to free rate. On the LFO page, K3 now selects one bar, half, quarter, eighth or sixteenth notes. Enable the source and assign it to a voice.')
    box(40,y+6,515,38,ink)
    txt(54,y+30,'On SEQ, K1 changes the tempo for everyone in the Link session.',11.7,B,gold)
    heading(y+78,'If the connection changes')
    y=para(40,y+100,'NO PEER uses the local tempo. COAST holds the last shared tempo after a peer leaves. To return to the stored local BPM, stop playing, open GLO and press SAVE on the status screen to turn Wi-Fi off.')
    y=para(40,y+7,'To forget a network, open GLO, press EDIT, turn SELECT, then press EDIT and confirm with SAVE. The four network slots are shared with compatible firmware.')
    stop(y)
def memory():
    start(6,'REFERENCE','Save, recall and troubleshoot')
    heading(145,'Eight sound slots')
    y=para(40,168,'At power-on the FM-1 always opens INIT at 528 Hz. All voices start at zero with pan centered. The three LFOs are off, free-running at 20% depth when enabled, with no assignments and no fold. The asterisk marks edits.')
    y=para(40,y+9,'Turn PRESETS to recall a sound. From INIT, left recalls slot 1 and right recalls slot 2. Changing slots replaces the current mix immediately, including unsaved changes. If the new tuning differs, press SEL to accept it or HOME to keep the current root.')
    y=para(40,y+9,'To save, stop PLAY and release all keys and MIDI notes. Confirm or cancel any pending frequency. SAVE writes to the current slot, replacing its previous sound. From INIT it writes slot 1. Look for SLOT SAVED.')
    heading(y+25,'If something seems wrong')
    y+=53
    for a,b in [('No sound','Raise ROOT with K2 on HOME, then press PLAY. Check MASTER, the output cable and the level of the voice you selected.'),('No movement','Check the LFO is ON, depth is above zero and the intended source number appears under VOL LFO or PAN LFO. A very slow rate can take minutes to hear.'),('Pitch stays fixed','Use SEL to confirm a new root. MIDI notes control the gate and velocity. Note pitch and pitch bend leave the root unchanged.'),('MIDI keeps playing','Turn PLAY off and release held notes. Send All Notes Off if needed. Use one input channel. The highest held velocity determines the level.'),('Cannot save','STOP TO SAVE means the sound is active. OTHER DATA indicates that another firmware occupies the preset area. Work in memory and preserve the other data.'),('No USB audio','Listen through the FM-1 audio output. USB carries MIDI and firmware updates in this build.')]:
        y=row(y,a,b,162)
    heading(y+10,'Shared storage')
    y=para(40,y+32,'The preset area at 0xD4000 overlaps the end of CHOPPAH’s optional bank 1. The network area at 0xD6000 is shared. Back up important sounds before switching firmware. A later upload in another instrument can replace saved slots.',514,10.7,14)
    stop(y)
for short in (True,False):
    name='Quick-Start' if short else 'Manual'
    c=Canvas('docs/Heal-Synth-'+name+'.pdf',pagesize=(W,H),pageCompression=1,invariant=1)
    c.setTitle('Heal Synth for M-VAVE FM-1 | '+name.replace('-',' '));c.setAuthor('Custom Live Rigs')
    for page in ([first] if short else [first,install,keys,motion,link,memory]):page()
    c.save()
