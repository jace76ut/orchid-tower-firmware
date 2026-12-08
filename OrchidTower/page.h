// OrchidTower web app (served from the board). Edit freely; it is plain HTML/CSS/JS.
#pragma once
const char PAGE[] PROGMEM = R"ORCHID(<!doctype html>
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
.log div{display:flex;gap:10px;padding:6px 0;border-bottom:1px dashed rgba(217,184,106,.15);font-size:13.5px}
.log div b{font-weight:400;color:var(--mute);min-width:96px}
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
</style></head><body>
<svg class="leaves" viewBox="0 0 400 800" preserveAspectRatio="xMidYMid slice"><g fill="none" stroke="#7fbf8f" stroke-width="1.2">
<path d="M-20 700 C 80 600, 120 520, 90 400 C 160 500, 150 620, 60 760"/><path d="M420 120 C 330 180, 300 260, 330 380 C 260 300, 270 190, 360 80"/>
<path d="M430 640 C 340 600, 270 640, 240 760"/><path d="M-30 160 C 40 200, 70 260, 60 330"/></g></svg>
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
  <div class="row" style="margin-top:10px"><button class="primary" onclick="water(10)">Mist 10 s</button><button class="primary" onclick="water(20)">Shower 20 s</button><button onclick="water(40)">Soak 40 s</button><button class="ghost" onclick="api('/api/stop')">Stop</button></div></div>
 <div class="card"><h2>Canopy light <small id="lightSub"></small></h2>
  <div class="glow"><div class="bulb" id="bulb"></div><div style="flex:1"><div class="big" id="lightPct">&ndash;</div><div class="muted" id="lightMode"></div></div></div>
  <label>Hold brightness (returns to schedule after 2 h)</label>
  <input type="range" min="0" max="100" id="ovr" onchange="api('/api/light?v='+this.value)">
  <div class="row" style="margin-top:8px"><button class="ghost" onclick="api('/api/resume')">Back to schedule</button></div></div>
 <div class="card"><h2>Nourish <small id="fertSub"></small></h2>
  <div id="fertText" class="muted"></div>
  <div class="row" style="margin-top:10px"><button class="orchid" id="fedBtn" onclick="fed()">Fed today</button></div></div>
 <div class="card"><h2>Journal</h2><div class="log" id="log"></div></div>
</section>

<!-- ============ WATER ============ -->
<section class="tab" id="t-water">
 <div class="card"><h2>Rain programs</h2>
  <div class="hint">Like a sprinkler timer: pick days of the week or every few days, up to four start times, and how long each shower runs. Programs that overlap simply take turns.</div>
  <div id="wfollow"></div><div id="wprogs"></div>
  <div class="row" style="margin-top:14px" id="wsave"><button class="primary" onclick="saveAll()">Save rain programs</button></div></div>
</section>

<!-- ============ LIGHT ============ -->
<section class="tab" id="t-light">
 <div class="card"><h2>Light programs</h2>
  <div class="hint">Set the canopy's day. "Dawn &amp; dusk" fades the strip up and down over the minutes you choose; "Instant" simply switches. If two programs overlap, the brighter one wins.</div>
  <div id="lfollow"></div><div id="lprogs"></div>
  <div class="row" style="margin-top:14px" id="lsave"><button class="primary" onclick="saveAll()">Save light programs</button></div></div>
</section>

