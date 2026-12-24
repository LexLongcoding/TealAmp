#!/usr/bin/env python3
"""Builds Teal-User-Manual.pdf. The preset and cab lists are read from ../dsp. Needs Google Chrome or Chromium."""
import re,subprocess,shutil,pathlib,itertools
H=pathlib.Path(__file__).resolve().parent; D=H/'../dsp'
ver=(H/'../VERSION').read_text().strip()
V=dict(CL='Clean',CH='Chime',CR='Crunch',LD='Lead',DM='Doom',DT='Death'); P=dict(NO='',TI='Tight',FU='Fuzz',SA='Saw')
pre=[]; src=(D/'Presets.h').read_text()
for m in re.finditer(r'^\{"([^"]+)",\s*"([^"]+)",\s*(\w+),(.*?)"([^"]+)",\s*"([^"]+)",\s*([\d.]+)',src,re.M):
    ped=re.search(r'([A-Z]{2}),\s*[\d.]+,\s*$',m[4])[1]; pre.append((m[1],m[2],m[3],ped,m[5],m[6]))
assert len(pre)==77,len(pre); assert {p[2] for p in pre}<=set(V) and {p[3] for p in pre}<=set(P),({p[2] for p in pre},{p[3] for p in pre})
cats=[k for k,_ in itertools.groupby(pre,key=lambda p:p[1])]; ncat=len(set(p[1] for p in pre)-{'Start Here'})
rows=''.join(f'<tr><td><b>{n}</b></td><td>{c}</td><td>{V[v]}</td><td>{P[p] or "&ndash;"}</td><td>{a}, {b}</td></tr>' for n,c,v,p,a,b in pre)
cabs=re.findall(r'^\{"([^"]+)","([^"]+)",',(D/'Cabs.h').read_text(),re.M); assert len(cabs)==139
groups={}
for n,g in cabs: groups.setdefault(g,[]).append(n)
def glist(b): return ''.join(f'<tr><td>{g.replace("Bass ","")}</td><td>{", ".join(n)}</td></tr>' for g,n in groups.items() if g.startswith('Bass')==b)
def call(img,pts,cap): return f'<figure><div class=shot><img src="img/{img}">'+''.join(f'<i style="left:{x/12.8:.2f}%;top:{y/9.6:.2f}%">{n}</i>' for n,x,y in pts)+f'</div><figcaption>{cap}</figcaption></figure>'
def tab(rows,head=None): return '<table class=k>'+(f'<thead><tr>{"".join(f"<th>{h}</th>" for h in head)}</tr></thead>' if head else '')+''.join('<tr>'+''.join(f'<td>{c}</td>' for c in r)+'</tr>' for r in rows)+'</table>'
chap=['Welcome','Install','Quick start','The panel','The six voices','Pedals','Cabs and your own WAV files','Effects and levels','Presets','The standalone app','Tips for good tone','Troubleshooting','Specifications and credits','Factory preset list','Cab list']
toc=''.join(f'<li><a href="#s{i+1}">{c}</a></li>' for i,c in enumerate(chap))
def h(i): return f'<h2 id=s{i}>{i}. {chap[i-1]}</h2>'
html=f'''<!doctype html><html lang=en><meta charset=utf-8><title>Teal User Manual</title><style>
@font-face{{font-family:Shrik;src:url(../assets/Shrikhand-Regular.ttf)}}
@page{{size:Letter;margin:16mm 18mm;@bottom-center{{content:counter(page);font:9pt "Liberation Sans",Arial,sans-serif;color:#777}}}}
@page cover{{margin:0;@bottom-center{{content:""}}}}
*{{box-sizing:border-box}} body{{margin:0;font:11pt/1.5 "Liberation Sans",Arial,sans-serif;color:#1c1830;-webkit-print-color-adjust:exact;print-color-adjust:exact}}
.cover{{page:cover;height:279mm;background:#0e0820;color:#fff;padding:24mm 20mm;display:flex;flex-direction:column;break-after:page}} .cover img{{width:100%}}
.cover h1{{font:84pt/1 Shrik;color:#04c4c7;text-shadow:5px 5px 0 #a12db2;margin:0 0 5mm}} .cover .s{{font-size:16pt;margin-bottom:12mm}} .cover .f{{margin-top:auto;color:#d58be3}}
h2{{font:22pt/1.2 Shrik;color:#8a1f9a;margin:0 0 4mm;padding-bottom:1.5mm;border-bottom:3px solid #04c4c7;break-after:avoid}} section{{break-before:page}} section.c{{break-before:auto;margin-top:6mm}}
h3{{font-size:12pt;color:#3a2685;margin:4mm 0 1.5mm;break-after:avoid}} p{{margin:0 0 3mm}} ul,ol{{margin:0 0 3mm;padding-left:6mm}} li{{margin-bottom:1.3mm}} a{{color:#3a2685}}
table{{border-collapse:collapse;width:100%;margin:0 0 4mm;font-size:10.5pt}} td,th{{text-align:left;vertical-align:top;padding:1.2mm 2mm;border-bottom:1px solid #d9d4e6}} thead th{{background:#241a4d;color:#fff;border:0}} tr{{break-inside:avoid}} .k td:first-child{{font-weight:bold;white-space:nowrap}}
.p{{font-size:10pt}} .p td{{padding:.42mm 2mm;line-height:1.32}} .p{{margin:0}} .c h2{{break-after:avoid}} figure{{margin:3mm 0 4mm;break-inside:avoid}} .shot{{position:relative;width:126mm;margin:0 auto}} .sm .shot{{width:88mm}} .shot img{{display:block;width:100%}} figcaption{{text-align:center;color:#635c7a;font-size:10pt;margin-top:1.5mm}}
.shot i{{position:absolute;transform:translate(-50%,-50%);width:6.4mm;height:6.4mm;border-radius:50%;background:#fff;border:1.6px solid #8a1f9a;color:#8a1f9a;font:bold 9pt/5.4mm "Liberation Sans",Arial,sans-serif;text-align:center}} code{{font:10pt "DejaVu Sans Mono",monospace;background:#f1edf8;padding:0 1mm;overflow-wrap:anywhere}} .n{{background:#e3f8f8;border-left:4px solid #04c4c7;padding:2.5mm 4mm;margin:0 0 4mm;break-inside:avoid}} .toc{{columns:2}}
</style><body>
<div class=cover><h1>Teal</h1><div class=s>Guitar amp and cab simulator, from clean to death metal</div><img src="img/main.jpg"><div class=f>User manual, version {ver}<br>by LexLongcoding</div></div>
{h(1)}<p>Teal is a complete guitar rig in one plugin: a pedal, a tube amp with six voices, two speaker cabs you can blend, and tremolo, chorus, delay and reverb. It comes with {len(pre)} presets across {ncat} styles and 139 cabs, 70 of them for bass. You can also load your own impulse responses.</p>
<p>It runs as a VST3 in your DAW, or as a standalone app when you just want to plug in and play.</p>
<h3>What is in the box</h3>{tab([('Teal.vst3','The plugin. On Windows and Linux it is a folder: keep it whole.'),('TealStandalone','The app for playing without a DAW.'),('Manual, licenses','This manual and the credits for everything Teal is built with.')])}
<h3>Contents</h3><ol class=toc>{toc}</ol>

<section>{h(2)}<h3>Windows (64-bit)</h3><ol><li>Unzip <code>Teal-Windows.zip</code>.</li><li>Copy the whole <code>Teal.vst3</code> folder to <code>C:\\Program Files\\Common Files\\VST3</code>.</li><li>Rescan plugins in your DAW. In Cubase: Studio &gt; VST Plug-in Manager, then the rescan button.</li><li>Put <code>TealStandalone.exe</code> anywhere you like.</li></ol><p>The files are not code-signed. If SmartScreen warns you about the app, choose More info, then Run anyway.</p>
<h3>macOS 10.15 or later (Apple Silicon and Intel)</h3><ol><li>Unzip <code>Teal-macOS.zip</code> and copy <code>Teal.vst3</code> to <code>~/Library/Audio/Plug-Ins/VST3</code>.</li><li>The files are not notarized, so clear the download flag once in Terminal:<br><code>xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Teal.vst3</code></li><li>Do the same for <code>TealStandalone</code>, then start it from Terminal. macOS will ask Terminal for microphone access: allow it, or the app hears nothing.</li></ol>
<h3>Linux (x86-64)</h3><p>Copy <code>Teal.vst3</code> to <code>~/.vst3</code> and run <code>TealStandalone</code> from anywhere.</p></section>

<section class=c>{h(3)}<h3>In your DAW</h3><ol><li>Make an audio track and pick the input your guitar is plugged into.</li><li>Insert Teal and turn on input monitoring for the track.</li><li>Play hard. The IN meter should reach the lilac blocks on the hardest hits and stay out of the last purple one. Adjust the gain on your interface first, then Teal's Input knob.</li><li>Click the preset name and pick a sound.</li></ol>
<h3>Without a DAW</h3><ol><li>Start the standalone app and press SETUP.</li><li>Choose your input device, input channel and output device.</li><li>Close the page and press CLICK TO GO LIVE. It always starts off, so nothing howls by surprise.</li></ol>
<p class=n style="break-before:avoid"><b>Use one amp at a time.</b> Teal replaces the amp and the cab. Turn off any other amp or cab simulator on the track, and use your interface's instrument (Hi-Z) input.</p></section>

<section class=c>{h(4)}{call('main.jpg',[(1,700,76),(2,1144,64),(3,112,202),(4,401,196),(5,974,196),(6,1064,196),(7,1140,196),(8,250,472),(9,300,472),(10,690,452),(11,284,684),(12,1176,472),(13,250,712)],'The main panel, here in the standalone app')}
{tab([('1 Preset','Click the name to browse. Arrows step through the list.'),('2 Save, Setup','Save your sound. Audio settings (standalone) and credits.'),('3 Voice','Six amps. See chapter 5.'),('4 Amp knobs','Gain sets the preamp drive. Bass, Middle and Treble are a passive tone stack, so they affect each other as they do on a tube amp. Presence is the top end and Depth the low-end thump of the power amp.'),('5 Gate','Cuts hum and hiss between notes. 0 is off. Raise it only until the noise stops.'),('6 Master','Drives the power amp. Higher adds sag and compression, with only a small change in loudness.'),('7 Power','Off passes the dry guitar straight through.'),('8 Pedal','On/off switch, three pedals and Drive. See chapter 6.'),('9 Cabs A and B','Click the name for the list, LOAD WAV for your own file. See chapter 7.'),('10 Blend, Align','Mix between the two cabs, and time-align them.'),('11 Cab response','The frequency curve of the cabs you hear, live.'),('12 Effects','Tremolo, chorus, delay and reverb. See chapter 8.'),('13 Levels','Input and Output trims with their meters.')])}
<h3>Moving knobs</h3><p>Drag up or down, or use the mouse wheel. Hold Shift for fine moves. Double-click returns a knob to its default. The value shows above the knob while you move it. Drag a window corner to resize the whole panel.</p></section>

<section class=c>{h(5)}{tab([('Clean','The cleanest voice, with a scooped American-style tone stack. It stays clean at almost any gain. Jazz, funk, country, ambient, and a good base for pedals.'),('Chime','Bright and jangly, and breaks up early. Indie, surf, pop, sixties.'),('Crunch','Classic British-style rhythm. Turn the gain down for edge-of-breakup, up for rock and punk.'),('Lead','One more gain stage than Crunch. Singing leads, hard rock, eighties, thrash.'),('Doom','Thick, dark and fuzzy with a loose low end. Stoner, doom, sludge, desert rock.'),('Death','Five gain stages with a tight low end and a modern scoop. Metalcore, djent, death and black metal.')],('Voice','What it is for'))}
<p>These are original designs, not copies of particular amps. Each voice simulates its tube stages, tone stack and push-pull power amp. You can switch voices while you play.</p></section>

<section class=c>{h(6)}<p>The switch at the top of the PEDAL box turns the pedal on or off. Your choice stays outlined while the pedal is off. Picking another pedal also switches it on.</p>{tab([('Tight','A mid-pushed overdrive that trims the lows. Put it in front of Lead or Death with Drive low to tighten palm mutes, or in front of Crunch for solos.'),('Fuzz',"The 1973 Ram's Head circuit from Big Puff. Best into Clean, Crunch or Doom."),('Saw','A buzzsaw distortion for the Swedish death metal sound. Drive high, into Crunch or Death.')])}</section>

<section class=c>{h(7)}<div class=sm>{call('cabs.jpg',[],'The cab list. Every click is heard at once.')}</div>
<p>Cab A and Cab B always run side by side. Blend at 0 is only A, at 10 only B. Pairing a dark cab with a bright one is a quick way to a full tone.</p>
{tab([('Low Cut','Removes rumble, from 20 to 500 Hz. 0 is off.'),('High Cut','Removes fizz, from 2 to 20 kHz. 10 is off.'),('Distance','Moves the microphone back: less boom and bite, and a little room.'),('Pan','Places each cab left or right. Pan A and B apart for a wide sound from one guitar.'),('Align','Lines the two cabs up in time so they do not thin each other out. Leave it on unless you want that hollow sound.')])}
<h3>Your own impulse responses</h3><p>Press LOAD WAV on either cab. Teal reads 16, 24 and 32-bit WAV files at any sample rate from 8 to 384 kHz, removes silence at the start and levels them to match the built-in cabs. It uses the first 43 ms and, in a stereo file, the left channel.</p>
<p>Projects and presets remember where the file is, not the audio itself. If you move or delete the file, load it again. Until you do, that cab passes the raw amp sound, which is very bright.</p></section>

<section class=c>{h(8)}{tab([('Trem, Rate','Tremolo depth, and speed from 0.8 to 9.6 Hz.'),('Chorus','A slow stereo chorus. 2 to 4 suits clean parts.'),('Delay, Time, Repeats','Stereo echo: level, time from 60 to 1100 ms, and number of repeats. For quarter notes, time in ms is 60,000 divided by the tempo.'),('Reverb, Size','Level, and size from a small room to a long hall.'),('Input','Trims the guitar before everything else, up or down. Set it once for your guitar. Presets never change it.'),('Output','Final volume. Presets do set this, so that they come out about equally loud.')])}<p>An effect is off when its level knob (Trem, Chorus, Delay or Reverb) is at 0.</p></section>

<section class=c>{h(9)}<div class=sm>{call('presets.jpg',[],'The preset browser')}</div>
<p>Click the preset name to open the browser. Click a preset to hear it, then CLOSE. FACTORY and MINE switch between the built-in sounds and yours. The word &ldquo;edited&rdquo; under the name means you have changed something since loading.</p>
<p>To save, press SAVE, type a name and press Enter. Saving under a name you already used replaces that preset. To remove one, open MINE, click Delete, then Sure? The plugin and the standalone app share the same presets.</p>
{tab([('Windows','<code>%APPDATA%\\Teal\\Presets</code>'),('macOS','<code>~/Library/Application Support/Teal/Presets</code>'),('Linux','<code>~/.config/Teal/Presets</code>')],('System','Preset folder'))}<p>Presets are small text files, so you can back them up or send them to a friend.</p></section>

<section class=c>{h(10)}<div class=sm>{call('setup.jpg',[],'Setup page. Device names are examples. Windows adds a fifth row, WINDOWS MODE.')}</div>
{tab([('Input device, channel','The interface and the socket your guitar is in.'),('Output device','Headphones or speakers.'),('Buffer size','Smaller means less delay. If you hear crackles, go one size up.'),('Windows mode','Shared works everywhere. Exclusive gives the least delay, but other programs lose sound while Teal runs.')])}
<p>Changing a device turns LIVE off, so check your volume and switch it back on. Built-in laptop microphones will feed back through speakers: use headphones.</p></section>

<section class=c>{h(11)}<ul><li><b>Less gain records bigger.</b> Double-track the part and pan the takes, rather than turning Gain up.</li><li><b>Tight metal rhythm:</b> Death, Gain 4 to 5, Tight pedal with Drive low, Low Cut around 4, Gate only as high as needed.</li><li><b>Too fizzy?</b> Turn High Cut down to about 7 before touching Treble.</li><li><b>Lost in the mix?</b> Raise Middle, even for metal.</li><li><b>Boomy?</b> Raise Low Cut or lower Depth. The bass guitar needs that room.</li><li><b>Change the cab first.</b> It changes the sound more than any knob.</li><li><b>Bass guitar:</b> start with the Bass presets, which use the bass cabs.</li></ul></section>

<section class=c>{h(12)}{tab([("Not in my DAW's list",'Check that the whole Teal.vst3 folder was copied and that your DAW is 64-bit and supports VST3, then rescan.'),('No sound in the DAW','Turn on input monitoring. Check that the IN meter moves.'),('No sound in the app','Press CLICK TO GO LIVE. In SETUP, check the device and try the other input channel.'),('Thin and very fizzy','A cab is set to a WAV file that is missing. Pick a cab from the list.'),('Muddy or doubled','Another amp or cab simulator is still on, or direct monitoring is on at your interface.'),('Notes cut off','Lower Gate.'),('Too much hum','Raise Gate, lower Gain, turn away from the screen, or use the middle pickup position.'),('Crackles','Raise the buffer size.'),('Delay when playing','Lower the buffer size. In a DAW on Windows, use your interface&rsquo;s ASIO driver.')],('Problem','Try this'))}
<p>Still stuck? Open an issue at <a href="https://github.com/LexLongcoding/TealAmp/issues">github.com/LexLongcoding/TealAmp/issues</a> with your system, DAW and what happened.</p></section>

<section>{h(13)}{tab([('Formats','VST3 and standalone, 64-bit'),('Channels','Stereo in and out. The input is summed to mono, like a real amp; cabs and effects are stereo.'),('Latency','0 samples reported'),('Oversampling','4x up to 48 kHz, 2x at 88.2 and 96 kHz, none at 176.4 kHz and above')])}
<h3>Impulse responses</h3><p>IR: Darwin&rsquo;s Cat, <a href="https://darwinscat.com">darwinscat.com</a>, licensed under <a href="https://creativecommons.org/licenses/by/4.0/">CC BY 4.0</a>. They were shortened to 43 ms and leveled for Teal. Darwin&rsquo;s Cat makes them from a physical model of speaker, box and microphone; they are not recordings.</p>
<h3>Fonts and software</h3><p>Shrikhand and Fira Sans (SIL Open Font License). DPF and pugl (ISC), NanoVG (zlib), miniaudio (public domain or MIT-0). The fuzz uses component values from Kit Rae&rsquo;s traces at <a href="https://www.bigmuffpage.com">bigmuffpage.com</a>.</p>
<p>Teal is an independent project. It is not affiliated with or endorsed by any amplifier, pedal or speaker maker.</p></section>

<section>{h(14)}<table class=p><thead><tr><th>Preset</th><th>Style</th><th>Voice</th><th>Pedal</th><th>Cabs A, B</th></tr></thead>{rows}</table></section>
<section>{h(15)}<h3>Guitar (69)</h3>{tab([]) if 0 else '<table class=k>'+glist(False)+'</table>'}<h3>Bass (70)</h3><table class=k>{glist(True)}</table></section></html>'''
(H/'manual.html').write_text(html)
ch=next(c for c in('google-chrome','chromium','chromium-browser','google-chrome-stable') if shutil.which(c))
subprocess.run([ch,'--headless','--no-sandbox','--disable-gpu','--no-pdf-header-footer',f'--print-to-pdf={H/"Teal-User-Manual.pdf"}',f'file://{H/"manual.html"}'],check=True,capture_output=True)
