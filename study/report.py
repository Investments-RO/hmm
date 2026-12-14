from __future__ import annotations

import math
import json
from pathlib import Path


def _safe(value):
    if isinstance(value, dict):
        return {key: _safe(item) for key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return [_safe(item) for item in value]
    if isinstance(value, float) and not math.isfinite(value):
        return None
    return value


def render(data: dict, path: Path) -> None:
    encoded = json.dumps(_safe(data), ensure_ascii=False, allow_nan=False, separators=(",", ":"))
    path.write_text(_PAGE.replace("__RESULTS__", encoded.replace("<", "\\u003c")), encoding="utf-8")


def render_etf(data: dict, path: Path) -> None:
    encoded = json.dumps(_safe(data), ensure_ascii=False, allow_nan=False, separators=(",", ":"))
    path.write_text(_ETF_PAGE.replace("__RESULTS__", encoded.replace("<", "\\u003c")), encoding="utf-8")


_PAGE_HEAD = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; base-uri 'none'">"""


_REPORT_STYLE = r"""<style>
:root{color-scheme:light;--text:#172d32;--muted:#526569;--line:#d5deda;--green:#006654;--rust:#9c4113;--blue:#164b82;--mono:Consolas,ui-monospace,monospace}
*{box-sizing:border-box}
body{margin:0;color:var(--text);background:#fafbf8;font:15px/1.53 "Segoe UI",system-ui,sans-serif;font-variant-numeric:tabular-nums}
main{width:min(1470px,94%);margin:0 auto 60px}
header{border-top:5px solid var(--text);padding:20px 0}
h1,h2,h3,p,dl,dd,ul{margin:0}
h1,h2{font:400 clamp(38px,4.7vw,68px)/1.1 Georgia,serif;letter-spacing:-.04em}
h1{margin-top:20px}
h2{font-size:clamp(28px,3vw,40px)}
h3{font-size:17px}
p{max-width:95ch}
a{color:var(--green);text-underline-offset:3px}
button,input,select{font:inherit;color:inherit}
button,summary,select{cursor:pointer}
button{border:0;background:none;padding:0;text-align:inherit;font-weight:600}
button:hover,a:hover,summary:hover{color:var(--rust)}
:focus-visible{outline:3px solid #bc6119;outline-offset:3px}
.line{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:12px}
.kicker{font:600 12px/1.4 var(--mono);letter-spacing:.1em;text-transform:uppercase}
.muted,dt,small{color:var(--muted)}
.verdict{background:#e8f2ed;border-left:4px solid var(--green);padding:18px 22px}
.verdict p{font-size:17px;max-width:110ch;margin-top:8px;overflow-wrap:anywhere}
.kpis{display:grid;grid-template-columns:repeat(4,1fr);margin:18px 0 25px;border-bottom:1px solid var(--line);padding-bottom:18px}
.kpis div{padding:3px 14px;border-left:1px solid var(--line)}
.kpis div:first-child{padding-left:0;border-left:none}
.kpis dt{font-size:14px}
.kpis dd{font:normal 36px/1.15 Georgia,serif;margin-top:5px}
details{margin:13px 0}
summary{font-size:15px;font-weight:650;color:var(--green);padding:4px 0}
.notes{line-height:1.55;padding:10px 0 5px 20px}
.notes li{margin-bottom:6px;max-width:115ch;overflow-wrap:anywhere}
section{margin-top:30px}
form{display:grid;grid-template-columns:1.5fr 1.15fr 1fr 1.25fr 1fr 1fr;gap:12px;margin:17px 0 12px}
label{min-width:0;font-size:13px;font-weight:650}
input,select{display:block;width:100%;height:43px;background:white;border:1px solid #b1c0bc;border-radius:4px;padding:0 10px;text-overflow:ellipsis;font-size:15px;font-weight:400;margin-top:4px}
select:disabled{background:#edf1ef;color:var(--muted);cursor:default}
#clear{font-size:14px;text-decoration:underline;text-underline-offset:3px;color:var(--green)}
.hint{font-size:14px;color:var(--muted);margin:8px 0}
#count{font-size:14px}
.graphs{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(345px,100%),1fr));gap:16px;margin-top:12px}
figure{margin:0;min-width:0;border:1px solid var(--line);padding:12px 14px 6px;background:white;border-radius:4px}
figcaption{font-size:14px;font-weight:600}
svg{display:block;width:100%;max-height:300px;overflow:visible}
svg text{font:12px var(--mono);fill:var(--muted)}
svg circle{stroke:white;stroke-width:.7;opacity:.78;cursor:pointer}
svg circle:hover,svg circle:focus{opacity:1;stroke:#172d32;stroke-width:2}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;background:currentColor;margin:0 5px 0 10px}
.pos{color:var(--green)}.neg{color:var(--rust)}.ref{color:var(--blue)}
.legend{display:flex;flex-wrap:wrap;align-items:center;gap:3px;font-size:13px}
#chartLabel{display:block;min-height:24px;color:var(--muted);font-size:14px;margin:5px 0}
.scroll{overflow:auto;max-height:74vh;border-bottom:1px solid var(--line);scrollbar-color:#9aafa8 transparent}
table{width:100%;border-spacing:0;border-collapse:separate;text-align:right;font-size:14px}
th,td{padding:11px 12px;white-space:nowrap;vertical-align:middle;border-bottom:1px solid var(--line)}
th{position:sticky;top:0;background:#e6ede8;font-size:13px;z-index:2}
th button{min-height:25px}
th button::after{content:" ↕";opacity:.5}
th[aria-sort=ascending] button::after{content:" ↑";opacity:1}
th[aria-sort=descending] button::after{content:" ↓";opacity:1}
th[aria-sort]{color:var(--green)}
td{background:#fff}
tbody tr:hover td,tr.selected td{background:#eff6f1}
.left,.method{text-align:left}
.method{position:sticky;left:0;z-index:1;min-width:224px;width:25%;max-width:350px;white-space:normal;overflow-wrap:anywhere;border-right:1px solid var(--line)}
th.method{z-index:3}
.method button{display:block}
.method button::before{content:"+ ";font:600 14px var(--mono);color:var(--green)}
.method button[aria-expanded=true]::before{content:"− "}
small{font-size:12px;display:block}
.rate{display:inline-block;min-width:93px;background:linear-gradient(to right,#e3f0e9 var(--w),transparent var(--w));padding:2px 6px;font-weight:650}
.status{font-size:13px;font-weight:650}
.more td{padding:0!important;text-align:left;white-space:normal}
.detail{width:min(89vw,1280px);padding:18px 18px 24px;position:sticky;left:0;line-height:1.55}
.detail p{margin:5px 0;max-width:105ch}
.detail h3{margin-top:13px;font-size:15px}
.detail dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:10px 18px;margin:9px 0}
.detail dt{font-size:13px;overflow-wrap:anywhere}
.detail dd{font-size:16px;font-weight:600}
.empty{padding:24px 12px;text-align:center;color:var(--muted)}
footer{margin-top:32px;padding:20px 0;border-top:1px solid var(--line);font-size:14px;color:var(--muted)}
[hidden]{display:none!important}
@media(max-width:1050px){form{grid-template-columns:repeat(3,1fr)}.kpis dd{font-size:31px}}
@media(max-width:700px){form,.kpis{grid-template-columns:repeat(2,1fr);gap:12px}.kpis div{padding:0;border:none}.kpis dd{font-size:28px}.kicker{font-size:10px}.verdict p{font-size:15px}.verdict{padding:13px}input,select{font-size:16px}th,td{padding:9px 8px}.method{min-width:148px;max-width:156px}table{font-size:13px}.detail{padding-inline:10px}.detail dl{grid-template-columns:1fr 1fr}}
@media print{form,#clear,.legend,footer,.graphs,#chartLabel{display:none}.scroll{max-height:none;overflow:visible}table{font-size:8px}td,th{padding:3px;white-space:normal;position:static}.method{min-width:90px}tr{break-inside:avoid}main{width:100%}}"""


_DATA_SCRIPT = r"""<script type="application/json" id="data">__RESULTS__</script>
<script>
'use strict';
const $=id=>document.getElementById(id);
const data=JSON.parse($('data').textContent);"""


_FORMAT = r"""const txt=v=>String(v??'').replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;').replaceAll("'","&#39;");
const numeric=v=>typeof v==='number'&&Number.isFinite(v);
const fmt=(n,d=0)=>numeric(n)?n.toLocaleString('en-US',{minimumFractionDigits:d,maximumFractionDigits:d}):'·';
const rate=n=>numeric(n)?n.toLocaleString('en-US',{maximumSignificantDigits:3}):'·';
const plus=v=>numeric(v)?(v>0?'+':'')+fmt(v,2)+'%':'·';
const pct=v=>numeric(v)?fmt(100*v,1)+'%':'·';
const ns=v=>!numeric(v)?'·':v>=1e9?fmt(v/1e9,2)+' s':v>=1e6?fmt(v/1e6,2)+' ms':v>=1e3?fmt(v/1e3,2)+' µs':fmt(v)+' ns';
const mb=v=>numeric(v)?fmt(v/1024,2)+' MiB':'·';
const date=t=>numeric(t)?new Date(t*1000).toISOString().slice(0,10):'·';
const clean=v=>String(v??'').normalize('NFKD').toLowerCase().replace(/\p{M}/gu,'').replace(/[^\p{N}\p{L}]+/gu,' ').trim();
const map={return_1:'Return · 1',return_5:'Return · 5',return_20:'Return · 20',risk_1:'Volatility · 1',risk_5:'Volatility · 5',risk_20:'Volatility · 20',u:'Single series',m:'Three synchronized series',e:'Time between price changes',state:'Regimes',change:'Changes','5m':'5 minutes','60m':'1 hour','1d':'1 day'};
const name=key=>map[key]||key;"""


_SCORE_FIELDS = r"""const gain=v=>'<span class="'+(v>0?'pos':v<0?'neg':'')+'">'+plus(v)+'</span>';
const pair=(label,value)=>'<div><dt>'+txt(label)+'</dt><dd>'+value+'</dd></div>';"""


_SCORE_GRID = r"""function scores(label,m,format=gain){
 const items=Object.entries(m||{});
 if(!items.length)return '';
 return '<h3>'+txt(label)+'</h3><dl>'+items.map(([s,v])=>pair(name(s),format(v))).join('')+'</dl>';
}"""


_SORT_TABLE = r"""const compare=(a,b,d)=>{
 const missing=x=>x==null||x==='';
 if(missing(a)||missing(b))return Number(missing(a))-Number(missing(b));
 return d*(numeric(a)&&numeric(b)?a-b:String(a).localeCompare(String(b),'en-US',{numeric:true}));
};
function header(target,columns,sort,redraw){
 $(target).innerHTML='<tr>'+columns.map(([key,title,read,display,cls])=>'<th scope="col" class="'+(cls||'')+'" '+(sort[0]===key?'aria-sort="'+(sort[1]>0?'ascending':'descending')+'"':'')+'><button type="button" data-key="'+key+'">'+txt(title)+'</button></th>').join('')+'</tr>';
 for(const b of $(target).querySelectorAll('button'))b.onclick=()=>{
  const key=b.dataset.key;
  sort[1]=sort[0]===key?-sort[1]:(['id','name','status','track','late','p99','alarm','delay','peak','symbol','group','freq','first','last'].includes(key)?1:-1);
  sort[0]=key;redraw();$(target).querySelector('[data-key="'+key+'"]').focus({preventScroll:true});
 };
}"""


_END_TABLE = r"""$('results').onclick=e=>{
 const b=e.target.closest('button[data-i]');
 if(!b)return;
 const i=Number(b.dataset.i),before=b.getBoundingClientRect().top;
 opened=opened===i?null:i;
 draw();
 const button=$('method'+i);
 $('tablebox').scrollTop+=button.getBoundingClientRect().top-before;
 button.focus({preventScroll:true});
};
draw();
</script>
</body></html>"""


_PAGE = _PAGE_HEAD + r"""
<title>Market regimes · Results and speed</title>
""" + _REPORT_STYLE + r"""
</style>
</head>
<body>
<main id="start">
<header>
<div class="line kicker"><span>Time series · Independent evaluation</span><span id="dates"></span></div>
<h1>Market regimes</h1>
<p class="hint">Compare identification quality, eligibility and processing speed on the same data within each track.</p>
</header>
<div class="verdict"><h3>Key findings</h3><div id="verdict"></div></div>
<dl class="kpis" id="kpis"></dl>
<details><summary>How to read the results and their limitations</summary>
<ul class="notes">
<li>The three tracks use a single series, three synchronized instruments and the time between price changes. Compare methods directly only when they use the same inputs and perform the same task.</li>
<li>Regime models must distinguish a return to a familiar state from the onset of a new one. Change detectors are scored on their alarms. F1 combines precision and recall. Higher values are better for both F1 and the adjusted Rand index (ARI).</li>
<li>The continuous ranked probability score (CRPS) measures the error in a forecast distribution. We report the percentage reduction in that error relative to the baseline. Positive values indicate lower forecast error. The score does not measure investment returns. A dot (·) marks a missing or uncomputed value.</li>
<li>Each method’s details describe the implementation used here. Adaptations can limit memory, replace retrospective estimation with filtering or change the model structure. Results apply to the version evaluated. The “Adaptation” label flags explicit simplifications. Other versions may also reflect implementation choices.</li>
<li>Throughput is measured in observations per second. P99 is the time within which 99% of measured observations were processed. Speed can help distinguish methods with comparable results. A higher table rank alone does not establish statistical superiority.</li>
</ul>
</details>
<div id="notes"></div>
<section>
<div class="line"><h2>Results by method</h2><button id="clear" type="button">Clear filters</button></div>
<form id="filters" role="search">
<label>Method<input type="search" id="q" placeholder="Name, ID or implementation" autocomplete="off"></label>
<label>Track<select id="track"><option value="">All tracks</option><option value="u">Single series</option><option value="m">Three synchronized series</option><option value="e">Time between price changes</option></select></label>
<label>Method type<select id="task"><option value="">Both</option><option value="state">Regimes</option><option value="change">Changes</option></select></label>
<label>Stage<select id="stage"><optgroup label="Main evaluation"><option value="">All results</option><option value="eligible">Eligible</option><option value="excluded">Ineligible</option><option value="scored">With CRPS scores</option><option value="missing">Without CRPS scores</option><option value="control">Baselines</option></optgroup><optgroup label="Detection"><option value="detection">All detection results</option><option value="alarms">Eligible for alarm detection</option></optgroup></select></label>
<label>Instrument<select id="asset"><option value="">All</option></select></label>
<label>Frequency<select id="freq"><option value="">All</option><option value="5m">5 minutes</option><option value="60m">1 hour</option><option value="1d">1 day</option></select></label>
</form>
<div class="line"><output id="count" aria-live="polite"></output><div class="legend"><span class="dot pos"></span>Eligible<span class="dot neg"></span>Ineligible<span class="dot ref"></span>Baseline</div></div>
<p class="hint" id="scope"></p>
<div id="graphs" class="graphs"></div>
<output id="chartLabel"></output>
<p class="hint">Select a column heading to sort. Select a method name to see its implementation, eligibility criteria and detailed measurements.</p>
<div class="scroll" id="tablebox" tabindex="0" aria-label="Filtered results">
<table aria-label="Results by method"><thead id="head"></thead><tbody id="results"></tbody></table>
<p class="empty" id="empty" hidden>No methods match these filters.</p>
</div>
</section>
<section>
<h2>Data coverage</h2>
<p id="coverageCount" class="hint"></p>
<div class="scroll" tabindex="0" aria-label="Available series">
<table aria-label="Series coverage"><thead id="historyHead"></thead><tbody id="history"></tbody></table>
</div>
</section>
<footer class="line"><span>Independent evaluation · Data and measurements included in this report</span><a href="#start">Back to top ↑</a></footer>
</main>
""" + _DATA_SCRIPT + r"""
const rows=data.rows||[],coverage=data.coverage||[];
const alarmRows=rows.map(({id,name,task,track,control,adapted,variant,url,seeds,alarm})=>({id,name,task,track,control,adapted,variant,url,seeds,...alarm}));
""" + _FORMAT + r"""
const list=v=>Array.isArray(v)?v:v?[v]:[];
const color=r=>r.control?'ref':r.eligible?'pos':'neg';
const status=r=>r.control?'Baseline':r.eligible?'Eligible':'Ineligible';
const version=r=>r.control?'Baseline':r.adapted||/\b(adapt\w*|approxim\w*|reduc\w*|simplifi\w*|truncat\w*|compact\w*)\b/.test(clean(r.variant))?'Adaptation':'Evaluated version';
""" + _SCORE_FIELDS + r"""
const options=[...new Set([...coverage.map(r=>r.symbol),...rows.flatMap(r=>[...Object.keys(r.by_asset||{}),...Object.keys(r.by_cell||{}),...Object.keys(r.by_activity||{})])].filter(Boolean))].sort();
for(const symbol of options)$('asset').add(new Option(symbol,symbol));
const starts=coverage.map(r=>r.first).filter(numeric),ends=coverage.map(r=>r.last).filter(numeric);
if(starts.length&&ends.length)$('dates').textContent=date(Math.min(...starts))+' / '+date(Math.max(...ends))+' UTC';
$('verdict').innerHTML=(list(data.verdict).length?list(data.verdict):['The comparison has not established a statistically conclusive result.']).map(s=>'<p>'+txt(s)+'</p>').join('');
const methods=rows.filter(r=>!r.control);
const unique=rs=>new Set(rs.map(r=>r.id)).size;
$('kpis').innerHTML=pair('Methods evaluated',fmt(unique(methods)))+pair('Eligible in the main evaluation',fmt(unique(methods.filter(r=>r.eligible))))+pair('Methods with CRPS scores',fmt(unique(methods.filter(r=>numeric(r.score)))))+pair('Instruments covered',fmt(options.length));
if(list(data.notes).length)$('notes').innerHTML='<details><summary>Run conditions and notes</summary><ul class="notes">'+list(data.notes).map(s=>'<li>'+txt(s)+'</li>').join('')+'</ul></details>';
const lookup=rows.map(r=>clean([r.id,r.name,r.variant].join(' ')));
let order=['id',1],historyOrder=['symbol',1],opened=null;
""" + _SCORE_GRID + r"""
function detail(r,main,selection,activity){
 const s=r.speed||{},m=r.metrics||{},detection=r!==main,regimes=!detection&&r.task==='state';
 const source=/^https?:\/\//i.test(r.url||'')?'<a target="_blank" rel="noopener noreferrer" href="'+txt(r.url)+'">Reference paper ↗</a>':'';
 let body='<div class="detail"><div class="line"><strong>'+txt(r.name)+'</strong>'+source+'</div>';
 body+='<p><b>Implementation and adaptations</b> · '+txt(r.variant||'Description unavailable')+'</p>';
 body+='<p class="'+color(r)+'"><b>'+status(r)+'</b> '+list(r.reasons).map(txt).join(' · ')+'</p>';
 const alarm=main.alarm;
 body+='<p><b>'+(detection?'Detection':'Main evaluation')+'</b> · Configuration '+txt(r.cfg)+' · Seeds '+fmt(r.seeds)+'</p>';
 body+='<p class="muted">'+(detection?'Main configuration '+txt(main.cfg):'Detection configuration '+txt(alarm.cfg)+(r.control?'':' · '+(alarm.eligible?'Eligible for alarm detection':'Ineligible for alarm detection')))+'. '+(r.task==='state'?'In the detection track, every regime change counts as an alarm. ':'')+'Results and speed reflect the selected stage.</p>';
 body+='<h3>Runtime</h3><dl>'+pair('Observations per second',rate(s.obs_s))+pair('Median',ns(s.median_ns))+pair('99th percentile',ns(s.p99_ns))+pair('Warm-up',ns(s.warmup_ns))+pair('Peak memory',mb(s.peak_kb))+pair('Additional memory',mb(s.delta_kb))+pair('Runtime for 10× the data',numeric(s.scale10)?fmt(s.scale10,2)+'×':'·');
 if(!detection)body+=pair('Replay · obs/s',rate(r.history_obs_s))+pair('Historical replay time',numeric(r.replay_s)?ns(r.replay_s*1e9):'·')+pair('Observations across all runs',fmt(r.observations));
 body+='</dl><h3>Detection quality</h3><dl>'+pair('F1',pct(m.f1))+pair('Precision',pct(m.precision))+pair('Recall',pct(m.recall))+pair('Coverage',pct(m.coverage))+pair('False alarms / 1,000',rate(m.false_rate))+pair('Median delay',fmt(m.delay,1))+pair('P95 delay',fmt(m.delay95,1));
 if(regimes)body+=pair('Recurrence F1',pct(m.recurrence))+pair('Novelty F1',pct(m.novelty))+pair('ARI',fmt(m.ari,3));
 body+='</dl>';
 if(activity){
  body+='<h3>Activity · '+txt(selection[1])+'</h3><dl>'+pair('Observations per run',fmt(activity.n))+pair('Seeds',fmt(activity.seeds))+pair(regimes?'Total changes':'Total alarms',fmt(activity.transitions))+pair('Signals / 1,000',rate(activity.alarms_1000))+pair('Median step (min)',fmt(activity.median_step_min,1))+pair('5-step median (min)',fmt(activity.median_5_min,1))+pair('20-step median (min)',fmt(activity.median_20_min,1))+pair('20-step P95 (min)',fmt(activity.p95_20_min,1))+'</dl>';
  body+='<p class="muted">Signal counts exclude the first 64 observations of each run. Median durations use the full series.</p>';
 }
 body+=scores(regimes?'Regime statistics':'Alarm statistics',r.label_stats,v=>numeric(v)?v.toLocaleString('en-US',{maximumFractionDigits:3}):'·');
 if(regimes){
  if(r.window_scores)body+='<h3>Tuning on known instruments</h3><dl>'+r.window_scores.map((v,j)=>pair('Window '+(j+1),gain(v))).join('')+pair('Average',gain(r.validation_score))+'</dl><p>Additional comparison against baselines within the false alarm limit · '+(r.budget_eligible?'thresholds met':'thresholds missed')+'. Strict eligibility is reported separately.</p>';
  body+='<h3>CRPS reduction</h3><dl>'+(selection?pair(selection[1],gain(selection[2](r))):'')+pair('Held-out instruments',gain(r.score))+pair('Known instruments',gain(r.known))+pair('Standard deviation across seeds (pp)',fmt(r.seed_sd,3))+'</dl>'+scores('By forecast horizon',r.by_target)+scores('By asset class',r.by_group)+scores('By frequency',r.by_freq)+scores('By instrument',r.by_asset);
  const diagnostics=scores('CRPS reduction by year',r.by_year)+scores('CRPS reduction by volatility',r.by_volatility);
  if(diagnostics)body+='<p class="muted">These breakdowns cover the 10 held-out instruments. The final ranking is calculated separately.</p>'+diagnostics;
 }
 return body+'</div>';
}
""" + _SORT_TABLE + r"""
const historyCols=[
 ['symbol','Instrument',r=>r.symbol,txt,'left'],['group','Asset class',r=>r.group,txt,'left'],
 ['blind','Role',r=>r.blind,v=>v?'Held out':'Known','left'],
 ['freq','Interval',r=>r.freq,v=>txt(name(v))],['n','Observations',r=>r.n,v=>fmt(v)],
 ['first','Start (UTC)',r=>r.first,date],['last','End (UTC)',r=>r.last,date],
 ['days','Days',r=>r.days,v=>fmt(v)],['gap','Longest gap (hours)',r=>r.max_gap_hours,v=>fmt(v,1)]];
const filterValue=id=>$(id).disabled?'':$(id).value;
function drawCoverage(){
 const [key,direction]=historyOrder;
 const read=historyCols.find(c=>c[0]===key)[2];
 const asset=filterValue('asset'),freq=filterValue('freq');
 const rs=coverage.filter(r=>(!asset||r.symbol===asset)&&(!freq||r.freq===freq));
 rs.sort((a,b)=>compare(read(a),read(b),direction));
 header('historyHead',historyCols,historyOrder,drawCoverage);
 $('history').innerHTML=rs.map(r=>'<tr>'+historyCols.map(c=>'<td class="'+(c[4]||'')+'">'+c[3](c[2](r))+'</td>').join('')+'</tr>').join('');
 $('coverageCount').textContent=fmt(rs.length)+' series · '+fmt(rs.reduce((a,b)=>a+(b.n||0),0))+' observations.'+($('asset').disabled?'':' Instrument and frequency filters apply.');
}
function drawGraphs(ids,selection,view,detection){
 const plots=[];
 for(const track of ['u','m','e'])for(const task of detection?['change']:['state','change']){
  const read=task==='change'?r=>r.metrics?.f1:selection?selection[2]:r=>r.score;
  const format=task==='state'?plus:pct;
  const subset=ids.filter(i=>view[i].track===track&&(detection||view[i].task===task)&&numeric(read(view[i]))&&view[i].speed?.obs_s>0);
  if(subset.length<2)continue;
  const xs=subset.map(i=>Math.log10(view[i].speed.obs_s)),ys=subset.map(i=>read(view[i]));
  const x0=Math.floor(Math.min(...xs)),x1=Math.max(x0+1,Math.ceil(Math.max(...xs))),y0=Math.min(0,...ys),y1=Math.max(y0+.01,...ys);
  const title=name(track)+' · '+(task==='state'?'CRPS reduction · '+(selection?selection[1]:'overall'):detection?'Detection F1':'Detector F1');
  let chart='<figure><figcaption>'+txt(title)+'</figcaption><svg viewBox="0 0 450 210" role="group" aria-label="'+txt(title)+'">';
  for(let n=0;n<3;n++){
   const y=15+n*71;
   chart+='<path d="M75 '+y+'H418" stroke="#d4dfdb"/><text x="66" y="'+(y+4)+'" text-anchor="end">'+format(y1-(y1-y0)*n/2)+'</text>';
  }
  for(let e=x0;e<=x1;e+=Math.max(1,Math.ceil((x1-x0)/4)))chart+='<text x="'+(75+343*(e-x0)/(x1-x0))+'" y="178" text-anchor="middle">10^'+e+'</text>';
  chart+='<text x="245" y="201" text-anchor="middle">Observations per second · Log scale</text>';
  subset.forEach((i,j)=>{
   const r=view[i],tip=txt(r.name+' · '+format(ys[j])+' · '+rate(r.speed.obs_s)+' obs/s');
   chart+='<circle class="'+color(r)+'" fill="currentColor" r="4.3" cx="'+(75+343*(xs[j]-x0)/(x1-x0))+'" cy="'+(15+142*(y1-ys[j])/(y1-y0))+'" tabindex="0" role="button" data-i="'+i+'" aria-label="'+tip+'"><title>'+tip+'</title></circle>';
  });
  plots.push(chart+'</svg></figure>');
 }
 $('graphs').innerHTML=plots.join('');
 $('chartLabel').hidden=!plots.length;
 $('chartLabel').textContent='Select a point to view the method details.';
 for(const node of $('graphs').querySelectorAll('circle')){
  node.onfocus=node.onmouseenter=()=>{$('chartLabel').textContent=node.getAttribute('aria-label')};
  node.onclick=()=>{opened=Number(node.dataset.i);draw();$('method'+opened).scrollIntoView({block:'center'});$('method'+opened).focus({preventScroll:true})};
  node.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();node.onclick()}};
 }
}
function draw(){
 const stage=$('stage').value,detection=stage==='alarms'||stage==='detection';
 if(detection!==$('asset').disabled)order=detection?['f1',-1]:['id',1];
 $('asset').disabled=$('freq').disabled=detection;
 const view=detection?alarmRows:rows,asset=filterValue('asset'),freq=filterValue('freq');
 const activity=r=>r.by_activity?.[asset]?.[freq];
 const hasActivity=r=>asset?(freq?activity(r):Object.keys(r.by_activity?.[asset]||{}).length):Object.values(r.by_activity||{}).some(v=>v[freq]);
 const selectedColumns=[];
 if(asset&&freq)selectedColumns.push(['cell',asset+' · '+name(freq),r=>r.by_cell?.[asset]?.[freq],gain]);
 if(asset)selectedColumns.push(['asset',asset+' · aggregate',r=>r.by_asset?.[asset],gain]);
 if(freq)selectedColumns.push(['period',name(freq)+' · aggregate',r=>r.by_freq?.[freq],gain]);
 const selection=selectedColumns[0];
 const words=clean($('q').value).split(/\s+/).filter(Boolean);
 const ids=[];
 view.forEach((r,i)=>{
  if($('track').value&&r.track!==$('track').value)return;
  if($('task').value&&r.task!==$('task').value)return;
  if((stage==='alarms'||stage==='eligible')&&(!r.eligible||r.control))return;
  if(stage==='excluded'&&(r.eligible||r.control))return;
  if(stage==='control'&&!r.control)return;
  if(stage==='scored'&&!numeric(r.score))return;
  if(stage==='missing'&&numeric(r.score))return;
  if(selection&&!numeric(selection[2](r))&&!hasActivity(r))return;
  if(words.every(w=>lookup[i].includes(w)))ids.push(i);
 });
 const high=Math.max(1,...ids.map(i=>view[i].speed?.obs_s||0));
 const regimes=!detection&&ids.some(i=>view[i].task==='state');
 const columns=[
  ['name','Method',r=>r.name,(v,r,i)=>'<button type="button" id="method'+i+'" data-i="'+i+'" aria-expanded="'+(i===opened)+'">'+txt(v)+'</button><small>'+txt(name(r.task))+' · '+version(r)+'</small>','method'],
  ['id','ID',r=>r.id,txt],['track','Track',r=>r.track,v=>txt(name(v)),'left'],
  ['status','Eligibility',r=>status(r),(v,r)=>'<span class="status '+color(r)+'">'+v+'</span>','left'],
  ['speed','Obs/s',r=>r.speed?.obs_s,v=>'<span class="rate" style="--w:'+((v||0)*100/high)+'%">'+rate(v)+'</span>'],
  ['p99','P99',r=>r.speed?.p99_ns,ns],
  ...(asset&&freq?[['activity','Signals / 1,000',r=>activity(r)?.alarms_1000,rate]]:[]),
  ...(regimes?[...selectedColumns,['gain','Overall CRPS reduction',r=>r.score,gain]]:[]),
  ['f1','F1',r=>r.metrics?.f1,pct],
  ...(detection?[['precision','Precision',r=>r.metrics?.precision,pct],['recall','Recall',r=>r.metrics?.recall,pct]]:[]),
  ['alarm','False alarms / 1,000',r=>r.metrics?.false_rate,rate],
  ['late','Median',r=>r.speed?.median_ns,ns],['peak','Memory',r=>r.speed?.peak_kb,mb],
  ...(!detection?[['history','Replay · obs/s',r=>r.history_obs_s,rate]]:[]),
  ['cover','Coverage',r=>r.metrics?.coverage,pct],['delay','Delay',r=>r.metrics?.delay,v=>fmt(v,1)],
  ...(regimes?[['recur','Recurrence F1',r=>r.metrics?.recurrence,pct],['new','Novelty F1',r=>r.metrics?.novelty,pct],
   ['ari','ARI',r=>r.metrics?.ari,v=>fmt(v,3)],['known','Known instruments · CRPS reduction',r=>r.known,gain]]:[])
 ];
 const col=columns.find(c=>c[0]===order[0])||columns[1];
 if(col[0]!==order[0])order=['id',1];
 ids.sort((a,b)=>compare(col[2](view[a]),col[2](view[b]),order[1])||a-b);
 header('head',columns,order,draw);
 $('count').textContent=fmt(ids.length)+' of '+fmt(rows.length)+' entries · '+fmt(ids.filter(i=>!view[i].control&&view[i].eligible).length)+' eligible excluding baselines';
 $('scope').textContent=detection?'F1, speed and eligibility use the configuration selected for detection. Each regime change counts as an alarm. Market filters are disabled. Delays are measured in observations.':
  selection?(regimes?'The CRPS reduction for '+selection[1]+' is shown separately from the overall score. ':'')+(asset&&freq?'Signals per 1,000 observations count regime changes or alarms after warm-up. ':'Also select the '+(asset?'frequency':'instrument')+' to see activity for this series. ')+'F1, false alarms, speed and eligibility stay the same.':
  'Main configuration · The overall CRPS reduction covers held-out instruments. Delays are measured in observations. A dot (·) marks missing values.';
 $('results').innerHTML=ids.map(i=>{
  const r=view[i];
  return '<tr class="'+(opened===i?'selected':'')+'">'+columns.map(c=>'<td class="'+(c[4]||'')+'">'+c[3](c[2](r),r,i)+'</td>').join('')+'</tr>'+
    (opened===i?'<tr class="more"><td colspan="'+columns.length+'">'+detail(r,rows[i],selection,asset&&freq?activity(r):null)+'</td></tr>':'');
 }).join('');
 $('empty').hidden=ids.length>0;
 drawGraphs(ids,selection,view,detection);
 drawCoverage();
}
$('filters').oninput=()=>{opened=null;$('tablebox').scrollTop=0;draw()};
$('filters').onsubmit=e=>e.preventDefault();
$('clear').onclick=()=>{$('filters').reset();order=['id',1];historyOrder=['symbol',1];opened=null;$('tablebox').scrollTo(0,0);draw()};
""" + _END_TABLE + "\n"


_ETF_PAGE = _PAGE_HEAD + r"""
<title>ETFs · Market regime method rankings</title>
""" + _REPORT_STYLE + r"""
main{max-width:1280px}
header{padding-bottom:10px}
h1{font-size:clamp(34px,4.4vw,56px);margin:14px 0}
form{grid-template-columns:1fr 1fr 1.4fr}
#leader{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:12px;align-items:center;margin:15px 0}
#best{font:400 clamp(25px,3vw,40px)/1.16 Georgia,serif;letter-spacing:-.025em;overflow-wrap:anywhere;margin-top:5px}
#bestScore{font:400 clamp(36px,4.2vw,56px)/1.15 Georgia,serif}
#verdict p{max-width:110ch;margin:5px 0}
tr:not(.more) td:first-child,th:first-child{text-align:center}
td:nth-child(3){font-weight:700}
tr.lead td{background:#e8f2ed}
.method button.ref{color:var(--blue)}
.detail{max-width:1200px}
@media(max-width:700px){form{grid-template-columns:1fr 1fr}form label:last-child{grid-column:1/-1}#leader{grid-template-columns:1fr;gap:4px}}
</style>
</head>
<body>
<main id="start">
<header>
<div class="line kicker"><span>Market regimes · Independent evaluation</span><span id="universe"></span></div>
<h1>ETF rankings</h1>
<div id="verdict"></div>
</header>
<details><summary>Methodology and limitations</summary>
<ul class="notes" id="notes">
<li>The score measures the reduction in continuous ranked probability score (CRPS) relative to a forecast based on the pooled history. Positive values indicate improved distribution forecasts. This score does not measure investment returns.</li>
<li>Tuning and final evaluation have separate scores. Rankings use the unrounded final score. P99 is the time within which 99% of observations were processed.</li>
</ul>
</details>
<section>
<div class="line"><h2>Results by track</h2><button id="clear" type="button">Reset</button></div>
<form id="filters" role="search">
<label>Task<select id="task"><option value="state">Regime identification</option><option value="change">Change detection</option></select></label>
<label>Track<select id="track"></select></label>
<label>Method<input type="search" id="q" placeholder="Name, ID or implementation" autocomplete="off"></label>
</form>
<p id="scope" class="hint"></p>
<div id="leader" class="verdict" aria-live="polite">
<div><div class="kicker" id="caption"></div><div id="best"></div></div>
<div id="bestScore"></div>
</div>
<div class="line"><output id="count" aria-live="polite"></output><span class="hint">Select a heading to sort or a method to see its details.</span></div>
<div class="scroll" id="tablebox" tabindex="0" aria-label="Selected ranking">
<table aria-label="ETF scores and speed"><thead id="head"></thead><tbody id="results"></tbody></table>
<p id="empty" class="empty" hidden>No methods match your search.</p>
</div>
<p class="hint">“ETFs with lower CRPS” counts funds with a positive CRPS reduction. Speed is measured in observations per second. A dot (·) marks unavailable values.</p>
</section>
<footer class="line"><span>ETFs · Scores and processing speed</span><a href="#start">Back to top ↑</a></footer>
</main>
""" + _DATA_SCRIPT + "\n" + _FORMAT + "\n" + _SCORE_FIELDS + "\n" + _SCORE_GRID + "\n" + _SORT_TABLE + r"""
const rows=data.rows,hidden=new Set(data.hidden);
$('universe').textContent='16 ETFs for tuning · '+hidden.size+' held-out ETFs';
$('verdict').innerHTML=data.verdict.map(s=>'<p>'+txt(s)+'</p>').join('');
$('notes').insertAdjacentHTML('beforeend',data.notes.map(s=>'<li>'+txt(s)+'</li>').join(''));
const tracks={u:'Single series',m:'Three synchronized series',e:'Time between price changes'};
const lookup=rows.map(r=>clean([r.id,r.name,r.variant].join(' ')));
let order=['score',-1],opened=null;
function chooseTrack(wanted){
 const select=$('track');
 select.replaceChildren();
 for(const [key,label] of Object.entries(tracks)){
  if(rows.some(r=>r.task===$('task').value&&r.track===key))select.add(new Option(label,key));
 }
 if([...select.options].some(o=>o.value===wanted))select.value=wanted;
 select.disabled=select.length<=1;
}
function detail(r){
 const source=/^https?:\/\//i.test(r.url||'')?'<a target="_blank" rel="noopener noreferrer" href="'+txt(r.url)+'">Reference paper ↗</a>':'';
 let body='<div class="detail"><div class="line"><strong>'+txt(r.name)+' · Configuration '+txt(r.cfg)+'</strong>'+source+'</div><p>'+txt(r.variant)+'</p>';
 body+='<h3>CRPS reduction by ETF</h3><dl>'+Object.entries(r.by_asset).map(([symbol,value])=>pair(symbol+(hidden.has(symbol)?' · held out':''),gain(value))).join('')+'</dl>';
 body+=scores('CRPS reduction by frequency',r.by_freq)+scores('CRPS reduction by group',r.by_group);
 body+=scores('Score after excluding each ETF',r.without_asset);
 return body+'<p class="muted">Each value in the final section is the average with the named ETF excluded.</p></div>';
}
function draw(){
 const task=$('task').value,track=$('track').value,change=task==='change';
 const group=rows.map((r,i)=>i).filter(i=>rows[i].task===task&&rows[i].track===track);
 const byScore=(i,j)=>compare(rows[i].score,rows[j].score,-1)||rows[i].id-rows[j].id;
 group.sort(byScore);
 const ranks=new Map();
 let rank=0;
 group.forEach((i,j)=>{
  if(!numeric(rows[i].score))return;
  if(!j||rows[i].score!==rows[group[j-1]].score)rank=j+1;
  ranks.set(i,rank);
 });
 const best=group.filter(i=>ranks.get(i)===1);
 $('leader').hidden=!best.length;
 if(best.length){
  $('caption').textContent='Highest CRPS reduction · '+tracks[track];
  $('best').textContent=best.map(i=>rows[i].name+(rows[i].control?' (baseline)':'')).join(' · ');
  $('bestScore').innerHTML=gain(rows[best[0]].score);
 }
 $('scope').textContent=change?'After each alarm, the forecast blends the current segment with the pooled history. The score compares this approach with a forecast based on the pooled history alone.':'Regime models and baselines share a ranking, initially sorted by CRPS reduction relative to the pooled history.';
 const words=clean($('q').value).split(/\s+/).filter(Boolean);
 const ids=group.filter(i=>words.every(w=>lookup[i].includes(w)));
 const columns=[
  ['id','Rank',i=>ranks.get(i),v=>fmt(v)],
  ['name','Method',i=>rows[i].name,(v,i)=>{
   const r=rows[i];
   return '<button type="button" class="'+(r.control?'ref':'')+'" id="method'+i+'" data-i="'+i+'" aria-expanded="'+(i===opened)+'">'+txt(v)+'</button><small>ID '+txt(r.id)+(r.control?' · Baseline':'')+'</small>';
  },'method'],
  ['score','CRPS reduction',i=>rows[i].score,gain],
  ['validation','Tuning',i=>rows[i].validation_score,gain],
  ['positive','ETFs with lower CRPS',i=>rows[i].positive_assets,(v,i)=>numeric(v)?fmt(v)+' / '+Object.keys(rows[i].by_asset).length:'·'],
  ['speed','Obs/s',i=>rows[i].speed?.obs_s,rate],
  ['p99','P99',i=>rows[i].speed?.p99_ns,ns],
  ['history','Replay · obs/s',i=>rows[i].history_obs_s,rate]
 ];
 if(change)columns.push(['alarm','Alarms / 1,000',i=>rows[i].alarms_1000,rate]);
 const read=columns.find(c=>c[0]===order[0])[2];
 ids.sort((i,j)=>compare(read(i),read(j),order[1])||byScore(i,j));
 header('head',columns,order,draw);
 $('count').textContent=fmt(ids.length)+' of '+fmt(group.length)+' results · '+fmt(group.filter(i=>rows[i].control).length)+' baselines in this track';
 $('results').innerHTML=ids.map(i=>{
  const cells=columns.map(c=>'<td class="'+(c[4]||'')+'">'+c[3](c[2](i),i)+'</td>').join('');
  return '<tr class="'+(opened===i?'selected':ranks.get(i)===1?'lead':'')+'">'+cells+'</tr>'+
    (opened===i?'<tr class="more"><td colspan="'+columns.length+'">'+detail(rows[i])+'</td></tr>':'');
 }).join('');
 $('empty').hidden=ids.length>0;
}
function resetResults(resetOrder){
 if(resetOrder)order=['score',-1];
 opened=null;
 $('tablebox').scrollTo(0,0);
 draw();
}
$('filters').oninput=e=>{
 if(e.target===$('task'))chooseTrack($('track').value);
 resetResults(e.target!==$('q'));
};
$('filters').onsubmit=e=>e.preventDefault();
$('clear').onclick=()=>{$('filters').reset();chooseTrack('u');resetResults(true)};
chooseTrack('u');
""" + _END_TABLE + "\n"
