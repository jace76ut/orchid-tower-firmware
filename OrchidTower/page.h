// OrchidTower web app (served from the board). Edit freely; it is plain HTML/CSS/JS.
// The firmware sends a compressed copy, page_gz.h. After an edit run "python3 tools/pack_page.py" to renew it. If you
// don't, the firmware notices when it is compiled and sends this plain page instead (about 36 KB larger).
#pragma once
constexpr char PAGE[] PROGMEM = R"ORCHID(<!doctype html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#0b1a13">
<title>Orchid Tower</title>
<style>
:root{--bg:#0b1a13;--leaf:#173a2a;--moss:#24533c;--gold:#d9b86a;--gold2:#f3dfa8;--orchid:#d06aa8;--orchid2:#f1a9d2;
 --ink:#eef3ea;--mute:#9fb5a6;--card:rgba(20,48,35,.62);--line:rgba(217,184,106,.28);--warn:#e8a04a;--water:#6cc4d8}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.45 "Segoe UI",system-ui,-apple-system,sans-serif}
body{min-height:100vh;background:
 radial-gradient(900px 500px at 110% -10%,rgba(208,106,168,.22),transparent 60%),
 radial-gradient(700px 500px at -20% 30%,rgba(217,184,106,.12),transparent 60%),
 radial-gradient(800px 600px at 50% 120%,rgba(36,83,60,.7),transparent 70%),var(--bg);background-attachment:fixed}
.leaves{position:fixed;inset:0;pointer-events:none;opacity:.18;z-index:0}
main{position:relative;z-index:1;max-width:560px;margin:0 auto;padding:18px 16px 110px}
h1,h2,h3{font-family:Georgia,"Times New Roman",serif;font-weight:400;letter-spacing:.3px;margin:0}
header{display:flex;align-items:center;gap:12px;margin:4px 0 14px}
header h1{font-size:28px;font-style:italic;color:var(--gold2)}
header .sub{color:var(--mute);font-size:12.5px;letter-spacing:2.5px;text-transform:uppercase}
.card{background:var(--card);border:1px solid var(--line);border-radius:20px;padding:16px 16px 14px;margin:12px 0;
 backdrop-filter:blur(6px);box-shadow:0 10px 30px rgba(0,0,0,.25)}
.card h2{font-size:19px;color:var(--gold2);margin-bottom:8px;display:flex;align-items:center;gap:8px}
.card h2 small{font:12px "Segoe UI",system-ui,sans-serif;color:var(--mute);margin-left:auto}
.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap}
.muted{color:var(--mute);font-size:13px}
.big{font-family:Georgia,serif;font-size:30px;color:var(--ink)}
.pill{display:inline-block;padding:3px 10px;border-radius:99px;font-size:12px;border:1px solid var(--line);color:var(--gold2)}
.pill.warn{border-color:var(--warn);color:var(--warn)} .pill.ok{border-color:#7fc59a;color:#a8e0bb}
button{font:inherit;border:1px solid var(--line);background:rgba(217,184,106,.12);color:var(--gold2);padding:10px 14px;border-radius:14px;cursor:pointer}
button.primary{background:linear-gradient(135deg,#c79a45,#e7c97f);color:#1b2a1f;border:0;font-weight:600}
button.orchid{background:linear-gradient(135deg,#b84f8f,#e08cc0);color:#fff;border:0}
button.ghost{background:transparent}
button:active{transform:scale(.94);filter:brightness(1.25)}
button{transition:box-shadow .2s,opacity .2s,filter .1s,transform .1s}
button.busy{opacity:.6;pointer-events:none} button.busy:after{content:" \2026"}
button.done{box-shadow:0 0 0 3px #7fc59a} button.done:after{content:" \2713"}
button.fail{box-shadow:0 0 0 3px #e06060} button.fail:after{content:" \2715"}
button.lit{box-shadow:0 0 0 3px var(--orchid2)}
input,select{font:inherit;color:var(--ink);background:rgba(0,0,0,.25);border:1px solid var(--line);border-radius:12px;padding:9px 10px;min-width:0}
input[type=time]{min-width:110px} input[type=number]{width:90px}
input[type=range]{width:100%;accent-color:var(--orchid);background:none;border:0;padding:0}
label{display:block;color:var(--mute);font-size:12.5px;margin:10px 0 4px;letter-spacing:.4px}
.days{display:flex;gap:6px}
.days span{width:36px;height:36px;border-radius:50%;display:grid;place-items:center;border:1px solid var(--line);color:var(--mute);font-size:13px;cursor:pointer;user-select:none}
.days span.on{background:radial-gradient(circle at 35% 30%,var(--orchid2),var(--orchid));color:#2a0f20;border-color:transparent;font-weight:600}
.switch{position:relative;width:46px;height:26px;flex:none}
.switch input{opacity:0;width:0;height:0}
.switch i{position:absolute;inset:0;border-radius:99px;background:rgba(255,255,255,.12);border:1px solid var(--line);transition:.2s}
.switch i:after{content:"";position:absolute;width:20px;height:20px;left:2px;top:2px;border-radius:50%;background:var(--mute);transition:.2s}
.switch input:checked+i{background:rgba(208,106,168,.45)} .switch input:checked+i:after{left:22px;background:var(--orchid2)}
.seg{display:inline-flex;border:1px solid var(--line);border-radius:12px;overflow:hidden}
.seg button{border:0;border-radius:0;background:transparent;color:var(--mute);padding:8px 12px}
.seg button.on{background:rgba(217,184,106,.22);color:var(--gold2)}
.times{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
.tank{display:flex;gap:16px;align-items:center}
.vessel{width:78px;height:118px;border-radius:14px 14px 30px 30px;border:2px solid var(--gold);position:relative;overflow:hidden;flex:none;background:rgba(0,0,0,.25)}
.vessel .w{position:absolute;left:0;right:0;bottom:0;background:linear-gradient(180deg,rgba(108,196,216,.55),rgba(40,120,150,.85));transition:height .8s}
.vessel .w:before{content:"";position:absolute;left:-20%;right:-20%;top:-6px;height:12px;border-radius:50%;background:rgba(160,225,240,.55)}
.glow{display:flex;align-items:center;gap:14px}
.bulb{width:58px;height:58px;border-radius:50%;flex:none;border:1px solid var(--line);transition:.5s}
nav{position:fixed;left:0;right:0;bottom:0;z-index:5;display:flex;justify-content:center;padding:8px 8px calc(8px + env(safe-area-inset-bottom));
 background:linear-gradient(0deg,rgba(8,20,14,.98),rgba(8,20,14,.85));border-top:1px solid var(--line)}
nav div{display:flex;max-width:560px;width:100%;justify-content:space-around}
nav button{border:0;background:none;color:var(--mute);display:flex;flex-direction:column;align-items:center;gap:2px;font-size:11.5px;padding:6px 8px}
nav button svg{width:24px;height:24px}
nav button.on{color:var(--gold2)}
.tab{display:none} .tab.on{display:block;animation:fade .35s}
@keyframes fade{from{opacity:0;transform:translateY(6px)}to{opacity:1}}
.log .e{display:flex;gap:10px;padding:6px 0;border-bottom:1px dashed rgba(217,184,106,.15);font-size:13.5px}
.log .e b{font-weight:400;color:var(--mute);min-width:72px;flex:none}
.log details{border-bottom:1px dashed rgba(217,184,106,.18)}
.log details details{margin-left:14px;border-bottom:0;border-top:1px dashed rgba(217,184,106,.12)}
.log summary{cursor:pointer;list-style:none;display:flex;align-items:center;gap:8px;padding:9px 0;color:var(--gold2)}
.log summary::-webkit-details-marker{display:none}
.log summary:before{content:"\25B8";color:var(--mute);display:inline-block;transition:transform .2s;width:10px}
.log details[open]>summary:before{transform:rotate(90deg)}
.log summary small{margin-left:auto;color:var(--mute);font-size:12px}
.log details.mo>summary{font-family:Georgia,serif;font-size:17px}
.log details.dy>summary{color:var(--ink);font-size:14px}
.log details.dy .e{padding-left:18px}
.banner{border-radius:16px;padding:12px 14px;margin:10px 0;background:linear-gradient(135deg,rgba(208,106,168,.25),rgba(217,184,106,.15));border:1px solid rgba(241,169,210,.45)}
.prog{border-top:1px solid var(--line);margin-top:12px;padding-top:12px}
.hint{font-size:12.5px;color:var(--mute);margin-top:6px}
.towers{display:flex;gap:8px;overflow-x:auto;padding:2px 0 6px;margin:-4px 0 4px}
.towers button{white-space:nowrap;padding:7px 12px;border-radius:99px;font-size:13px;background:rgba(0,0,0,.2);color:var(--mute)}
.towers button.on{background:linear-gradient(135deg,rgba(208,106,168,.5),rgba(217,184,106,.35));color:#fff;border-color:transparent}
.follow{opacity:.45;pointer-events:none}
.tw{display:grid;grid-template-columns:1fr auto;gap:2px 10px;padding:8px 0;border-bottom:1px dashed rgba(217,184,106,.15);cursor:pointer}
.tw b{font-family:Georgia,serif;font-weight:400;color:var(--gold2);font-size:16px}
.tick{position:relative;padding:0 11px;margin-top:4px}
.tick input[type=range]{width:calc(100% + 22px);margin:0 -11px}
.tick .marks{height:8px;background:repeating-linear-gradient(90deg,var(--gold) 0 1px,transparent 1px 10%);background-size:100% 100%;opacity:.7;
 -webkit-mask:linear-gradient(#000,#000);border-right:1px solid var(--gold)}
.tick .marks.maj{height:13px;margin-top:-13px;background:repeating-linear-gradient(90deg,var(--gold2) 0 2px,transparent 2px 20%);opacity:.9;border-right:2px solid var(--gold2)}
.tick .nums{position:relative;height:16px;font-size:11px;color:var(--mute)}
.tick .nums span{position:absolute;transform:translateX(-50%)}
.big2{font-family:Georgia,serif;font-size:22px;color:var(--gold2)}
table.cal{width:100%;border-collapse:collapse;font-size:13.5px;margin-top:8px} table.cal td,table.cal th{padding:4px 6px;border-bottom:1px dashed rgba(217,184,106,.2);text-align:left}
.toast{position:fixed;left:50%;bottom:90px;transform:translateX(-50%);background:#1d3b2c;border:1px solid var(--gold);color:var(--gold2);padding:10px 16px;border-radius:14px;opacity:0;transition:.3s;z-index:9}
.toast.on{opacity:1}
hr{border:0;border-top:1px solid var(--line);margin:14px 0}
.bars{position:fixed;left:0;right:0;top:0;z-index:6;box-shadow:0 6px 18px rgba(0,0,0,.45)}
.bar{display:none;padding:calc(9px + env(safe-area-inset-top)) 16px 9px;background:var(--warn);color:#1b1408}
.bar.on{display:block;animation:fade .25s} .hand.on+.bar{padding-top:9px}
.bar div{display:flex;align-items:center;gap:12px;max-width:528px;margin:0 auto;font-size:13.5px;line-height:1.35}
.bar span{flex:1} .bar b{display:block;font-size:15px}
.bar button{background:#12281d;border:0;font-weight:600;flex:none}
.hand{background:#5d2a4b;color:#f8e6f0} .hand button{background:var(--orchid2);color:#2a0f20}
body{overflow-anchor:none}
</style></head><body>
<svg class="leaves" viewBox="0 0 400 800" preserveAspectRatio="xMidYMid slice"><g fill="none" stroke="#7fbf8f" stroke-width="1.2">
<path d="M-20 700 C 80 600, 120 520, 90 400 C 160 500, 150 620, 60 760"/><path d="M420 120 C 330 180, 300 260, 330 380 C 260 300, 270 190, 360 80"/>
<path d="M430 640 C 340 600, 270 640, 240 760"/><path d="M-30 160 C 40 200, 70 260, 60 330"/></g></svg>
<div class="bars"><div class="bar hand" id="hand" role="status"><div><span><b id="handT"></b><i id="handU" style="font-style:normal"></i></span><button onclick="setLightMode('schedule')">Back to schedule</button></div></div>
<div class="bar" id="unsaved" role="status"><div><span><b id="unsavedT"></b>Changes won't take effect until you save.</span><button onclick="saveAll()">Save</button></div></div></div>
<main>
<header>
 <svg width="52" height="52" viewBox="0 0 64 64"><g transform="translate(32 30)">
  <g fill="#e9a6cf" stroke="#b34f8c" stroke-width=".8">
   <ellipse rx="7" ry="17" transform="rotate(-62) translate(0 -13)"/><ellipse rx="7" ry="17" transform="rotate(62) translate(0 -13)"/>
   <ellipse rx="6" ry="15" transform="translate(0 -14)"/><ellipse rx="9" ry="14" transform="rotate(-135) translate(0 -12)"/><ellipse rx="9" ry="14" transform="rotate(135) translate(0 -12)"/></g>
  <path d="M-8 4 C -6 16, 6 16, 8 4 C 4 8,-4 8,-8 4Z" fill="#f3dfa8" stroke="#c79a45" stroke-width=".8"/>
  <circle r="3" cy="1" fill="#7a2357"/></g></svg>
 <div><h1>Orchid Tower</h1><div class="sub" id="clock">cultivating&hellip;</div></div>
</header>
<div class="towers" id="towers"></div>

<!-- ============ GARDEN ============ -->
<section class="tab on" id="t-garden">
 <div id="banners"></div>
 <div class="card" id="allCard" style="display:none"><h2>Your towers <small>tap to open</small></h2><div id="allTowers"></div></div>
 <div class="card"><h2>Reservoir <small id="tankSub"></small></h2>
  <div class="tank"><div class="vessel"><div class="w" id="wfill" style="height:50%"></div></div>
   <div><div class="big" id="tankPct">&ndash;</div><div class="muted" id="tankMl"></div><div class="muted" id="tankDays"></div>
    <div class="row" style="margin-top:8px"><button onclick="refill()">I refilled it</button></div></div></div></div>
 <div class="card"><h2>Rain <small id="pumpSub"></small></h2>
  <div class="muted" id="nextWater">&ndash;</div>
  <div class="row" style="margin-top:10px"><button class="primary" onclick="water(10)">Mist 10 s</button><button class="primary" onclick="water(20)">Shower 20 s</button><button onclick="water(40)">Soak 40 s</button><button class="ghost" onclick="api('/api/stop')">Stop</button></div>
  <label>Run now for</label><div class="row"><input type="number" id="manDur" min="1" value="15"><select id="manU"><option value="1">seconds</option><option value="60" selected>minutes</option><option value="3600">hours</option></select><button class="primary" onclick="waterFor()">Run</button></div>
  <div class="hint">Runs once for as long as you set, with no time limit. Keep an eye on the reservoir estimate; Stop ends it early.</div></div>
 <div class="card"><h2>Canopy light <small id="lightSub"></small></h2>
  <div class="glow"><div class="bulb" id="bulb"></div><div style="flex:1"><div class="big" id="lightPct">&ndash;</div><div class="muted" id="lightMode"></div></div></div>
  <div class="seg" style="margin-top:12px"><button id="lmS" onclick="setLightMode('schedule')">Automatic</button><button id="lmM" onclick="setLightMode('manual')">By hand</button></div>
  <div id="manBox" style="display:none;margin-top:10px">
   <label>Brightness <b id="manV"></b></label>
   <input type="range" min="0" max="100" id="ovr" oninput="manSet(this.value)">
   <div class="row" style="margin-top:8px"><button onclick="manSet(0,1)">Off</button><button onclick="manSet(25,1)">25%</button><button onclick="manSet(50,1)">50%</button><button class="primary" onclick="manSet(100,1)">Full</button></div>
   <div id="keepBox"><label>How long it stays like this</label>
   <div class="seg"><button id="hkE" onclick="setKeep(0)">Ends by itself</button><button id="hkK" onclick="setKeep(1)">Keep until I change it</button></div></div>
   <div class="hint" id="handH"></div></div></div>
 <div class="card"><h2>Nourish <small id="fertSub"></small></h2>
  <div id="fertText" class="muted"></div>
  <div class="row" style="margin-top:10px"><button class="orchid" id="fedBtn" onclick="fed()">Fed today</button></div></div>
 <div class="card"><h2>Journal <small id="jSub"></small></h2><div class="muted" id="jMsg"></div><div class="log" id="log"></div>
  <div class="hint">Kept on the tower with no limit, so it survives restarts, updates and power cuts. Tap a month, week or day to open or close it.</div></div>
</section>

<!-- ============ WATER ============ -->
<section class="tab" id="t-water">
 <div class="card"><h2>Rain programs</h2>
  <div class="hint">Like a sprinkler timer: pick days of the week or every few days, up to four start times or a repeat (for example every 6 hours), and how long each shower runs in seconds, minutes or hours. There is no time limit, so keep an eye on the reservoir estimate. Programs that overlap simply take turns.</div>
  <div id="wfollow"></div><div id="wprogs"></div>
  <div class="row" style="margin-top:14px" id="wsave"><button class="primary" onclick="saveAll()">Save rain programs</button></div></div>
</section>

<!-- ============ LIGHT ============ -->
<section class="tab" id="t-light">
 <div class="card"><h2>Light schedule</h2>
  <div class="hint">One schedule runs every light ring. Set an off time or how long they stay on, and repeat it if you like (for example on 2 hours, every 6 hours), or have the lights follow the sun: on at sunrise, off at sunset for your ZIP code. While you set it up, the brightness slider shows on the lights straight away, whatever the time. The times only take effect when you save.</div>
  <div id="lfollow"></div><div id="lprogs"></div>
  <div class="muted" id="lprev" style="margin-top:8px"></div>
  <div class="row" style="margin-top:14px" id="lsave"><button class="primary" onclick="saveAll(1)">Save light schedule</button><button class="ghost" id="lcancel" style="display:none" onclick="api('/api/preview?off=1')">Stop preview</button></div></div>
</section>

<!-- ============ CARE ============ -->
<section class="tab" id="t-care">
 <div class="card"><h2>Reservoir estimate</h2>
  <div class="hint">The tower recirculates, so pumping uses no water by itself. The estimate counts only evaporation: one rate while the pump is idle and one while it runs. Tap "I refilled it" whenever you top up.</div>
  <div class="row"><div><label>Tank size (mL)</label><input type="number" id="c-tank"></div>
   <div><label>Pump flow (mL/min)</label><input type="number" id="c-flow"></div></div>
  <div class="row"><div><label>Evaporation when idle (mL/day)</label><input type="number" id="c-evap"></div>
   <div><label>Evaporation while running (mL/hour)</label><input type="number" id="c-evapRun"></div>
   <div><label>Warn below (%)</label><input type="number" id="c-low"></div></div>
  <div class="row" style="margin-top:10px"><input type="number" id="setMl" placeholder="mL in tank now"><button onclick="setLevel()">Set level</button></div>
  <div class="hint">Below the warning level the tower warns you, but scheduled showers still run because the level is only an estimate.</div></div>
 <div class="card"><h2>Feeding rhythm</h2>
  <div class="row"><label class="switch"><input type="checkbox" id="c-fertEn"><i></i></label><span>Fertilizer reminders</span></div>
  <div class="row"><div><label>Feed every (days)</label><input type="number" id="c-fertDays"></div>
   <div><label>Fresh-water flush every (feedings)</label><input type="number" id="c-flush"></div></div>
  <div class="hint">Orchids love "weakly, weekly": a quarter-strength orchid fertilizer in the reservoir each week, with a fresh-water flush every month to rinse salts from the roots.</div></div>
 <div class="row"><button class="primary" onclick="saveAll()">Save care settings</button></div>
</section>

<!-- ============ SETUP ============ -->
<section class="tab" id="t-setup">
 <div class="card"><h2>Test the wiring</h2>
  <div class="hint">Plain on / off, no schedules or fades. The pump test stops by itself after 60 s. The light buttons set the lights by hand; the bar at the top says until when, and its Back to schedule button ends it sooner.</div>
  <div class="row" style="margin-top:10px"><b style="width:64px">Pump</b><button class="primary" id="tpOn" onclick="test('pump',1)">ON</button><button id="tpOff" onclick="test('pump',0)">OFF</button><span class="pill" id="tPump">&ndash;</span></div>
  <div class="row" style="margin-top:10px"><b style="width:64px">Lights</b><button class="primary" id="tlOn" onclick="test('light',1)">ON</button><button id="tlOff" onclick="test('light',0)">OFF</button><span class="pill" id="tLight">&ndash;</span></div>
  <label>Light dimmer <span id="tdimV"></span></label><input type="range" min="0" max="100" value="100" id="tdim" oninput="dimTest(this.value)">
  <div class="hint">Slide it and watch the strip: it should get clearly dimmer below about 50%. If the board shows the duty changing but the strip stays the same brightness, the light switch can't dim - tell Claude which switch board it is.</div>
  <div class="hint" style="margin-top:10px"><b>Reading the result:</b> the pill shows what the board is sending. Then look at that switch's small red LED.<br>
  &bull; Board ON, switch LED <b>off</b> &rarr; the signal isn't arriving: check that jumper (GPIO 4 pump / GPIO 5 lights) and its GND jumper.<br>
  &bull; Board ON, switch LED <b>on</b>, device dead &rarr; the signal works; check the device side: its red on <b>+</b> with the Wago red, its black on <b>LOAD</b>, and (lights) the strip clip.<br>
  &bull; Switch LED on while the board says OFF &rarr; tell Claude.</div></div>
 <div class="card"><h2>This tower</h2>
  <label>Name</label><input id="tname" style="width:100%;font-family:Georgia,serif;font-size:17px">
  <label>Rain schedule</label><select id="fW" style="width:100%"></select>
  <label>Light schedule</label><select id="fL" style="width:100%"></select>
  <div class="hint">Follow another tower to share its schedule: it is copied every 5 minutes and kept even if that tower goes offline. Reservoir, feeding and hand watering always stay per tower.</div>
  <div class="hint" id="syncSt"></div>
  <div class="row" style="margin-top:10px"><button class="primary" onclick="saveLink()">Save tower</button><button class="ghost" onclick="scanTowers()">Look for towers</button></div>
  <div class="hint" id="addr"></div></div>
 <div class="card"><h2>Home Wi-Fi <small id="wifiSub"></small></h2>
  <div class="hint">Join your home network so the tower keeps exact time and can find your other towers. Its own network (192.168.4.1) always stays on as a back door.</div>
  <div class="hint" id="staMsg"></div>
  <label>Network name</label><div class="row"><input id="ssid" style="flex:1" list="nets"><button class="ghost" onclick="scanNets()">Find networks</button></div>
  <datalist id="nets"></datalist><div id="netList" class="row" style="margin-top:6px"></div>
  <label>Password</label><input id="pass" type="password" style="width:100%">
  <div class="row" style="margin-top:10px"><button class="primary" onclick="saveWifi()">Join &amp; restart</button></div>
  <div class="hint">After it restarts (about 20 s), rejoin the tower's own network on your phone and come back here: the line above says whether it connected and, if not, why.</div></div>
 <div class="card"><h2>Firmware <small id="fwv"></small></h2>
  <div class="hint" id="fwStatus">New versions are published automatically; the tower checks once a day.</div>
  <div class="row" style="margin-top:10px"><button onclick="fwCheck()">Check for updates</button><button class="primary" id="fwGo" style="display:none" onclick="fwUpdate()">Update now</button></div>
  <div class="hint">Updating takes about a minute; the pump and lights pause, then the tower restarts. Settings and schedules are kept.</div>
  <details style="margin-top:10px"><summary class="muted">Advanced: install a file from your computer</summary>
  <div class="hint">From Arduino IDE: <b>Sketch &rarr; Export Compiled Binary</b>, then pick <b>OrchidTower.ino.bin</b> from the sketch folder's <b>build</b> folder.</div>
  <input type="file" id="fwfile" accept=".bin" style="width:100%;margin-top:10px">
  <div class="row" style="margin-top:10px"><button class="primary" onclick="flash()">Upload &amp; restart</button><span class="muted" id="fwprog"></span></div></details></div>
 <div class="card"><h2>Tower password</h2>
  <div class="hint">Password for the tower's own network <b id="apn"></b> and for Arduino IDE uploads. At least 8 characters. The tower restarts after saving.</div>
  <div class="row" style="margin-top:8px"><input id="appass" type="password" placeholder="new password" style="flex:1"><button onclick="saveApPass()">Save</button></div></div>
 <div class="card"><h2>Time</h2>
  <label>Time zone</label>
  <select id="c-tz" style="width:100%">
   <option value="MST7MDT,M3.2.0,M11.1.0">Mountain (Denver / Salt Lake)</option><option value="MST7">Arizona</option>
   <option value="PST8PDT,M3.2.0,M11.1.0">Pacific</option><option value="CST6CDT,M3.2.0,M11.1.0">Central</option>
   <option value="EST5EDT,M3.2.0,M11.1.0">Eastern</option><option value="HST10">Hawaii</option></select>
  <div class="row" style="margin-top:10px"><button onclick="saveAll()">Save time zone</button><button class="ghost" onclick="syncTime()">Use this phone's clock</button></div>
  <div class="hint">On home Wi-Fi the clock sets itself from the internet.</div></div>
</section>
</main>

<nav><div>
 <button class="on" data-t="garden" onclick="tab(this)"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6"><path d="M12 21c0-6 0-9 0-12M12 9c-4 0-6-3-6-6 4 0 6 3 6 6zm0 3c4 0 6-3 6-6-4 0-6 3-6 6z"/></svg>Garden</button>
 <button data-t="water" onclick="tab(this)"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6"><path d="M12 3s6 7 6 11a6 6 0 0 1-12 0c0-4 6-11 6-11z"/></svg>Rain</button>
 <button data-t="light" onclick="tab(this)"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.5 1.5M17.5 17.5L19 19M5 19l1.5-1.5M17.5 6.5L19 5"/></svg>Light</button>
 <button data-t="care" onclick="tab(this)"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6"><path d="M7 20h10M9 20l-1-8h8l-1 8M12 12c0-4 2-7 5-8-1 3-2 6-5 8zm0 0c0-3-2-5-4-6 0 2 1 5 4 6z"/></svg>Care</button>
 <button data-t="setup" onclick="tab(this)"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6"><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1"/></svg>Setup</button>
</div></nav>
<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
const DAYS=['S','M','T','W','T','F','S'];
let CFG=null, ST=null, BASE='', TOWERS=[];
function toast(t){const e=$('toast');e.textContent=t;e.classList.add('on');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('on'),1800);}
function tab(b){if(b.dataset.t!=='light'&&ST&&ST.prev>=0)api('/api/preview?off=1');
 document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('on',x===b));
 document.querySelectorAll('.tab').forEach(s=>s.classList.toggle('on',s.id==='t-'+b.dataset.t));scrollTo(0,0);}
let LASTBTN=null;
document.addEventListener('click',e=>{const b=e.target.closest('button');if(!b||b.closest('nav'))return;
 if(navigator.vibrate)navigator.vibrate(12);LASTBTN=b;b.classList.remove('done','fail');b.classList.add('busy');
 clearTimeout(b._t);b._t=setTimeout(()=>b.classList.remove('busy'),6000);},true);
function mark(ok){const b=LASTBTN;if(!b)return;LASTBTN=null;clearTimeout(b._t);b.classList.remove('busy');b.classList.add(ok?'done':'fail');
 b._t=setTimeout(()=>b.classList.remove('done','fail'),1600);}
async function api(u,body){const quiet=u==='/api/state';try{const r=await fetch(BASE+u,body?{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body}:{});
 const j=await r.json();if(j&&j.tv!==undefined)show(j);if(!quiet)mark(r.ok);return j;}catch(e){if(!quiet){mark(false);toast('Tower not reachable');}}}
function water(s){if(ST&&ST.pump)return toast('Already raining - tap Stop first');api('/api/pump?s='+s);toast('Rain for '+fmtDur(s));}
function waterFor(){const n=Math.round(+$('manDur').value||0);if(n<1)return toast('Enter how long to run');water(n*(+$('manU').value));}
function fmtDur(s){s=Math.round(+s||0);if(s<60)return s+' s';if(s<3600)return Math.floor(s/60)+' min'+(s%60?' '+(s%60)+' s':'');const m=Math.floor(s%3600/60);return Math.floor(s/3600)+' h'+(m?' '+m+' min':'');}
const USEC=[1,60,3600];
function unitSel(cls,opts,val){return '<select class="'+cls+'">'+opts.map(o=>'<option value="'+o[0]+'"'+(o[0]==val?' selected':'')+'>'+o[1]+'</option>').join('')+'</select>';}
function refill(){api('/api/refill');toast('Reservoir full');}
function setLevel(){const v=$('setMl').value;if(v!=='')api('/api/refill?ml='+v).then(()=>toast('Level set'));}
function fed(){api('/api/fed');toast('Noted in the journal');}
let DIMT=0,PRVT=0,MANT=0,MANHOLD=0;
function dimTest(v){$('tdimV').textContent=v+'%';clearTimeout(DIMT);DIMT=setTimeout(()=>api('/api/test?dev=light&v='+v),120);}
function previewLight(v){clearTimeout(PRVT);PRVT=setTimeout(()=>api('/api/preview?v='+v),120);}
function setLightMode(m){api('/api/light?mode='+m);toast(m==='manual'?'Lights set by hand':'Following the schedule');}
function setKeep(k){api('/api/light?mode=manual&keep='+k);}
// By hand ends at the schedule's next change, worked out by the tower. handEnds: "sunrise at 7:51 AM" in the tower's time, or ''
function handEnds(s){if(!s.manEnd||!s.tv||s.manKeep)return '';
 const f=o=>new Date((s.manEnd+s.manOff*60)*1000).toLocaleString([],Object.assign({timeZone:'UTC'},o));
 return ['','your on time','your off time','sunrise','sunset'][s.manKind]+(s.manEnd-s.now>86400?' on '+f({weekday:'long'}):'')+' at '+f({hour:'numeric',minute:'2-digit'});}
function handNever(s){return s.manEnd===undefined||s.manKeep?'':!s.tv?'Ends at the next light time, once the tower knows what time it is.':
 s.manKind===5?'The light schedule is off, so this stays until you change it.':s.manKind===6?'No light days are switched on, so this stays until you change it.':'Ends at the next light time.';}
let BARH=0;
function handBar(s){const on=!!s.manual,b=$('hand'),e=handEnds(s),n=handNever(s),set=(id,t)=>{if($(id).textContent!==t)$(id).textContent=t;};
 if(on){set('handT',s.prev>=0?'Lights are set by hand':s.man?'Lights are on by hand at '+s.man+'%':'Lights are off by hand');
  set('handU',e?'Until '+e+'.':n||'Kept until you change it.');
  set('handH',e?'Stays until '+e+', then the schedule takes over again.':n||'Stays like this, past your light times, until you tap Automatic or Back to schedule.');}
 $('keepBox').style.display=s.manEnd===undefined||s.manKind>4?'none':'';$('hkE').classList.toggle('on',!s.manKeep);$('hkK').classList.toggle('on',!!s.manKeep);   // nothing to choose when no light time is coming, or on older firmware
 b.classList.toggle('on',on);const h=on?b.offsetHeight:0;   // make room for it, without moving what is on the screen
 if(h!==BARH){const d=h-BARH,y=scrollY;BARH=h;document.body.style.paddingTop=h?h+'px':'';if(y>0)scrollTo(0,y+d);}}
function manSet(v,now){$('manV').textContent=v+'%';$('ovr').value=v;MANHOLD=Date.now()+1500;clearTimeout(MANT);MANT=setTimeout(()=>api('/api/light?mode=manual&v='+v),now?0:120);}
function test(d,on){api('/api/test?dev='+d+'&on='+on);
 toast((d==='pump'?'Pump ':'Lights ')+(on?'ON':'OFF'));}
async function postJ(u,o){const r=await fetch(BASE+u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(o)});return r.json();}
async function fwCheck(){try{const c=await (await fetch(BASE+'/api/fwcheck')).json();render(c,true);mark(true);}catch(e){mark(false);toast('Tower not reachable');}}
async function fwUpdate(){try{const j=await (await fetch(BASE+'/api/fwupdate',{method:'POST'})).json();
 if(j.ok){mark(true);toast('Updating - back in about a minute');$('fwStatus').textContent='Downloading and installing... the page reconnects by itself.';}else{mark(false);toast('No update found');}}catch(e){mark(false);}}
async function saveApPass(){const p=$('appass').value;if(p.length<8)return toast('At least 8 characters');
 try{const j=await (await fetch(BASE+'/api/appass',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({p})})).json();
  mark(!!j.ok);toast(j.ok?'Saved - tower restarting':'Could not save');}catch(e){mark(true);toast('Tower restarting');}}
function flash(){const f=$('fwfile').files[0];if(!f)return toast('Pick the .bin file first');
 if(!/\.bin$/i.test(f.name)||f.size<200000)return toast('That is not the firmware .bin');
 const fd=new FormData();fd.append('firmware',f,f.name);const x=new XMLHttpRequest();x.open('POST',BASE+'/update');
 x.upload.onprogress=e=>{if(e.lengthComputable)$('fwprog').textContent='Uploading '+Math.round(e.loaded/e.total*100)+'%';};
 x.onload=()=>{let ok=false;try{ok=JSON.parse(x.responseText).ok;}catch(e){}mark(!!ok);$('fwprog').textContent=ok?'Done - restarting, reload in 20 s':'Update failed - nothing changed';toast(ok?'Firmware updated':'Update failed');};
 x.onerror=()=>{$('fwprog').textContent='Connection lost - if the tower restarted, reload in 20 s';};x.send(fd);}
function syncTime(){fetch(BASE+'/api/time?t='+Math.floor(Date.now()/1000)).then(()=>{mark(true);toast('Clock set');refresh();}).catch(()=>mark(false));}
function fmtWhen(t){const d=new Date(t*1000),n=new Date();const tm=d.toLocaleTimeString([], {hour:'numeric',minute:'2-digit'});
 const dd=Math.round((new Date(d.toDateString())-new Date(n.toDateString()))/864e5);
 return (dd===0?'today':dd===1?'tomorrow':d.toLocaleDateString([], {weekday:'long'}))+' at '+tm;}
function ago(t){const s=Date.now()/1000-t;if(s<90)return 'just now';if(s<3600)return Math.round(s/60)+' min ago';if(s<86400)return Math.round(s/3600)+' h ago';return Math.round(s/86400)+' d ago';}
function dayChips(mask,cb){const w=document.createElement('div');w.className='days';
 DAYS.forEach((d,i)=>{const s=document.createElement('span');s.textContent=d;if(mask&(1<<i))s.classList.add('on');
  s.onclick=()=>{s.classList.toggle('on');cb();};w.appendChild(s);});w.mask=()=>[...w.children].reduce((m,s,i)=>m|(s.classList.contains('on')?1<<i:0),0);return w;}
function el(h){const t=document.createElement('template');t.innerHTML=h.trim();return t.content.firstChild;}
function esc(s){return String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));}

let PAGEFW='';
function show(s){if(!BASE&&s.fw){if(!PAGEFW)PAGEFW=s.fw;else if(s.fw!==PAGEFW){location.reload();return;}}   // this tower got new firmware: load its new page
 ST=s;
 $('clock').textContent=(TOWERS.length>1&&s.name?s.name+' \u00b7 ':'')+(s.tv?s.clock:'clock not set - Setup tab');
 const pct=Math.max(0,Math.min(100,s.pct));$('wfill').style.height=pct+'%';
 $('tankPct').textContent=Math.round(pct)+'%';$('tankMl').textContent=s.ml+' mL in the reservoir';
 $('tankDays').textContent=s.daysLeft>=999?'':'about '+(s.daysLeft<2?s.daysLeft.toFixed(1):Math.round(s.daysLeft))+' days of rain left';
 $('tankSub').textContent=s.lastRefill?'refilled '+ago(s.lastRefill):'';
 $('pumpSub').innerHTML=s.pump?'<span class="pill ok">raining &middot; '+fmtDur(s.left)+' left</span>':'';
 $('nextWater').textContent=s.pump?('Now: '+s.why):(s.next?'Next: '+s.nextName+', '+fmtWhen(s.next)+' for '+fmtDur(s.nextDur):(s.tv?'No rain scheduled':'Waiting for the clock'));
 const lv=s.light;$('lightPct').textContent=Math.round(lv)+'%';
 $('bulb').style.background='radial-gradient(circle at 40% 35%,rgba(255,244,214,'+(0.15+lv/110)+'),rgba(217,184,106,'+(lv/160)+') 60%,transparent 75%)';
 $('bulb').style.boxShadow='0 0 '+(lv*0.6)+'px rgba(243,223,168,'+(lv/140)+')';
 $('lightMode').textContent=s.prev>=0?'Previewing the schedule at '+s.prev+'%':s.manual?'Set by hand':(s.sunOn?'Following the sun (sunrise '+s.rise+', sunset '+s.set+')':'Following the schedule');
 $('lmS').classList.toggle('on',!s.manual);$('lmM').classList.toggle('on',!!s.manual);$('manBox').style.display=s.manual?'':'none';
 if(Date.now()>MANHOLD&&document.activeElement!==$('ovr')){$('ovr').value=s.man;$('manV').textContent=s.man+'%';}
 $('lprev').innerHTML=s.prev>=0?'<b>The lights are showing '+s.prev+'% now</b> so you can judge it. Save to let the on / off times take over.':(s.manual?'The lights are set by hand right now, so the schedule is waiting. Saving here puts them back on the schedule.':'');
 $('lcancel').style.display=s.prev>=0?'':'none';handBar(s);
 // feeding
 let ft='';const due=CFG&&CFG.fertEn&&s.fertIn<=0;
 if(!CFG||!CFG.fertEn)ft='Reminders are off (Care tab).';
 else if(!s.lastFed)ft='Tap below the first time you feed, and the rhythm begins.';
 else ft=(s.flushNext?'Next: a fresh-water flush':'Next: feeding')+(due?' &mdash; due now':' in '+Math.ceil(s.fertIn/86400)+' days')+'. Last: '+ago(s.lastFed)+'.';
 $('fertText').innerHTML=ft;$('fedBtn').textContent=s.flushNext?'Flushed today':'Fed today';
 $('fertSub').innerHTML=due?'<span class="pill warn">due</span>':'';
 // banners
 let b='';if(CFG&&s.pct<CFG.low)b+='<div class="banner">The water estimate is low &mdash; check the reservoir. Scheduled rain keeps running.</div>';
 if(due&&s.lastFed)b+='<div class="banner">'+(s.flushNext?'Time for a fresh-water flush: empty the reservoir, refill with plain water.':'Feeding day: a quarter-strength orchid fertilizer in the reservoir.')+'</div>';
 if(s.fwBusy)b+='<div class="banner">Installing a firmware update &mdash; the tower restarts in about a minute.</div>';
 else if(s.fwAvail)b+='<div class="banner">Firmware '+esc(s.fwLatest)+' is available. <button onclick="fwUpdate()">Update now</button></div>';
 if(!s.tv)b+='<div class="banner">The tower doesn\'t know the time yet. <button onclick="syncTime()">Use this phone\'s clock</button></div>';
 $('banners').innerHTML=b;
 $('tPump').textContent='board sending: '+(s.pump?'ON ('+fmtDur(s.left)+' left)':'OFF');$('tPump').className='pill'+(s.pump?' ok':'');
 $('tLight').textContent='board sending: '+(s.light>0.5?'ON '+Math.round(s.light)+'% (duty '+Math.round(s.duty)+'%)':'OFF');$('tLight').className='pill'+(s.light>0.5?' ok':'');
 $('tpOn').classList.toggle('lit',!!s.pump);$('tpOff').classList.toggle('lit',!s.pump);
 $('tlOn').classList.toggle('lit',s.light>0.5);$('tlOff').classList.toggle('lit',s.light<=0.5);
 $('wifiSub').innerHTML=s.sta?'<span class="pill ok">'+s.ip+'</span>':'<span class="pill">own network only</span>';
 journal(s);
}

// ---------- journal: month > week > day, newest first. Times are the tower's own time zone. Older months load when opened.
let JM={},JOPEN={},JIDX=[],JSEQ=-1,JBASE=null,JBUSY=false,JPEND=[],JNOW=null;
const UTC={timeZone:'UTC'};
function jD(e){return new Date((e[0]+e[1]*60)*1000);}          // tower-local clock time, read with the UTC getters
function p2(n){return String(n).padStart(2,'0');}
function jDay(d){return d.getUTCFullYear()+'-'+p2(d.getUTCMonth()+1)+'-'+p2(d.getUTCDate());}
function jWk(d){return jDay(new Date(d.getTime()-d.getUTCDay()*86400000));}   // weeks start on Sunday
function jFmt(d,o){return d.toLocaleString([],Object.assign({},o,UTC));}
function jCount(n){return n+(n===1?' entry':' entries');}
async function jLoad(m){const r=await fetch(BASE+'/api/log?m='+m);const j=await r.json();JM[m]=j.e;JPEND=j.p||[];}
async function jRefresh(s){if(JBUSY)return;JBUSY=true;const seq=s.logSeq;
 try{const ix=await (await fetch(BASE+'/api/logmonths')).json();JIDX=ix.months.map(x=>x[0]);
  const cur=JNOW?JNOW.slice(0,7):JIDX[0];
  const want=[cur,...JIDX.filter(m=>m!==cur&&(JM[m]||JOPEN['m'+m]))].filter(Boolean);   // the current month, and any month already open
  for(const m of want)await jLoad(m);
  JSEQ=seq;jDraw();}catch(e){}
 JBUSY=false;}
function journal(s){
 $('jMsg').textContent=s.logMsg||'';
 $('jSub').innerHTML=s.logPct>=90?'<span class="pill warn">storage '+Math.round(s.logPct)+'% full</span>':'';
 if(!s.jfs){$('log').innerHTML=s.log.length?s.log.map(e=>'<div class="e"><b>'+(e[0]>1700000000?ago(e[0]):'&ndash;')+'</b><span>'+esc(e[1])+'</span></div>').join(''):'<div class="muted">Nothing yet.</div>';JSEQ=-1;return;}
 if(JBASE!==BASE){JBASE=BASE;JM={};JOPEN={};JIDX=[];JSEQ=-1;}
 JNOW=s.tv&&s.off!==undefined?jDay(new Date((s.now+s.off*60)*1000)):null;
 if(s.logSeq!==JSEQ)jRefresh(s);}
function jDet(k,cls,title,count,inner,def){const open=k in JOPEN?JOPEN[k]:def;
 return '<details class="'+cls+'" data-k="'+k+'"'+(open?' open':'')+'><summary>'+title+'<small>'+count+'</small></summary>'+inner+'</details>';}
function jMonth(m){const es=JM[m];if(!es)return '<div class="muted" style="padding:6px 0 10px 18px">Loading&hellip;</div>';
 if(!es.length)return '<div class="muted" style="padding:6px 0 10px 18px">Nothing this month.</div>';
 const wk={};es.forEach(e=>{const d=jD(e),w=jWk(d),dy=jDay(d);((wk[w]=wk[w]||{})[dy]=wk[w][dy]||[]).push([d,e[2]]);});
 return Object.keys(wk).sort().reverse().map(w=>{const days=wk[w];const n=Object.values(days).reduce((a,x)=>a+x.length,0);
  const wd=new Date(w+'T00:00:00Z');const curW=JNOW&&jWk(new Date(JNOW+'T00:00:00Z'))===w;
  const inner=Object.keys(days).sort().reverse().map(dy=>{const list=days[dy].slice().sort((a,b)=>b[0]-a[0]);
   const t=jFmt(new Date(dy+'T00:00:00Z'),{weekday:'short',month:'short',day:'numeric'});
   return jDet('d'+dy,'dy',(dy===JNOW?'Today, ':'')+t,jCount(list.length),
    list.map(x=>'<div class="e"><b>'+jFmt(x[0],{hour:'numeric',minute:'2-digit'})+'</b><span>'+esc(x[1])+'</span></div>').join(''),dy===JNOW);}).join('');
  return jDet('w'+w,'wk',(curW?'This week':'Week of '+jFmt(wd,{month:'short',day:'numeric'})),jCount(n),inner,curW);}).join('');}
function jDraw(){const box=$('log');const cur=JNOW?JNOW.slice(0,7):JIDX[0];
 const months=[...new Set([cur,...JIDX].filter(Boolean))].sort().reverse();
 let h=JPEND.length?'<div class="muted" style="padding:6px 0">Waiting for the clock to be set: '+JPEND.map(esc).join('; ')+'</div>':'';
 h+=months.length?months.map(m=>jDet('m'+m,'mo',jFmt(new Date(m+'-01T00:00:00Z'),{month:'long',year:'numeric'}),JM[m]?jCount(JM[m].length):'',jMonth(m),m===cur)).join(''):'<div class="muted">Nothing yet.</div>';
 box.innerHTML=h;
 box.querySelectorAll('details').forEach(d=>d.addEventListener('toggle',()=>{JOPEN[d.dataset.k]=d.open;
  const k=d.dataset.k;if(d.open&&k[0]==='m'&&!JM[k.slice(1)])jLoad(k.slice(1)).then(jDraw).catch(()=>toast('Could not load that month'));}));}
function refresh(){return api('/api/state');}
async function poll(){await refresh();setTimeout(poll,ST&&ST.pump?1000:3000);}

// ---------- program editors
function waterEditor(p,i){
 const d=el('<div class="prog"><div class="row"><label class="switch"><input type="checkbox" '+(p.en?'checked':'')+'><i></i></label>'+
  '<input class="nm" value="'+esc(p.name)+'" style="flex:1;font-family:Georgia,serif;font-size:17px;color:var(--gold2)"><button class="ghost del" onclick="delWater('+i+')">Delete</button></div>'+
  '<label>Repeat</label><div class="seg"><button data-m="0">Days of the week</button><button data-m="1">Every few days</button></div>'+
  '<div class="dwrap" style="margin-top:8px"></div><div class="iwrap row" style="margin-top:8px"><span class="muted">every</span><select class="iv"></select><span class="muted">days, counting from the day you save</span></div>'+
  '<label class="stl">Start times</label><div class="times"></div>'+
  '<div class="seg" style="margin-top:8px"><button data-r="0">Only at these times</button><button data-r="1">Repeat</button></div>'+
  '<div class="repwrap row" style="margin-top:8px"><span class="muted">every</span><input type="number" class="ev" min="1" value="'+(p.ev?p.ev/(p.evu==1?1:60):6)+'">'+unitSel('evu',[[1,'minutes'],[2,'hours']],p.ev?p.evu:2)+
  '<span class="muted">until</span><input type="time" class="until" value="'+(p.until||'')+'"><span class="muted">(blank = end of the day)</span></div>'+
  '<label>Run for</label><div class="row"><input type="number" class="dur" min="1" value="'+Math.max(1,Math.round(p.dur/USEC[p.du||0]))+'">'+unitSel('du',[[0,'seconds'],[1,'minutes'],[2,'hours']],p.du||0)+'<span class="muted est"></span></div></div>');
 const chips=dayChips(p.days,()=>{});d.querySelector('.dwrap').appendChild(chips);
 const iv=d.querySelector('.iv');for(let k=1;k<=14;k++)iv.add(new Option(k,k));iv.value=p.iv||2;
 const times=d.querySelector('.times');p.st.forEach(t=>{times.appendChild(el('<input type="time" value="'+t+'">'));});
 let mode=p.mode;const segs=d.querySelectorAll('.seg button[data-m]');
 const setMode=m=>{mode=m;segs.forEach(b=>b.classList.toggle('on',+b.dataset.m===m));d.querySelector('.dwrap').style.display=m?'none':'';d.querySelector('.iwrap').style.display=m?'':'none';};
 segs.forEach(b=>b.onclick=()=>setMode(+b.dataset.m));setMode(mode);
 let rep=!!p.ev;const rsegs=d.querySelectorAll('.seg button[data-r]');
 const setRep=r=>{rep=r;rsegs.forEach(b=>b.classList.toggle('on',!!+b.dataset.r===r));d.querySelector('.repwrap').style.display=r?'':'none';
  [...times.children].forEach((t,k)=>t.style.display=r&&k>0?'none':'');d.querySelector('.stl').textContent=r?'First start':'Start times';};
 rsegs.forEach(b=>b.onclick=()=>setRep(!!+b.dataset.r));setRep(rep);
 const est=()=>{const sec=(+d.querySelector('.dur').value||0)*USEC[+d.querySelector('.du').value];const ml=Math.round(CFG.flow*sec/60);d.querySelector('.est').textContent='~'+ml+' mL pumped (most drips back)';};
 d.querySelector('.dur').oninput=est;d.querySelector('.du').onchange=est;est();
 d.collect=()=>{const q='w'+i;const o={};o[q+'en']=d.querySelector('.switch input').checked?1:0;o[q+'name']=d.querySelector('.nm').value;
  o[q+'mode']=mode;o[q+'days']=chips.mask();o[q+'iv']=iv.value;o[q+'dur']=d.querySelector('.dur').value;o[q+'du']=d.querySelector('.du').value;
  [...times.children].forEach((t,k)=>o[q+'s'+k]=t.value);
  o[q+'rep']=rep?1:0;o[q+'ev']=d.querySelector('.ev').value;o[q+'evu']=d.querySelector('.evu').value;o[q+'until']=rep?d.querySelector('.until').value:'';return o;};
 return d;}
function lightEditor(p,i){
 const d=el('<div class="prog"><div class="row"><label class="switch"><input type="checkbox" '+(p.en?'checked':'')+'><i></i></label>'+
  '<span style="flex:1;font-family:Georgia,serif;font-size:17px;color:var(--gold2)">Schedule on</span><input class="nm" type="hidden" value="'+esc(p.name)+'"><button class="ghost del" onclick="delLight()">Delete</button></div>'+
  '<label>Days</label><div class="dwrap"></div>'+
  '<label>On and off times</label><div class="seg"><button data-s="0">Clock times</button><button data-s="1">Follow the sun</button></div>'+
  '<div class="sunwrap" style="margin-top:8px"><div class="row"><span class="muted">ZIP code</span><input class="zip" inputmode="numeric" maxlength="5" placeholder="84070" style="width:110px" value="'+esc(CFG.zip||'')+'"></div>'+
  '<div class="hint sunst"></div></div>'+
  '<div class="clockwrap">'+
  '<label>Lights on</label><input type="time" class="ton" value="'+p.on+'">'+
  '<label>Lights off</label><div class="seg"><button data-u="0">At a set time</button><button data-u="1">After a length of time</button></div>'+
  '<div class="offwrap" style="margin-top:8px"><input type="time" class="off" value="'+p.off+'"></div>'+
  '<div class="forwrap row" style="margin-top:8px"><span class="muted">stay on for</span><input type="number" class="for" min="1" value="'+(p.fu==1?p['for']:Math.max(1,Math.round(p['for']/60)))+'">'+unitSel('fu',[[1,'minutes'],[2,'hours']],p.fu||2)+'</div>'+
  '<label>Repeat</label><div class="seg"><button data-p="0">Once a day</button><button data-p="1">Repeat</button></div>'+
  '<div class="lrepwrap row" style="margin-top:8px"><span class="muted">every</span><input type="number" class="ev" min="1" value="'+(p.ev?p.ev/(p.evu==1?1:60):6)+'">'+unitSel('evu',[[1,'minutes'],[2,'hours']],p.ev?p.evu:2)+'<span class="muted">through the day, starting at the on time</span></div></div>'+
  '<label>Brightness <span class="lv">'+p.lvl+'%</span></label><input type="range" class="lvl" min="5" max="100" value="'+p.lvl+'">'+
  '<label>Transition</label><div class="seg"><button data-r="0">Instant on / off</button><button data-r="1">Dawn &amp; dusk fade</button></div>'+
  '<div class="rwrap row" style="margin-top:8px"><span class="muted">fade over</span><select class="ramp"></select><span class="muted">minutes</span></div></div>');
 const chips=dayChips(p.days,()=>{});d.querySelector('.dwrap').appendChild(chips);
 const rs=d.querySelector('.ramp');[5,10,15,20,30,45,60,90,120].forEach(v=>rs.add(new Option(v,v)));rs.value=p.ramp||30;
 d.querySelector('.lvl').oninput=e=>{d.querySelector('.lv').textContent=e.target.value+'%';previewLight(e.target.value);};
 let fade=p.ramp>0;const segs=d.querySelectorAll('.seg button[data-r]');
 const setF=f=>{fade=f;segs.forEach(b=>b.classList.toggle('on',!!+b.dataset.r===f));d.querySelector('.rwrap').style.display=f?'':'none';};
 segs.forEach(b=>b.onclick=()=>setF(!!+b.dataset.r));setF(fade);
 let useFor=!!p.use;const usegs=d.querySelectorAll('.seg button[data-u]');
 const setU=u=>{useFor=u;usegs.forEach(b=>b.classList.toggle('on',!!+b.dataset.u===u));d.querySelector('.offwrap').style.display=u?'none':'';d.querySelector('.forwrap').style.display=u?'':'none';};
 usegs.forEach(b=>b.onclick=()=>setU(!!+b.dataset.u));setU(useFor);
 let sun=!!CFG.sun;const ssegs=d.querySelectorAll('.seg button[data-s]');
 const sunText=()=>{const c=CFG;let t='';
  if(c.place&&c.rise)t='<b>'+esc(c.place)+'</b>: sunrise '+c.rise+', sunset '+c.set+' today. The times move with the seasons by themselves; the fade below runs after sunrise and before sunset.';
  else if(c.place)t='<b>'+esc(c.place)+'</b>. Sunrise and sunset show once the tower\'s clock is set.';
  else t='Enter your ZIP code and save. The tower looks it up once (needs home Wi-Fi), then works out sunrise and sunset itself every day.';
  if(c.sunMsg&&!/^Found/.test(c.sunMsg))t='<b>'+esc(c.sunMsg)+'.</b> '+(c.place?'':'Until then the lights use the clock times. ')+t;
  d.querySelector('.sunst').innerHTML=t;};
 const setS=v=>{sun=v;ssegs.forEach(b=>b.classList.toggle('on',!!+b.dataset.s===v));d.querySelector('.sunwrap').style.display=v?'':'none';d.querySelector('.clockwrap').style.display=v?'none':'';};
 ssegs.forEach(b=>b.onclick=()=>setS(!!+b.dataset.s));setS(sun);sunText();
 let lrep=!!p.ev;const psegs=d.querySelectorAll('.seg button[data-p]');
 const setP=r=>{lrep=r;psegs.forEach(b=>b.classList.toggle('on',!!+b.dataset.p===r));d.querySelector('.lrepwrap').style.display=r?'':'none';};
 psegs.forEach(b=>b.onclick=()=>setP(!!+b.dataset.p));setP(lrep);
 d.collect=()=>{const q='l'+i;const o={};o[q+'en']=d.querySelector('.switch input').checked?1:0;o[q+'name']=d.querySelector('.nm').value;
  o[q+'days']=chips.mask();o[q+'on']=d.querySelector('.ton').value;o[q+'off']=d.querySelector('.off').value;
  o[q+'lvl']=d.querySelector('.lvl').value;o[q+'ramp']=fade?rs.value:0;
  o[q+'use']=useFor?1:0;o[q+'for']=d.querySelector('.for').value;o[q+'fu']=d.querySelector('.fu').value;
  o[q+'rep']=lrep?1:0;o[q+'ev']=d.querySelector('.ev').value;o[q+'evu']=d.querySelector('.evu').value;
  if(i===0){o.l0sun=sun?1:0;o.l0zip=d.querySelector('.zip').value.trim();}return o;};
 return d;}

let WED=[],LED=[];
// ---------- reminder at the top while a schedule differs from what the tower has saved
// Each editor remembers its values from when it was filled in (base). Changing something and changing it back counts as no change.
function snap(e){const o=e.collect();Object.keys(o).forEach(k=>{if(/rep$/.test(k)&&!o[k])['ev','evu','until'].forEach(x=>delete o[k.slice(0,2)+x]);});return JSON.stringify(o);}
function edited(e){return snap(e)!==e.base;}
function unsaved(){return [!CFG.followW&&WED.some(edited),!CFG.followL&&LED.some(edited)];}
function remind(){if(!CFG)return;const [w,l]=unsaved();
 if(w||l){const t=(w&&l?'Rain and light schedules':w?'Rain schedule':'Light schedule')+' not saved';if($('unsavedT').textContent!==t)$('unsavedT').textContent=t;}
 $('unsaved').classList.toggle('on',w||l);}
['input','change','click'].forEach(t=>document.addEventListener(t,remind));
// keep: leave programs with unsaved changes as they are on the screen (for answers that aren't a save of them)
function render(c,keep){CFG=c;
 const fill=(box,old,ps,make,follow)=>{const es=ps.map((p,i)=>{if(keep&&!follow&&old[i]&&edited(old[i]))return old[i];const e=make(p,i);e.base=snap(e);return e;});box.replaceChildren(...es);return es;};
 WED=fill($('wprogs'),WED,c.w,waterEditor,c.followW);LED=fill($('lprogs'),LED,c.l.slice(0,1),lightEditor,c.followL);remind();
 ['tank','flow','evap','evapRun','low','fertDays','flush'].forEach(k=>$('c-'+k).value=c[k]);
 $('c-fertEn').checked=!!c.fertEn;$('c-tz').value=c.tz;$('ssid').value=c.ssid||'';window._ssid0=c.ssid||'';$('pass').value='';$('pass').placeholder=c.passSaved?'saved - leave blank to keep':'';
 $('fwv').textContent=c.fw?'version '+c.fw:'';$('apn').textContent=c.ap||'';
 $('fwStatus').textContent=c.fwMsg||'New versions are published automatically; the tower checks once a day.';$('fwGo').style.display=c.fwAvail?'':'none';
 if(c.fwAvail)$('fwGo').textContent='Update to '+c.fwLatest;$('tname').value=c.name||'';$('staMsg').innerHTML=c.staMsg?('<b>Status:</b> '+esc(c.staMsg)):'';fillFollow();$('syncSt').textContent=c.sync?('Sync: '+c.sync):'';
 $('addr').innerHTML='On home Wi-Fi: <b>http://'+esc(c.host)+'.local</b> &middot; own network: <b>'+esc(c.ap)+'</b> &rarr; 192.168.4.1';
 const fw=!!c.followW,fl=!!c.followL;
 $('wprogs').classList.toggle('follow',fw);$('wsave').style.display=fw?'none':'';
 $('wfollow').innerHTML=fw?'<div class="banner">This tower follows <b>'+esc(hostName(c.followW))+'</b>\'s rain schedule. Edit it on that tower, or choose "Its own schedule" on the Setup tab.</div>':'';
 $('lprogs').classList.toggle('follow',fl);$('lsave').style.display=fl?'none':'';
 $('lfollow').innerHTML=fl?'<div class="banner">This tower follows <b>'+esc(hostName(c.followL))+'</b>\'s light schedule. Edit it on that tower, or choose "Its own schedule" on the Setup tab.</div>':'';
 document.title=(c.name||'Orchid')+' - Orchid Tower';}
async function saveRaw(o,msg,e){try{const r=await fetch(BASE+'/api/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(o)});
 if(!r.ok)throw r;const c=await r.json();e.base=snap(e);render(c,true);mark(true);toast(msg);refresh();}catch(e){mark(false);toast('Could not save');}}
function delWater(i){const n=CFG.w[i].name||('Program '+(i+1));if(!confirm('Delete the rain program "'+n+'"? Its start times are cleared and it is switched off.'))return;
 const q='w'+i,o={};o[q+'en']=0;o[q+'name']='Program '+(i+1);o[q+'mode']=0;o[q+'days']=127;o[q+'iv']=2;o[q+'dur']=20;o[q+'du']=0;o[q+'rep']=0;for(let k=0;k<4;k++)o[q+'s'+k]='';
 saveRaw(o,'Rain program deleted',WED[i]);}
function delLight(){if(!confirm('Delete the light schedule? The lights stop following any times until you set a new one.'))return;
 saveRaw({l0en:0,l0name:'Lights',l0days:127,l0on:'07:00',l0off:'19:00',l0lvl:80,l0ramp:30},'Light schedule deleted',LED[0]);}
async function saveAll(go){const o=go?{l0go:1}:{},sent=[...WED,...LED].map(e=>{Object.assign(o,e.collect());return [e,snap(e)];});
 ['tank','flow','evap','evapRun','low','fertDays','flush'].forEach(k=>o[k]=$('c-'+k).value);o.fertEn=$('c-fertEn').checked?1:0;o.tz=$('c-tz').value;
 try{const r=await fetch(BASE+'/api/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(o)});
  if(!r.ok)throw r;const c=await r.json();sent.forEach(([e,b])=>e.base=b);render(c,true);mark(true);toast('Saved');refresh();}catch(e){mark(false);toast('Could not save');}}
async function scanNets(){toast('Looking for networks...');try{const l=await (await fetch(BASE+'/api/scan')).json();
 const box=$('netList');box.innerHTML='';const seen=new Set();
 l.filter(n=>n.ssid&&!seen.has(n.ssid)&&seen.add(n.ssid)).forEach(n=>{const b=el('<button class="ghost">'+esc(n.ssid)+' <span class="muted">'+(n.rssi>-60?'strong':n.rssi>-75?'ok':'weak')+'</span></button>');b.onclick=()=>{$('ssid').value=n.ssid;$('pass').focus();};box.appendChild(b);});
 mark(true);if(!l.length)toast('No 2.4 GHz networks found');}catch(e){mark(false);toast('Scan failed');}}
function saveWifi(){if(!$('ssid').value)return toast('Enter the network name');
 fetch(BASE+'/api/wifi',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({ssid:$('ssid').value,pass:$('pass').value})})
  .then(r=>r.json()).then(j=>{if(j.ok){mark(true);toast('Saved - restarting, reconnect in 20 s');}else{mark(false);toast('Could not save the network - try again');}}).catch(()=>{mark(true);toast('Restarting - reconnect in 20 s');});}
// ---------- towers
function hostName(h){const t=TOWERS.find(x=>x.host===h);return t?t.name:h;}
async function loadTowers(scan){try{TOWERS=await (await fetch('/api/towers'+(scan?'?scan=1':''))).json();}catch(e){TOWERS=[];}drawTowers();}
function drawTowers(){const bar=$('towers');bar.innerHTML='';
 if(TOWERS.length>1)TOWERS.forEach(t=>{const b=el('<button>'+esc(t.name)+'</button>');const base=t.self?'':'http://'+t.ip;
  b.classList.toggle('on',base===BASE);b.onclick=()=>openTower(base);bar.appendChild(b);});
 drawAll();}
async function openTower(base){if(CFG&&unsaved().some(Boolean)&&!confirm('Your schedule changes are not saved. Open this tower and lose them?'))return;
 BASE=base;drawTowers();try{render(await (await fetch(BASE+'/api/config')).json());refresh();toast('Opened '+(CFG.name||'tower'));}catch(e){toast('That tower is not answering');}}
async function drawAll(){const card=$('allCard');if(TOWERS.length<2){card.style.display='none';return;}card.style.display='';
 const rows=await Promise.all(TOWERS.map(async t=>{const base=t.self?'':'http://'+t.ip;try{const s=await (await fetch(base+'/api/state')).json();
  return '<div class="tw" data-b="'+base+'"><b>'+esc(t.name)+'</b><span class="pill'+(s.pct<20?' warn':'')+'">'+Math.round(s.pct)+'% water</span><span class="muted">'+(s.pump?'raining now':(s.next?'next rain '+fmtWhen(s.next):'no rain set'))+'</span><span class="muted">light '+Math.round(s.light)+'%</span></div>';}
  catch(e){return '<div class="tw"><b>'+esc(t.name)+'</b><span class="pill warn">offline</span></div>';}}));
 $('allTowers').innerHTML=rows.join('');document.querySelectorAll('#allTowers .tw[data-b]').forEach(d=>d.onclick=()=>openTower(d.dataset.b));}
function scanTowers(){toast('Looking for towers...');loadTowers(true).then(()=>{fillFollow();toast(TOWERS.length+' tower'+(TOWERS.length>1?'s':'')+' found');});}
function fillFollow(){if(!CFG)return;[['fW','followW'],['fL','followL']].forEach(([id,k])=>{const s=$(id);s.innerHTML='';s.add(new Option('Its own schedule',''));
  TOWERS.filter(t=>t.host!==CFG.host).forEach(t=>s.add(new Option('Follow '+t.name,t.host)));
  if(CFG[k]&&![...s.options].some(o=>o.value===CFG[k]))s.add(new Option('Follow '+hostName(CFG[k])+' (not seen)',CFG[k]));s.value=CFG[k]||'';});}
async function saveLink(){try{const r=await fetch(BASE+'/api/link',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
 body:new URLSearchParams({name:$('tname').value,followW:$('fW').value,followL:$('fL').value})});render(await r.json(),true);mark(true);loadTowers();toast('Tower saved');}catch(e){mark(false);toast('Could not save');}}
fetch('/api/config').then(r=>r.json()).then(c=>{render(c);poll();loadTowers();setInterval(()=>loadTowers(),60000);}).catch(()=>toast('Tower not reachable'));
</script></body></html>)ORCHID";
