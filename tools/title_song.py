# SPDX-License-Identifier: GPL-3.0-only
"""Last Train. Original FLIP WARS title instrumental. Render with NumPy and SciPy."""
from pathlib import Path
import wave
import numpy as np
from scipy.signal import butter, sosfilt
from scipy.ndimage import maximum_filter1d

RATE, BPM, BARS = 48000, 96, 16
STEP = RATE * 15 // BPM
N = BARS * 16 * STEP
rng = np.random.default_rng(404133)
tau = 2*np.pi
drums, sub, keys, hook, room = (np.zeros((N, 2)) for _ in range(5))
duck = np.ones(N)

def at(step):
    return int(round((step + (.113 if int(step)%2 else 0))*STEP))

def sec(seconds):
    return np.arange(round(seconds*RATE))/RATE

def pitch(note):
    return 440*2**((note-69)/12)

def filt(x, freq, kind='lowpass', order=2):
    return sosfilt(butter(order, freq, btype=kind, fs=RATE, output='sos'), x, axis=0)

def gate(t, attack=.002, release=.020):
    return np.minimum(1,t/attack) * np.minimum(1,(t[-1]-t)/release)

def put(bus, start, signal, level, pan=0.):
    n = int(start) % N
    part = signal[:,None] * (level*np.sqrt([1-pan,1+pan]))
    end = min(N-n, len(part))
    bus[n:n+end] += part[:end]
    if end<len(part):
        bus[:len(part)-end] += part[end:]

def drum(step, kind, level, pan=0):
    # Tune shell, noise burst, room and drum skin separately.
    start=at(step)+rng.integers(-90,100)
    if step==0:
        start=0
    if kind=='K':
        start=at(step)
        t=sec(.42)
        phase=tau*(53*t+1.65*(1-np.exp(-74*t))+.15*(1-np.exp(-650*t)))
        body=(np.sin(phase)+.19*np.sin(2*phase))*np.exp(-t*11.5)
        hit=filt(rng.standard_normal(len(t)),3100)*np.exp(-t*185)
        sig=np.tanh(1.95*body+.72*hit)*gate(t,.00035)
        put(drums,start,sig,.84*level)
        # Short lookahead ducks the sustained bass before each kick.
        lead=(start+np.arange(-144,0))%N
        duck[lead]=np.minimum(duck[lead],np.linspace(1,.41,144))
        gain=1-.59*np.exp(-t*11)
        idx=(start+np.arange(len(t)))%N
        duck[idx]=np.minimum(duck[idx],gain)
    elif kind=='S':
        t=sec(.34)
        start+=370
        skin=np.sin(tau*(184*t+.42*(1-np.exp(-82*t))))+.45*np.sin(tau*342*t)
        noise=filt(rng.standard_normal(len(t)),[1100,11200],'bandpass')
        clap=filt(rng.standard_normal(len(t)),[750,2900],'bandpass')
        env=sum(np.where(t>d,np.exp(-150*(t-d)),0) for d in [0,.008,.016,.029])
        sig=(skin*.78*np.exp(-t*22)+noise*.65*np.exp(-t*17)+clap*env*1.55)*gate(t,.0004)
        put(drums,start,np.tanh(sig*1.35),.49*level,pan)
        put(room,start+870,sig,.19*level,-.28)
    elif kind=='H' or kind=='O':
        t=sec(.23 if kind=='H' else .41)
        hz=rng.uniform(.96,1.04)
        metal=sum(np.sign(np.sin(tau*hz*f*t)) for f in [357,527,619,798,935,1331])
        hiss=filt(rng.standard_normal(len(t))+.24*metal,[6200,14900],'bandpass')
        sig=np.tanh(hiss)*np.exp(-t*(59 if kind=='H' else 11))*gate(t,.0006)
        put(drums,start,sig,level*.256,pan)
    else:
        t=sec(.14)
        body=np.sin(tau*480*t)+np.sin(tau*829*t)+.74*np.sin(tau*1219*t)
        put(drums,start,body*np.exp(-54*t)*gate(t,.0006),.1*level,pan)

def bass(step,note,span,slide=0):
    t=sec(span*STEP/RATE)
    freq=pitch(note)
    p=tau*(freq*t+(pitch(note+slide)-freq)*.034*(1-np.exp(-t/.034)))
    sig=np.sin(p)+.32*np.sin(2*p)+.21*np.sin(3*p)+.08*np.sin(4*p)
    put(sub,at(step)+130,np.tanh(sig*1.27)*gate(t,.007,.047)*np.exp(-.98*t),.48)