<!-- ============ CARE ============ -->
<section class="tab" id="t-care">
 <div class="card"><h2>Reservoir estimate</h2>
  <div class="hint">The tower recirculates, so most water drips back. The estimate subtracts the share the moss, roots and leca keep each shower, plus daily evaporation. Tap "I refilled it" whenever you top up.</div>
  <div class="row"><div><label>Tank size (mL)</label><input type="number" id="c-tank"></div>
   <div><label>Pump flow (mL/min)</label><input type="number" id="c-flow"></div></div>
  <div class="row"><div><label>Kept per shower (%)</label><input type="number" id="c-kept"></div>
   <div><label>Evaporation (mL/day)</label><input type="number" id="c-evap"></div>
   <div><label>Warn below (%)</label><input type="number" id="c-low"></div></div>
  <div class="row" style="margin-top:10px"><input type="number" id="setMl" placeholder="mL in tank now"><button onclick="setLevel()">Set level</button></div>
  <div class="hint">Below the warning level, scheduled showers pause so the pump never runs dry.</div></div>
 <div class="card"><h2>Pump power</h2>
  <div class="hint">Used for every scheduled shower and the Mist / Shower / Soak buttons. 100% = full 12 V. Lower it on shorter towers for a gentler flow.</div>
  <label>Power <span class="big2" id="ppv">100%</span></label>
  <div class="tick"><input type="range" id="ppp" min="0" max="100" step="5" value="100" oninput="if(+this.value<10)this.value=10;$('ppv').textContent=this.value+'%'">
   <div class="marks"></div><div class="marks maj"></div><div class="nums"><span style="left:0%">0</span><span style="left:20%">20</span><span style="left:40%">40</span><span style="left:60%">60</span><span style="left:80%">80</span><span style="left:100%">100</span></div></div>
  <label>Tower height: reservoir water surface to the top of the cap (inches)</label>
  <input type="number" id="towerH" step="0.5" min="0" style="width:110px" oninput="drawPump(Object.assign({},CFG,{towerH:this.value}))">
  <div class="banner" id="recBox" style="margin-top:10px"></div>
  <div class="row" style="margin-top:10px"><button class="primary" onclick="savePump()">Save pump power</button><button class="ghost" id="useRec" onclick="useRec()">Use recommended</button></div></div>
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
  <div class="hint">Plain on / off, no schedules or fades. The pump test stops by itself after 60 s; the light test holds 10 min, then the schedule takes over again.</div>
  <div class="row" style="margin-top:10px"><b style="width:64px">Pump</b><button class="primary" id="tpOn" onclick="test('pump',1)">ON</button><button id="tpOff" onclick="test('pump',0)">OFF</button><span class="pill" id="tPump">&ndash;</span></div>
  <label>Test power <span class="big2" id="tpv">100%</span></label>
  <div class="tick"><input type="range" id="tpp" min="0" max="100" step="5" value="100" oninput="if(+this.value<10)this.value=10;$('tpv').textContent=this.value+'%'" onchange="testPower()">
   <div class="marks"></div><div class="marks maj"></div><div class="nums"><span style="left:0%">0</span><span style="left:20%">20</span><span style="left:40%">40</span><span style="left:60%">60</span><span style="left:80%">80</span><span style="left:100%">100</span></div></div>
  <div class="hint">Changing the slider while the test runs changes the speed right away. Each run starts with 1 s at full power, then settles.</div>
  <hr><b>Measure how high it lifts</b>
  <div class="hint">Take the hose off the cap and hold it straight up beside a tape measure. Run the pump at a power, then measure from the water surface in the reservoir to the highest point the water climbs. Do it at 30, 40, 50 &hellip; 100%.</div>
  <div class="row" style="margin-top:8px"><span class="muted">At <b id="calp">100%</b> the water rose</span><input type="number" id="calh" step="0.5" min="0" placeholder="inches" style="width:90px"><span class="muted">in</span><button onclick="saveCal()">Save</button></div>
  <table class="cal" id="calTbl"></table>
  <div class="row" style="margin-top:6px"><button class="ghost" onclick="clearCal()">Clear measurements</button></div>
  <div class="row" style="margin-top:10px"><b style="width:64px">Lights</b><button class="primary" id="tlOn" onclick="test('light',1)">ON</button><button id="tlOff" onclick="test('light',0)">OFF</button><span class="pill" id="tLight">&ndash;</span></div>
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
function tab(b){document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('on',x===b));
 document.querySelectorAll('.tab').forEach(s=>s.classList.toggle('on',s.id==='t-'+b.dataset.t));scrollTo(0,0);}
let LASTBTN=null;
document.addEventListener('click',e=>{const b=e.target.closest('button');if(!b||b.closest('nav'))return;
 if(navigator.vibrate)navigator.vibrate(12);LASTBTN=b;b.classList.remove('done','fail');b.classList.add('busy');
 clearTimeout(b._t);b._t=setTimeout(()=>b.classList.remove('busy'),6000);},true);
function mark(ok){const b=LASTBTN;if(!b)return;LASTBTN=null;clearTimeout(b._t);b.classList.remove('busy');b.classList.add(ok?'done':'fail');
 b._t=setTimeout(()=>b.classList.remove('done','fail'),1600);}
