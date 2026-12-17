"""Measure actual simulator output without a DAW or a MIDI connection."""
from pathlib import Path
import array, math, subprocess, wave, json, statistics
out=Path('build/results')
host=Path('build/app/build/host/heal_host')
roots=[174,285,396,417,528,639,741,852,963]
def run(name,commands):
    script=out/(name+'.txt')
    script.write_text(commands+'\n')
    with (out/(name+'.log')).open('w') as f:
        subprocess.run([host,script,out],stdout=f,stderr=subprocess.STDOUT,check=True)
def wav(name):
    with wave.open(str(out/(name+'.wav'))) as f:
        assert f.getsampwidth()==2 and f.getframerate()==44100 and f.getnchannels()==2
        a=array.array('h',f.readframes(f.getnframes()))
        assert max(map(abs,a))<32767
        return a[::2],a[1::2]
def frequency(a):
    crosses=[i-a[i]/(a[i+1]-a[i]) for i in range(len(a)-1) if a[i]<=0<a[i+1]]
    return 44100*(len(crosses)-1)/(crosses[-1]-crosses[0])
def modulation(name,hz,expected=.30/.55):
    a,b=wav(name)
    # Demodulate the root in windows near 12 cycles. Check envelope cycles and depth.
    env=[math.sqrt(sum(x*x for x in a[i:i+1002])/1002) for i in range(0,len(a)-1002,1002)]
    mid=statistics.mean(env)
    cross=[i+(mid-env[i])/(env[i+1]-env[i]) for i in range(len(env)-1) if env[i]<=mid<env[i+1]]
    measured=44100/1002*(len(cross)-1)/(cross[-1]-cross[0])
    depth=(max(env)-min(env))/(2*mid)
    print(name,'modulation',measured,'depth',depth,'Hz',frequency(a))
    assert abs(frequency(a)-528)<.02 and abs(measured-hz)<.005 and abs(depth-expected)<.025
    return round(measured,5)
def test():
    results={}
    left,right=wav('init-silent')
    assert left and not any(left) and not any(right)
    results['initial_route_hz']=modulation('init-full',.5,.20/.55)
    # Independent pitch order from native-macos/Sources/Performance.swift.
    ratios=[.25,.5,1,1.12246,1.25992,1.33484,1.49831,1.681793,2,2.24492,4]
    script='master 4096\nwait 500\n'
    for i,root in enumerate(roots):
        script+=f'tapkey w{i}\ntap SEL\nwait 120\n'
        for k,r in enumerate(ratios):
            script+=f'tapkey b{k}\nexpect voice_tenths {int(root*r*10+.5)}\n'
    script+='tapkey w4\ntap SEL\nwait 120\ntap PLAY\n'
    for k in range(11):
        script+=f'tapkey b{k}\nspin K1 70\nwait 320\nwav key{k}.wav\nwait 700\nwavstop\nspin K1 -100\n'
    run('pitch_order',script+'expect cuts 0\n')
    measured=[]
    for k,r in enumerate(ratios):
        a,b=wav(f'key{k}')
        hz=frequency(a)
        assert a==b and abs(hz-528*r)<.01,(k,hz,528*r)
        measured.append(round(hz,4))
    results['upper_keys_hz_at_528']=measured
    results['voice_pitch_checks']=len(ratios)*len(roots)
    cmd='master 4096\nturn PRESET 1\n'
    for i,hz in enumerate(roots):
        cmd+=f'tapkey w{i}\ntap SEL\nwait 80\ntap PLAY\nwait 350\nwav tone{hz}.wav\nwait 800\nwavstop\ntap PLAY\nwait 420\n'
    run('roots',cmd)
    for hz in roots:
        a,b=wav('tone'+str(hz))
        assert a==b and abs(frequency(a)-hz)<.01 and 1200<max(a)<2500,(hz,frequency(a),max(a))
        results[hz]=round(frequency(a),5)
    start='master 4096\nturn PRESET 1\ntap PLAY\nwait 500\n'
    lights=[line.split(' black ')[1][:11] for line in Path('build/views.log').read_text().splitlines() if 'leds: buttons' in line]
    assert len(lights)==11 and all(row.count('#')==1 and row[i]=='#' for i,row in enumerate(lights)), lights
    assert lights[0]=='#++...+.+..',lights[0]
    run('deep', 'master 4096\nturn PRESET 7\ntapkey b0\nspin K1 80\ntap PLAY\nwait 600\nwav deep.wav\nwait 1300\nwavstop')
    a,b=wav('deep')
    assert abs(frequency(a)-132)<.01 and a==b
    results['first_black_key_hz']=round(frequency(a),5)
    # Start from the pure root, listen for pan, then verify stereo returns to centre.
    run('switches', start+'tapkey b2\nturn K4 1\nwait 150\nwav pan_on.wav\nwait 2400\nwavstop\n'
        'turn K4 -1\nwait 150\nwav pan_off.wav\nwait 2400\nwavstop')
    a,b=wav('pan_on')
    diff=[l-r for l,r in zip(a,b)]
    assert max(diff)>500 and min(diff)<-500
    a,b=wav('pan_off')
    # The two smoothing accumulators approach centre from opposite sides.
    # Accept at most one 16-bit PCM quantization step after settling.
    residual=max(abs(l-r) for l,r in zip(a,b))
    assert residual<=1
    results['pan_switch_stereo_difference']={'on_min':min(diff),'on_max':max(diff),'off_max_abs':residual}
    run('browse',start+'wav browse.wav\nstrum 0 8 180\nwait 400\nwavstop\nexpect playing_hz 528\n')
    run('reference',start+'wav reference.wav\nwait 2800\nwavstop\n')
    a,b=wav('browse');c,d=wav('reference')
    assert len(a)>44100 and a==c[:len(a)] and b==d[:len(b)]
    run('transition',start+'tapkey w7\nwav fade.wav\ntap SEL\nwait 1800\nwavstop\nexpect playing_hz 852')
    a,b=wav('fade')
    assert abs(frequency(a[-18000:])-852)<.01
    # Orthogonal projections over each quarter second. No traversed catalog pitches.
    def amp(chunk,hz):
        w=math.tau*hz/44100
        return abs(sum(x*complex(math.cos(w*i),math.sin(w*i)) for i,x in enumerate(chunk)))*2/len(chunk)
    for i in range(0,44100,11025):
        m=[amp(a[i:i+11025],h) for h in roots]
        assert m[4]+m[7]>1000 and max(m[:4]+m[5:7]+m[8:])<35,m
    run('harmonics','master 4096\nturn PRESET 7\n'+''.join(f'tapkey b{i}\nspin K1 50\n' for i in range(11))+
        'tap PLAY\nwait 600\nwav chord.wav\nwait 1500\nwavstop')
    a,b=wav('chord')
    amps=[round(amp(a[:44100],528*r)) for r in [.5,1,1.12246,1.25992,1.33484,1.49831,2,2.24492,4,.25,1.681793]]
    assert min(amps)>350,amps
    results['voice_peaks']=amps
    results['browse_equal_frames']=len(c[:len(wav('browse')[0])])
    results['bar_120']=modulation('synced',.5)
    results['bar_150']=modulation('faster',.625)
    results['half_120']=modulation('half',1)
    results['quarter_120']=modulation('quarter',2)
    for name in ['free120','free150']:
        results[name]=modulation(name,.0002*10**3.7)
    print(results)
    return results
if __name__=='__main__': (out/'measurements.json').write_text(json.dumps(test(),indent=2)+'\n')