def keys_hit(step, notes, span, level, reverse=False):
    # A brief tine transient over an FM electric piano. Retrigger like a pad.
    for j,n in enumerate(notes):
        t=sec(span*STEP/RATE)
        p=tau*pitch(n)*(t+.00011*np.sin(tau*4.9*t))
        tine=np.sin(p+1.44*np.exp(-12*t)*np.sin(2.002*p))
        body=.68*tine+.37*np.sin(p*1.004)+.21*np.sin(2.006*p)+.082*np.sin(3.98*p)
        sig=body*gate(t,.004,.032)*(.72*np.exp(-2.2*t)+.28*np.exp(-9*t))
        put(keys,at(step)+100+j*119,sig[::-1] if reverse else sig,level*.164,(-1)**j*.39)

def line(step,note,span,level,bend=0):
    # A bent, narrow pulse lead with a mallet attack and an octave answer.
    t=sec(span*STEP/RATE)
    start=at(step)
    f=pitch(note)
    a=t+.000145*np.sin(tau*5.6*t)*np.minimum(1,t*5)
    p=tau*(f*a+(pitch(note+bend)-f)*.024*(1-np.exp(-t/.024)))
    tone=np.sin(p)+.218*np.sin(2*p)+.19*np.sin(3*p)+.092*np.sin(5*p)
    bell=np.sin(2*p+.56*np.sin(4.01*p))+.3*np.sin(3.012*p)
    sig=tone*np.exp(-t*2.5)+bell*np.exp(-t*12)*.48
    sig=sig*gate(t,.004,min(.055,t[-1]*.27))
    put(hook,start,sig,.163*level,-.06)
    put(hook,start+3*STEP,sig,.053*level,.67)
    put(hook,start+6*STEP,sig,.023*level,-.58)

def strings(step,notes,span):
    t=sec(span*STEP/RATE)
    for j,note in enumerate(notes):
        for detune,pan in [(.996,-.72),(1.005,.72)]:
            p=tau*pitch(note)*detune*(t+.00016*np.sin(tau*4.52*t))
            bowed=sum(np.sin(p*i+.3*j)/i for i in range(1,8))
            put(keys,at(step),bowed*gate(t,.24,.23),.033,pan)

def scratch(step,duration,pan):
    # Oscillating playback speed across a synthetic vowel on the last beat.
    t=sec(duration*STEP/RATE)
    pos=.037*np.sin(tau*3.8*t)+.015*np.sin(tau*2.6*t)
    phase=tau*127*pos
    sig=sum(np.sin(phase*j)*w for j,w in [(1,.21),(4,.38),(5,.36),(9,.26),(12,.13)])
    sig=filt(sig,[330,4200],'bandpass')
    put(hook,at(step),sig*gate(t,.018,.04),.34,pan)

# Dm9, C6/9, Bbmaj9, Em7b5 to A7 altered. Positions in sixteenths.
changes=[(53,57,60,64,69),(52,55,57,62,67),(50,53,57,60,65),(52,55,58,62,67)]
turn=(49,55,58,60,64)
kicks=[(0,3,7,10,14),(0,6,9,11),(0,2,7,10,15),(0,6,10)]
basslines=[
    [(0,38,2.8),(3,38,2),(7,45,1.6),(10,38,3.6),(14,40,1.5)],
    [(0,36,5.4),(6,43,2.4),(9,48,1.5),(11,36,2.9),(14,33,1.6)],
    [(0,34,1.5),(2,34,4.4),(7,41,2.4),(10,46,2.2),(13,36,1.2),(15,34,.8)],
    [(0,40,5.1),(6,35,1.45),(8,33,1.8),(10,33,3.2),(14,45,1.7)]]
motif=[
    [(0,81,2.5,-2),(3,77,1.4,0),(5,76,1,0),(6,74,3.7,-2),(11,69,1.2,0),(14,72,1.35,0)],
    [(0,76,3,2),(5,74,1.25,0),(7,72,3.6,-2),(13,67,1,0),(14,69,1.5,0)],
    [(0,77,3.2,-2),(4,76,1.25,0),(6,74,2.4,0),(10,72,1.3,0),(12,69,3.2,0)],
    [(0,67,1.6,0),(3,70,1.8,0),(6,74,1.5,0),(8,73,3.6,-1)]]