async function api(u,body){const quiet=u==='/api/state';try{const r=await fetch(BASE+u,body?{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body}:{});
 const j=await r.json();if(j&&j.tv!==undefined)show(j);if(!quiet)mark(r.ok);return j;}catch(e){if(!quiet){mark(false);toast('Tower not reachable');}}}
function water(s){api('/api/pump?s='+s);toast('Rain for '+s+' s');}
function refill(){api('/api/refill');toast('Reservoir full');}
function setLevel(){const v=$('setMl').value;if(v!=='')api('/api/refill?ml='+v).then(()=>toast('Level set'));}
function fed(){api('/api/fed');toast('Noted in the journal');}
function test(d,on){const q=d==='pump'?'&p='+Math.max(10,+$('tpp').value):'';api('/api/test?dev='+d+'&on='+on+q);
 toast((d==='pump'?'Pump ':'Lights ')+(on?'ON':'OFF')+(d==='pump'&&on?' at '+Math.max(10,+$('tpp').value)+'%':''));}
function testPower(){$('calp').textContent=Math.max(10,+$('tpp').value)+'%';if(ST&&ST.pump&&ST.why==='Test')api('/api/test?dev=pump&on=1&p='+Math.max(10,+$('tpp').value));}
async function postJ(u,o){const r=await fetch(BASE+u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(o)});return r.json();}
async function saveCal(){const h=$('calh').value;if(h==='')return toast('Type how many inches it rose');
 try{render(await postJ('/api/calib',{p:Math.max(10,+$('tpp').value),h}));mark(true);$('calh').value='';toast('Saved');}catch(e){mark(false);}}
async function clearCal(){try{render(await postJ('/api/calib',{clear:1}));mark(true);}catch(e){mark(false);}}
async function savePump(){try{render(await postJ('/api/pumpcfg',{pumpPct:$('ppp').value,towerH:$('towerH').value||0}));mark(true);toast('Pump power saved');}catch(e){mark(false);}}
function recommend(c){const H=+($('towerH').value||c.towerH||0),pts=(c.cal||[]).slice().sort((a,b)=>a[0]-b[0]);
 if(!pts.length)return {txt:'Measure the lift at a few powers on the Setup tab (Test the wiring) and the recommended power appears here.'};
 if(!H)return {txt:'Enter the tower height above to get a recommendation.'};
 const need=H*1.15;                                  // 15% extra so water still flows briskly out of the cap
 for(let i=0;i<pts.length;i++){if(pts[i][1]>=need){let p=pts[i][0];
   if(i>0&&pts[i-1][1]<need){const [p0,h0]=pts[i-1],[p1,h1]=pts[i];p=p0+(need-h0)*(p1-p0)/(h1-h0);}
   p=Math.min(100,Math.ceil(p/5)*5);return {p,txt:'Recommended for '+H+' in: <b>'+p+'%</b> (lifts about '+need.toFixed(1)+' in, 15% above the cap).'};}}
 const top=pts[pts.length-1];return {p:100,txt:'None of the measured powers lifts '+need.toFixed(1)+' in (best: '+top[1]+' in at '+top[0]+'%). Use 100%.'};}
function useRec(){const r=recommend(CFG);if(r.p){$('ppp').value=r.p;$('ppv').textContent=r.p+'%';savePump();}else toast('No recommendation yet');}
function drawPump(c){$('ppp').value=c.pumpPct||100;$('ppv').textContent=(c.pumpPct||100)+'%';if(document.activeElement!==$('towerH'))$('towerH').value=c.towerH||'';
 const pts=(c.cal||[]);$('calTbl').innerHTML=pts.length?'<tr><th>Power</th><th>Water rose</th></tr>'+pts.map(q=>'<tr><td>'+q[0]+'%</td><td>'+q[1]+' in</td></tr>').join(''):'';
 const r=recommend(c);$('recBox').innerHTML=r.txt;$('useRec').style.display=r.p?'':'none';}
async function fwCheck(){try{const c=await (await fetch(BASE+'/api/fwcheck')).json();render(c);mark(true);}catch(e){mark(false);toast('Tower not reachable');}}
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

