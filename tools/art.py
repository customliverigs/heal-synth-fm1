"""Compile native RGB565 landscape, 4-bit typesetting and oscillator constants."""
import json, math, subprocess, sys
from pathlib import Path
from itertools import groupby
from PIL import Image, ImageDraw, ImageFont
out = Path(sys.argv[1]) / 'plates.h'
tones = json.loads(Path('design/frequency-associations.json').read_text())['frequencies']
assert [x['hz'] for x in tones] == [174,285,396,417,528,639,741,852,963]
# The full, unmodified art is retained in design/. Pack one LCD texture.
landscape=subprocess.check_output(['ffmpeg','-loglevel','error','-i','design/illumination.png',
    '-vf','scale=240:102:flags=area','-frames:v','1','-pix_fmt','rgb565be','-f','rawvideo','-'])
assert len(landscape)==240*102*2
S=3
def plate(text,face,size,width,h,ornament=False):
    im=Image.new('L',(240*S,h*S))
    pen=ImageDraw.Draw(im)
    while size>=13:
        font=ImageFont.truetype('/System/Library/Fonts/Supplemental/'+face+'.ttf',size*S)
        a,b,c,d=font.getbbox(text)
        if c-a<=width*S and d-b<=(h-3)*S:break
        size-=1
    assert c-a<=width*S and d-b<=(h-3)*S
    pen.text((120*S-(a+c)/2,(h*S-b-d)/2),text,font=font,fill=255)
    if ornament:
        for sign in (-1,1):
            def pt(x,y):return (round((120+sign*x)*S),round((h/2+y)*S))
            edge=(c-a)/(2*S)+10
            for i in range(3):
                x=edge+(106-edge)*i/3
                pen.line([pt(x,0),pt(x+(106-edge)/3,0)],fill=75+i*42,width=2)
            pen.polygon([pt(107,0),pt(110,-4),pt(113,0),pt(110,4)],fill=243)
            pen.ellipse([pt(103-sign,-1),pt(103+sign,1)],fill=190)
    return im.resize((240,h),Image.Resampling.LANCZOS)
titles=['Harmony','Sub','Root','Major second','Major third','Fourth','Perfect fifth','Octave',
        'Major ninth','Two octaves','Deep sub','Major sixth','LFO 1','LFO 2','LFO 3','Transition','Memory','Tempo']
with out.open('w') as f:
    def array(kind,name,vals):
        print('static const '+kind+' '+name+'[] = {',file=f)
        for n in range(0,len(vals),32):print(','.join(map(str,vals[n:n+32]))+',',file=f)
        print('};',file=f)
    array('uint16_t','hs_hz',[x['hz'] for x in tones])
    array('float','hs_sin',[f'{math.sin(math.tau*i/2048):.10f}f' for i in range(2049)])
    # Anchor the native rates and transition exactly on the nearest encoder steps.
    rates=[.0002*10**(i/20) for i in range(101)]
    for l in range(3):
        rates[55+7*l]=.02*1000**(.25+.12*l)
    times=[.01*3000**(i/100) for i in range(101)]
    times[0],times[60]=0.,1.2
    for name,values in [('hs_rates',rates),('hs_times',times)]:
        assert all(a<b for a,b in zip(values,values[1:]))
        array('float',name,[f'{x:.10f}f' for x in values])
    array('uint16_t','hs_scene',[landscape[i]+256*landscape[i+1] for i in range(0,len(landscape),2)])
    # Half-width symmetric radius table. Distances are at quarter-pixel resolution.
    array('uint8_t','hs_radius',[min(255,round(4*math.hypot(x+.5,y-44))) for y in range(69) for x in range(64)])
    starts=[]; data=[]
    plates=[plate(x['name'],'Georgia Bold',24,174,28,True) for x in tones]
    plates+=[plate(' '.join(x['lines']),'Arial',15,218,20) for x in tones]
    plates+=[plate(str(x['hz'])+' Hz','Georgia Bold',37,164,43) for x in tones]
    plates+=[plate(t,'Georgia Bold',24,187,31,True) for t in titles]
    for p in plates:
        starts.append(len(data))
        for val,group in groupby((v+8)//17 for v in p.tobytes()):
            count=sum(1 for _ in group)
            while count:
                n=min(4095,count)
                data.append((val<<12)|n)
                count-=n
    starts.append(len(data))
    array('uint32_t','hs_off',starts)
    array('uint16_t','hs_art',data)
    print('Typesetting bytes',len(data)*2)