for b in range(BARS):
    bar=b*16
    m=b%4
    fill=b in (7,15)
    breakdown=8<=b<12
    for j in kicks[m]:
        if not (b==8 and j==3):
            drum(bar+j,'K',1 if not j else .89)
    for j in [4,12]:
        drum(bar+j,'S',1 if j==4 else .96)
    if b%2==1:
        drum(bar+3,'S',.21,-.32)
    if m==2:
        drum(bar+11,'S',.18,.3)
    if fill:
        for j,v in [(13,.29),(14,.52),(15,.72)]:
            drum(bar+j,'S',v,(j-14)*.38)
    for j in range(0,16,2):
        if fill and j==14:
            continue
        drum(bar+j,'O' if j==6 and m in (1,3) else 'H',rng.uniform(.64,.95),-.27)
    for j in ([3,7,11,13,15] if not breakdown else [11,15]):
        if not (fill and j>11):
            drum(bar+j,'H',rng.uniform(.31,.47),.47)
    for j in ([7,9,15] if m==1 else [3,11]):
        drum(bar+j,'rim',.49,.52)
    for j,n,span in basslines[m]:
        if not (fill and j>=13):
            bass(bar+j,n,span,7 if j==0 and m==2 else 0)
    for j,span,level in [(0,4.7,1),(6,1.39,.76),(9,2.65,.88),(14,1.34,.64)]:
        if fill and j>11:
            continue
        notes=turn if m==3 and j>=8 else changes[m]
        keys_hit(bar+j,notes,span if not breakdown else span*.74,level)
    if b in (3,7,11,15):
        keys_hit(bar+12,changes[0],3.98,.74,True)
    if 4<=b<8 or b>=12:
        strings(bar,[n+12 for n in changes[m][1:4]],7.8 if m==3 else 15.8)
        if m==3:
            strings(bar+8,[67,72,73],4.25)
    if not breakdown:
        for j,n,span,bend in motif[m]:
            if b in (5,13) and j>=7:
                n+=12 if j>=13 else 0
            line(bar+j,n,span,.99 if j<10 else .81,bend)
    else:
        for j,n in [(3,changes[m][4]),(7,changes[m][3]),(10,changes[m][1])]:
            line(bar+j,n,1.4,.78,-1)
        if b in (9,11):
            scratch(bar+12,3.7,-.08)
    if b in (3,15):
        scratch(bar+12,3.7,.08)

# Round the samples before the mix. The delay taps and release tails wrap on
# the same sample boundary, including the final pickup into the downbeat.
# A slow wow in the keyboard bus and a narrow-band vinyl noise floor.
clock=np.arange(N)
read=(clock+16*np.sin(2*np.pi*clock*31/N)+3*np.sin(2*np.pi*clock*176/N))%N
i=read.astype(int)
keys=keys[i]+(read-i)[:,None]*(keys[(i+1)%N]-keys[i])
keys=filt(np.concatenate((keys[-RATE:],keys)),4600)[RATE:]
dust=filt(rng.standard_normal(N),[720,6600],'bandpass')*.005
dust[:1200]*=np.linspace(0,1,1200)
dust[-1200:]*=np.linspace(1,0,1200)
put(keys,0,dust,1.)
keys=np.round(np.tanh(1.17*keys)*180)/180
hook=filt(np.concatenate((hook[-RATE:],hook)),5600)[RATE:]
room+=keys*.6+hook*.58
echo=np.zeros_like(room)
for i,d in enumerate((.031,.047,.063,.089,.134,.182,.223,.301,.375,.452,.588)):
    echo+=np.roll(room[:,::(-1 if i%2 else 1)],round(d*RATE),axis=0)*.115*(.865**i)
echo=filt(np.concatenate((echo[-RATE:],echo)),[360,5100],'bandpass')[RATE:]
mix=drums+sub*duck[:,None]+(keys+hook+echo)*(.78+.22*duck[:,None])
# Warm, restrained master. Prime the filters from the tail, including the
# stereo-linked limiter lookahead at the loop seam.
from scipy.ndimage import maximum_filter1d
mix=filt(np.concatenate((mix[-RATE:],mix)),29,'highpass')[RATE:]
mix=np.tanh(mix*.83)
peaks=maximum_filter1d(np.max(np.abs(mix),axis=1),1401,mode='wrap')
limiter=np.minimum(1,.92/np.maximum(peaks,.001))
mix*=limiter[:,None]
pcm=np.rint(mix*24400).astype('<i2')
target=Path(__file__).resolve().parent.parent/'content'/'title.wav'
with wave.open(str(target),'wb') as out:
    out.setparams((2,2,RATE,N,'NONE','not compressed'))
    out.writeframes(pcm.tobytes())
print('Last Train',BPM,'BPM',N/RATE,'seconds. Peak',int(np.max(np.abs(pcm))))