function show(s){ST=s;
 $('clock').textContent=(TOWERS.length>1&&s.name?s.name+' \u00b7 ':'')+(s.tv?s.clock:'clock not set - Setup tab');
 const pct=Math.max(0,Math.min(100,s.pct));$('wfill').style.height=pct+'%';
 $('tankPct').textContent=Math.round(pct)+'%';$('tankMl').textContent=s.ml+' mL in the reservoir';
 $('tankDays').textContent=s.daysLeft>=999?'':'about '+(s.daysLeft<2?s.daysLeft.toFixed(1):Math.round(s.daysLeft))+' days of rain left';
 $('tankSub').textContent=s.lastRefill?'refilled '+ago(s.lastRefill):'';
 $('pumpSub').innerHTML=s.pump?'<span class="pill ok">raining &middot; '+s.left+' s</span>':'';
 $('nextWater').textContent=s.pump?('Now: '+s.why):(s.next?'Next: '+s.nextName+', '+fmtWhen(s.next)+' for '+s.nextDur+' s':(s.tv?'No rain scheduled':'Waiting for the clock'));
 const lv=s.light;$('lightPct').textContent=Math.round(lv)+'%';
 $('bulb').style.background='radial-gradient(circle at 40% 35%,rgba(255,244,214,'+(0.15+lv/110)+'),rgba(217,184,106,'+(lv/160)+') 60%,transparent 75%)';
 $('bulb').style.boxShadow='0 0 '+(lv*0.6)+'px rgba(243,223,168,'+(lv/140)+')';
 $('lightMode').textContent=s.ovr>=0?'Held by hand at '+s.ovr+'%':'Following the schedule';
 if(document.activeElement!==$('ovr'))$('ovr').value=s.ovr>=0?s.ovr:Math.round(s.sched);
 // feeding
 let ft='';const due=CFG&&CFG.fertEn&&s.fertIn<=0;
 if(!CFG||!CFG.fertEn)ft='Reminders are off (Care tab).';
 else if(!s.lastFed)ft='Tap below the first time you feed, and the rhythm begins.';
 else ft=(s.flushNext?'Next: a fresh-water flush':'Next: feeding')+(due?' &mdash; due now':' in '+Math.ceil(s.fertIn/86400)+' days')+'. Last: '+ago(s.lastFed)+'.';
 $('fertText').innerHTML=ft;$('fedBtn').textContent=s.flushNext?'Flushed today':'Fed today';
 $('fertSub').innerHTML=due?'<span class="pill warn">due</span>':'';
 // banners
 let b='';if(CFG&&s.pct<CFG.low)b+='<div class="banner">The reservoir is low &mdash; scheduled rain is paused until you refill.</div>';
 if(due&&s.lastFed)b+='<div class="banner">'+(s.flushNext?'Time for a fresh-water flush: empty the reservoir, refill with plain water.':'Feeding day: a quarter-strength orchid fertilizer in the reservoir.')+'</div>';
 if(s.fwBusy)b+='<div class="banner">Installing a firmware update &mdash; the tower restarts in about a minute.</div>';
 else if(s.fwAvail)b+='<div class="banner">Firmware '+esc(s.fwLatest)+' is available. <button onclick="fwUpdate()">Update now</button></div>';
 if(!s.tv)b+='<div class="banner">The tower doesn\'t know the time yet. <button onclick="syncTime()">Use this phone\'s clock</button></div>';
 $('banners').innerHTML=b;
 $('tPump').textContent='board sending: '+(s.pump?'ON '+s.pumpPctNow+'% ('+s.left+' s left)':'OFF');$('tPump').className='pill'+(s.pump?' ok':'');
 $('tLight').textContent='board sending: '+(s.light>0.5?'ON '+Math.round(s.light)+'%':'OFF');$('tLight').className='pill'+(s.light>0.5?' ok':'');
 $('tpOn').classList.toggle('lit',!!s.pump);$('tpOff').classList.toggle('lit',!s.pump);
 $('tlOn').classList.toggle('lit',s.light>0.5);$('tlOff').classList.toggle('lit',s.light<=0.5);
 $('wifiSub').innerHTML=s.sta?'<span class="pill ok">'+s.ip+'</span>':'<span class="pill">own network only</span>';
 $('log').innerHTML=s.log.length?s.log.map(e=>'<div><b>'+(e[0]>1700000000?ago(e[0]):'&ndash;')+'</b><span>'+esc(e[1])+'</span></div>').join(''):'<div class="muted">Nothing yet.</div>';
}
function refresh(){return api('/api/state');}
async function poll(){await refresh();setTimeout(poll,ST&&ST.pump?1000:3000);}

// ---------- program editors
function waterEditor(p,i){
 const d=el('<div class="prog"><div class="row"><label class="switch"><input type="checkbox" '+(p.en?'checked':'')+'><i></i></label>'+
  '<input class="nm" value="'+esc(p.name)+'" style="flex:1;font-family:Georgia,serif;font-size:17px;color:var(--gold2)"></div>'+
  '<label>Repeat</label><div class="seg"><button data-m="0">Days of the week</button><button data-m="1">Every few days</button></div>'+
  '<div class="dwrap" style="margin-top:8px"></div><div class="iwrap row" style="margin-top:8px"><span class="muted">every</span><select class="iv"></select><span class="muted">days, counting from the day you save</span></div>'+
  '<label>Start times</label><div class="times"></div>'+
  '<label>Run for</label><div class="row"><input type="number" class="dur" min="1" max="300" value="'+p.dur+'"><span class="muted">seconds</span><span class="muted est"></span></div></div>');
 const chips=dayChips(p.days,()=>{});d.querySelector('.dwrap').appendChild(chips);
 const iv=d.querySelector('.iv');for(let k=1;k<=14;k++)iv.add(new Option(k,k));iv.value=p.iv||2;
 const times=d.querySelector('.times');p.st.forEach(t=>{times.appendChild(el('<input type="time" value="'+t+'">'));});
 let mode=p.mode;const segs=d.querySelectorAll('.seg button');
 const setMode=m=>{mode=m;segs.forEach(b=>b.classList.toggle('on',+b.dataset.m===m));d.querySelector('.dwrap').style.display=m?'none':'';d.querySelector('.iwrap').style.display=m?'':'none';};
 segs.forEach(b=>b.onclick=()=>setMode(+b.dataset.m));setMode(mode);
 const est=()=>{const ml=Math.round(CFG.flow*(+d.querySelector('.dur').value||0)/60);d.querySelector('.est').textContent='~'+ml+' mL pumped (most drips back)';};
 d.querySelector('.dur').oninput=est;est();
 d.collect=()=>{const q='w'+i;const o={};o[q+'en']=d.querySelector('.switch input').checked?1:0;o[q+'name']=d.querySelector('.nm').value;
  o[q+'mode']=mode;o[q+'days']=chips.mask();o[q+'iv']=iv.value;o[q+'dur']=d.querySelector('.dur').value;
  [...times.children].forEach((t,k)=>o[q+'s'+k]=t.value);return o;};
 return d;}
function lightEditor(p,i){
 const d=el('<div class="prog"><div class="row"><label class="switch"><input type="checkbox" '+(p.en?'checked':'')+'><i></i></label>'+
  '<input class="nm" value="'+esc(p.name)+'" style="flex:1;font-family:Georgia,serif;font-size:17px;color:var(--gold2)"></div>'+
  '<label>Days</label><div class="dwrap"></div>'+
  '<div class="row"><div><label>Lights on</label><input type="time" class="on" value="'+p.on+'"></div><div><label>Lights off</label><input type="time" class="off" value="'+p.off+'"></div></div>'+
  '<label>Brightness <span class="lv">'+p.lvl+'%</span></label><input type="range" class="lvl" min="5" max="100" value="'+p.lvl+'">'+
  '<label>Transition</label><div class="seg"><button data-r="0">Instant on / off</button><button data-r="1">Dawn &amp; dusk fade</button></div>'+
  '<div class="rwrap row" style="margin-top:8px"><span class="muted">fade over</span><select class="ramp"></select><span class="muted">minutes</span></div></div>');
 const chips=dayChips(p.days,()=>{});d.querySelector('.dwrap').appendChild(chips);
 const rs=d.querySelector('.ramp');[5,10,15,20,30,45,60,90,120].forEach(v=>rs.add(new Option(v,v)));rs.value=p.ramp||30;
 d.querySelector('.lvl').oninput=e=>d.querySelector('.lv').textContent=e.target.value+'%';
 let fade=p.ramp>0;const segs=d.querySelectorAll('.seg button');
 const setF=f=>{fade=f;segs.forEach(b=>b.classList.toggle('on',!!+b.dataset.r===f));d.querySelector('.rwrap').style.display=f?'':'none';};
 segs.forEach(b=>b.onclick=()=>setF(!!+b.dataset.r));setF(fade);
 d.collect=()=>{const q='l'+i;const o={};o[q+'en']=d.querySelector('.switch input').checked?1:0;o[q+'name']=d.querySelector('.nm').value;
  o[q+'days']=chips.mask();o[q+'on']=d.querySelector('.on').value;o[q+'off']=d.querySelector('.off').value;
  o[q+'lvl']=d.querySelector('.lvl').value;o[q+'ramp']=fade?rs.value:0;return o;};
 return d;}

let WED=[],LED=[];
function render(c){CFG=c;
 const w=$('wprogs');w.innerHTML='';WED=c.w.map((p,i)=>{const e=waterEditor(p,i);w.appendChild(e);return e;});
 const l=$('lprogs');l.innerHTML='';LED=c.l.map((p,i)=>{const e=lightEditor(p,i);l.appendChild(e);return e;});
 ['tank','flow','kept','evap','low','fertDays','flush'].forEach(k=>$('c-'+k).value=c[k]);
 $('c-fertEn').checked=!!c.fertEn;$('c-tz').value=c.tz;$('ssid').value=c.ssid||'';window._ssid0=c.ssid||'';$('pass').value='';$('pass').placeholder=c.passSaved?'saved - leave blank to keep':'';
 drawPump(c);$('fwv').textContent=c.fw?'version '+c.fw:'';$('apn').textContent=c.ap||'';
 $('fwStatus').textContent=c.fwMsg||'New versions are published automatically; the tower checks once a day.';$('fwGo').style.display=c.fwAvail?'':'none';
 if(c.fwAvail)$('fwGo').textContent='Update to '+c.fwLatest;$('tname').value=c.name||'';$('staMsg').innerHTML=c.staMsg?('<b>Status:</b> '+esc(c.staMsg)):'';fillFollow();$('syncSt').textContent=c.sync?('Sync: '+c.sync):'';
 $('addr').innerHTML='On home Wi-Fi: <b>http://'+esc(c.host)+'.local</b> &middot; own network: <b>'+esc(c.ap)+'</b> &rarr; 192.168.4.1';
 const fw=!!c.followW,fl=!!c.followL;
 $('wprogs').classList.toggle('follow',fw);$('wsave').style.display=fw?'none':'';
 $('wfollow').innerHTML=fw?'<div class="banner">This tower follows <b>'+esc(hostName(c.followW))+'</b>\'s rain schedule. Edit it on that tower, or choose "Its own schedule" on the Setup tab.</div>':'';
 $('lprogs').classList.toggle('follow',fl);$('lsave').style.display=fl?'none':'';
 $('lfollow').innerHTML=fl?'<div class="banner">This tower follows <b>'+esc(hostName(c.followL))+'</b>\'s light schedule. Edit it on that tower, or choose "Its own schedule" on the Setup tab.</div>':'';
 document.title=(c.name||'Orchid')+' - Orchid Tower';}
async function saveAll(){const o={};WED.forEach(e=>Object.assign(o,e.collect()));LED.forEach(e=>Object.assign(o,e.collect()));
 ['tank','flow','kept','evap','low','fertDays','flush'].forEach(k=>o[k]=$('c-'+k).value);o.fertEn=$('c-fertEn').checked?1:0;o.tz=$('c-tz').value;
 try{const r=await fetch(BASE+'/api/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(o)});
  render(await r.json());mark(true);toast('Saved');refresh();}catch(e){mark(false);toast('Could not save');}}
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
async function openTower(base){BASE=base;drawTowers();try{render(await (await fetch(BASE+'/api/config')).json());refresh();toast('Opened '+(CFG.name||'tower'));}catch(e){toast('That tower is not answering');}}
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
 body:new URLSearchParams({name:$('tname').value,followW:$('fW').value,followL:$('fL').value})});render(await r.json());mark(true);loadTowers();toast('Tower saved');}catch(e){mark(false);toast('Could not save');}}
fetch('/api/config').then(r=>r.json()).then(c=>{render(c);poll();loadTowers();setInterval(()=>loadTowers(),60000);}).catch(()=>toast('Tower not reachable'));
</script></body></html>)ORCHID";
