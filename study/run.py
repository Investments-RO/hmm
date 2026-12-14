from pathlib import Path
from collections import defaultdict
from functools import lru_cache
import ctypes as ct
import hashlib
import json
import multiprocessing as mp
import os
import subprocess
import sys
import time
import numpy as np
from sources import WORK, CUTS, START, END, PERIODS, MARKETS
from quality import cases, quality

RESULTS=Path('results')
LIB=ct.CDLL(str((WORK/'libregimes.so').absolute()))
IP=ct.POINTER(ct.c_int32)
DP=ct.POINTER(ct.c_double)
LIB.infer.argtypes=[ct.c_int,DP,ct.c_int,ct.c_int,ct.c_uint64,ct.c_int,IP,ct.c_void_p]
LIB.score.argtypes=[DP,IP,ct.c_int,ct.c_int,ct.c_int,ct.c_int,ct.c_int,ct.c_double,ct.c_int,DP]
LIB.registry.restype=ct.c_char_p
VARIANTS={int(row.split('\t',1)[0]):row.split('\t',1)[1] for row in LIB.registry().decode().splitlines()}
METHODS={i['id']:i for i in json.loads(Path('methods.json').read_text())}
for i,name in enumerate(('Single State', 'Volatility Terciles', 'Gaussian HMM'),241):
    METHODS[i]=dict(id=i,task='state',code='O',name=name,group='Reference models',url='')
RANDOM={1,2,3,4,5,8,12,14,16,44,45,49,80,81,84,85,86,115,130,133,146,150,151,152,153,154,155,156,157,158,163,
        177,181,182,184,200,202,204,211,212,213,218,227,228,230,232,235,239}
SEEDS=[93857,271828,57641,142007,67777,57809,87991,54211,37123,118423]
CORES=sorted(os.sched_getaffinity(0))[:int(os.environ.get('REGIME_CPUS','20'))]
IDS=sorted(METHODS)
KEYS=('f1','f1_1','f1_20','precision','recall','coverage','false_rate','ari','recurrence','novelty','delay','delay95')
HORIZONS=(1,5,20)
DAYS=(END-START)//86400
CAL_DAYS=np.linspace((CUTS[0]-START)//86400,(CUTS[1]-START)//86400,5,dtype=int)
SOURCES=json.loads((WORK/'coverage.json').read_text())
NAMES={sym:(group,i,syms) for group,syms in MARKETS.items() for i,sym in enumerate(syms)}
ARM=('u','m','e')

def seeds(i):
    return SEEDS if i in RANDOM else SEEDS[:1]

def arm(i):
    return 'e' if i==28 else 'm' if METHODS[i]['code'].endswith('+') else 'u'

def control(i):
    return i>240

def detection(i):
    return METHODS[i]['task']=='change'

def bind():
    ci=(mp.current_process()._identity[-1]-1)%len(CORES)
    os.sched_setaffinity(0,{CORES[ci]})

def run_pool(func,items):
    start=time.monotonic()
    with mp.get_context('fork').Pool(len(CORES),initializer=bind) as pool:
        for i,item in enumerate(pool.imap_unordered(func,items,chunksize=1),1):
            if i%50==0 or i==len(items):
                print(func.__name__,i,'/',len(items),round(time.monotonic()-start,1),'s',flush=True)

def clean(obj):
    if isinstance(obj,dict):return {str(k):clean(v) for k,v in obj.items()}
    if isinstance(obj,(list,tuple)):return [clean(v) for v in obj]
    if isinstance(obj,(float,np.floating)):return float(obj) if np.isfinite(obj) else None
    if isinstance(obj,np.integer):return int(obj)
    if isinstance(obj,np.bool_):return bool(obj)
    return obj

def save(path,data):
    temp=path.with_suffix('.partial')
    temp.write_text(json.dumps(clean(data),ensure_ascii=False,allow_nan=False))
    temp.replace(path)

def infer(i,x,cfg,seed):
    n=len(x)
    z=np.empty(n,np.int32)
    result=LIB.infer(i,x.ctypes.data_as(DP),n,x.shape[1],seed,cfg,z.ctypes.data_as(IP),None)
    if result!=0:raise ValueError((i,cfg,seed,x.shape,result))
    return z

def scalar_avg(values):
    seq=[x for x in values if x is not None and np.isfinite(x)]
    return float(sum(seq)/len(seq)) if seq else None

def average(recs):
    return {k:scalar_avg(r.get(k) for r in recs) for k in KEYS}

def quality_key(i,track,cfg,phase):
    return WORK/'quality'/f'{phase}-{track}-{i}-{cfg}.json'

@lru_cache(maxsize=6)
def records(track,dev):
    return [(fam,key,np.ascontiguousarray(x,dtype=np.float64).reshape(-1,3 if track=='m' else 1),truth)
            for fam,key,x,truth in cases(3 if track=='m' else 1,dev,events=track=='e')]

def measure_quality(args):
    i,track,cfg,phase=args
    path=quality_key(*args)
    rows=defaultdict(list)
    byseed=[]
    traces={}
    total=0
    elapsed=0
    for seed in seeds(i):
        family=defaultdict(list)
        for fam,key,x,truth in records(track,phase=='dev'):
            t0=time.perf_counter_ns()
            z=infer(i,x,cfg,seed)
            elapsed+=time.perf_counter_ns()-t0
            total+=len(z)
            width=(8 if phase=='dev' else 16) if fam=='gradual' else 1
            s=quality(z,truth,detection(i),fam=='stationary',width)
            family[fam].append(s)
            if phase=='final':
                traces[f'{seed}-{fam}-{key}']=z
        scores={f:average(group) for f,group in family.items()}
        for name,value in scores.items():rows[name].append(value)
        byseed.append(average(list(scores.values())))
    per_family={k:average(v) for k,v in rows.items()}
    data=dict(id=i,track=track,cfg=cfg,metrics=average(list(per_family.values())),families=per_family,seeds=byseed,
              observations=total,ns=elapsed)
    if traces:np.savez_compressed(path.with_suffix('.npz'),**traces)
    save(path,data)

def read_quality(i,track,cfg,phase):
    return json.loads(quality_key(i,track,cfg,phase).read_text())

def gaps(m,ref,detector):
    missing=[]
    if m['coverage'] is None or m['coverage']<.99:missing.append('coverage')
    if m['false_rate'] is None or m['false_rate']>1:missing.append('alarms')
    if not detector:
        if m['ari'] is None or m['ari']<=0:missing.append('ARI')
        for k in ('f1','recurrence','novelty'):
            if m[k] is None or m[k]+.05<ref[k]:missing.append(k)
    elif m['f1'] is None:missing.append('F1')
    return missing

def dev_quality():
    jobs=[(i,track,c,'dev') for i in IDS for track in (ARM if control(i) else [arm(i)]) for c in ([1] if control(i) else range(3))]
    run_pool(measure_quality,jobs)
    choices={}
    for track in ARM:
        controls=[read_quality(i,track,1,'dev')['metrics'] for i in (241,242,243)]
        ref={k:max(range(3),key=lambda j:controls[j][k] or 0.)+241 for k in ('f1','recurrence','novelty')}
        floors={k:controls[v-241][k] or 0 for k,v in ref.items()}
        comparable=[j for j,m in enumerate(controls) if not gaps(m,{},True)]
        matched={k:max(comparable,key=lambda j:controls[j][k] or 0.)+241 for k in ref}
        budget={k:controls[v-241][k] or 0 for k,v in matched.items()}
        options={}
        for i in IDS:
            if control(i) or arm(i)!=track:continue
            menu=[]
            for c in range(3):
                q=read_quality(i,track,c,'dev')['metrics']
                bad=gaps(q,floors,detection(i))
                merit=(q['f1'] or 0.) if detection(i) else sum((q[k] or 0.) for k in ('f1','ari','novelty','recurrence'))/4
                menu.append(dict(cfg=c,violations=bad,merit=merit,metrics=q,
                                 budget_gaps=gaps(q,budget,detection(i)),alarm_gaps=gaps(q,{},True)))
            menu.sort(key=lambda t:(len(t['violations']),-t['merit'],abs(t['cfg']-1)))
            options[i]=menu
        choices[track]=dict(controls=ref,budget_controls=matched,options=options)
    save(RESULTS/'calibration.json',choices)
    print('Calibration',[(t,len(q['options']),sum(not a[0]['violations'] for a in q['options'].values())) for t,q in choices.items()],flush=True)

REPLAY_MARKETS = ('US100', 'US500', 'US30', 'GER40', 'XAUUSD', 'EURUSD', 'WTI')

def raw(sym,freq):
    with np.load(WORK/'prices'/f'{sym}-{freq}.npz') as data:return data['time'],data['x']

@lru_cache(maxsize=6)
def data_for(sym,freq,track):
    times,v=raw(sym,freq)
    x=v[:,None]
    if track=='m':
        if sym in REPLAY_MARKETS:
            peers=['QQQ','SPY']
        else:
            _,k,group=NAMES[sym]
            peers=([group[(k+1)%4],group[(k+2)%4]] if k<4 else [group[9-k],group[0]])
        panel=[(times,v),*(raw(peer,freq) for peer in peers)]
        for t,_ in panel[1:]:times=np.intersect1d(times,t,assume_unique=True)
        x=np.column_stack([np.diff(np.cumsum(v)[np.searchsorted(t,times)]) for t,v in panel])
        times=times[1:]
    elif track=='e':
        loc=np.flatnonzero(v!=0)
        x=np.diff(times[loc])[:,None]
        times=times[loc[1:]]
        v=v[loc[1:]]
    return times,np.ascontiguousarray(x,dtype=np.float64),np.ascontiguousarray(v if track=='e' else x[:,0])

def speed(args):
    i,track,cfg=args
    speedfile=WORK/'speed'/f'{track}-{i}-{cfg}.json'
    _,x,_=data_for('SPY','5m',track)
    result=subprocess.check_output([WORK/'speedrun',str(i),str(x.shape[1]),str(cfg)],input=x[:20000].tobytes())
    save(speedfile,dict(zip(('obs_s','median_ns','p99_ns','warmup_ns','peak_kb','delta_kb','scale10'),map(float,result.split()))))

def loss_series(v,z,lo,hi,h,vol,weight=50,current=0):
    loss=np.zeros((hi-lo,2),dtype=np.float64)
    status=LIB.score(v.ctypes.data_as(DP),z.ctypes.data_as(IP),len(v),lo,hi,h,vol,weight,current,loss.ctypes.data_as(DP))
    if status:raise ValueError(('CRPS',lo,hi,h))
    return loss

def fingerprint():
    digest=hashlib.md5()
    for path in [Path('run.py'),Path('sources.py'),Path('quality.py'),Path('methods.json'),
                 WORK/'libregimes.so',WORK/'speedrun',WORK/'sources.json',WORK/'coverage.json', *sorted((WORK/'prices').glob('*.npz'))]:
        digest.update(path.name.encode())
        with path.open('rb') as stream:
            digest.update(hashlib.file_digest(stream,'md5').digest())
    return digest.hexdigest()

def financial_path(i,track,c,sym,freq,phase):
    return WORK/phase/f'{track}-{i}-{c}-{sym}-{freq}.npz'

def financial(args):
    i,track,c,sym,freq,phase=args
    path=financial_path(*args)
    if path.exists():
        with np.load(path) as old:
            if 'signature' in old and old['signature'].item()==SIGNATURE:
                return
    times,x,v=data_for(sym,freq,track)
    lo,hi=np.searchsorted(times,CUTS if phase=='tuning' else (CUTS[1],END))
    x=x[:hi]; v=v[:hi]
    if lo<120 or hi-lo<=20:raise ValueError(('Observations',sym,freq,len(x),lo,hi))
    days=(times[lo:hi]-START)//86400
    totals=np.zeros((6,DAYS,2))
    predictions=[]
    throughputs=[]
    seed_scores=[]
    for seed in seeds(i):
        t0=time.perf_counter_ns()
        z=infer(i,x,c,seed)
        throughputs.append(time.perf_counter_ns()-t0)
        if phase=='market':predictions.append(z)
        scores=[]
        if detection(i):continue
        for j,h in enumerate(HORIZONS):
            for vol in (0,1):
                loss=loss_series(v,z,lo,hi,h,vol)
                if phase=='tuning':
                    for bound in np.searchsorted(times,START+CAL_DAYS[1:-1]*86400):
                        loss[max(0,bound-lo-h):bound-lo]=0
                for col in (0,1):
                    totals[2*j+vol,:,col]+=np.bincount(days,weights=loss[:,col],minlength=DAYS)
                a,b=loss.sum(axis=0)
                scores.append(100*(1-a/b) if b else np.nan)
        seed_scores.append(scores)
    totals/=len(seeds(i))
    temp=path.with_suffix('.part.npz')
    np.savez_compressed(temp,loss=totals,labels=np.asarray(predictions,dtype=np.int32),ns=throughputs,scores=seed_scores,
                        n=hi,begin=lo,signature=SIGNATURE)
    temp.replace(path)

def candidates(track, options):
    for i,menu in options.items():
        i=int(i)
        if detection(i):continue
        for option in menu:
            yield i,track,option['cfg']

def batches(keys,phase):
    tasks=[]
    for i,track,c in keys:
        for record in SOURCES:
            if phase=='tuning' and record['blind']:continue
            tasks.append((i,track,c,record['symbol'],record['freq'],phase))
    return tasks

def validation_scores(i,track,cfg):
    samples=[]
    for src in SOURCES:
        if src['blind']:continue
        path=financial_path(i,track,cfg,src['symbol'],src['freq'],'tuning')
        with np.load(path) as data:
            loss=data['loss']
        totals=np.stack([loss[:,l:r].sum(axis=1) for l,r in zip(CAL_DAYS[:-1],CAL_DAYS[1:])])
        if not np.isfinite(totals).all() or np.any(totals[:,:,1]<=0):
            raise ValueError(('Invalid validation loss',path))
        samples.append(100*(1-totals[:,:,0]/totals[:,:,1]).mean(axis=1))
    return np.mean(samples,axis=0)


def optimize():
    cal=json.loads((RESULTS/'calibration.json').read_text())
    configs=[item for t in ARM for item in candidates(t,cal[t]['options'])]
    costs={}
    for i,track,c in configs:
        q=read_quality(i,track,c,'dev')
        costs[i,track,c]=len(seeds(i))*q['ns']/q['observations']/1e9
    schedule(batches(configs,'tuning'),costs,'tuning')
    selected={}; alarms={}
    for track,item in cal.items():
        for key,menu in item['options'].items():
            i=int(key)
            best=min(menu,key=lambda a:(len(a['alarm_gaps']),-(a['metrics']['f1'] or 0.),abs(a['cfg']-1)))
            alarms[i]=best['cfg']
            if not detection(i):
                for o in menu:
                    scores=validation_scores(i,track,o['cfg'])
                    o['window_scores']=scores.tolist()
                    o['validation_score']=float(scores.mean())
                menu.sort(key=lambda a:(bool(a['violations']),bool(a['budget_gaps']),bool(a['alarm_gaps']),
                                        -a['validation_score'],-a['merit'],abs(a['cfg']-1)))
            else:
                menu.sort(key=lambda a:a['cfg']!=alarms[i])
            selected[i]=menu[0]['cfg']
    for i in [241,242,243]:selected[i]=alarms[i]=1
    save(RESULTS/'calibration.json',cal)
    save(RESULTS/'selected.json',selected)
    save(RESULTS/'alarm_selected.json',alarms)


def selections(name='selected'):
    return {int(i):int(c) for i,c in json.loads((RESULTS/(name+'.json')).read_text()).items()}


def finals():
    s=selections()
    alarms=selections('alarm_selected')
    jobs=[(i,t,cfg) for i in IDS for t in (ARM if control(i) else [arm(i)]) for cfg in sorted({s[i],alarms[i]})]
    run_pool(speed,jobs)
    run_pool(measure_quality,[(*job,'final') for job in jobs])
    cal=json.loads((RESULTS/'calibration.json').read_text())
    results=[]
    for track in ARM:
        item=cal[track]
        def floors(key):
            return {k:read_quality(i,track,1,'final')['metrics'][k] or 0 for k,i in item[key].items()}
        strict=floors('controls')
        comparable=floors('budget_controls')
        for i in IDS:
            if track!=arm(i) and not control(i):continue
            q=read_quality(i,track,s[i],'final')
            bad=gaps(q['metrics'],strict,detection(i))
            budget=gaps(q['metrics'],comparable,detection(i))
            if not control(i):
                selected=item['options'][str(i)][0]
                if selected['violations']:bad.insert(0,'validation')
                if selected['budget_gaps']:budget.insert(0,'validation')
            alarm=read_quality(i,track,alarms[i],'final')
            reasons=gaps(alarm['metrics'],{},True)
            if gaps(read_quality(i,track,alarms[i],'dev')['metrics'],{},True):reasons.insert(0,'validation')
            alarm.update(eligible=not reasons,reasons=reasons)
            q.update(eligible=not bad,reasons=bad,budget_eligible=not budget,budget_reasons=budget,alarm=alarm)
            results.append(q)
    save(RESULTS/'qualification.json',results)
    print('Qualified',[(r['id'],r['track']) for r in results if r['eligible']],flush=True)


def replay_chunk(items):
    for item in items:financial(item)

def markets():
    q=json.loads((RESULTS/'qualification.json').read_text())
    jobs=batches([(r['id'],r['track'],r['cfg']) for r in q],'market')
    costs={(i,k,c):len(seeds(i))/json.loads((WORK/'speed'/f'{k}-{i}-{c}.json').read_text())['obs_s']
           for i,c in selections().items() for k in (ARM if control(i) else [arm(i)])}
    schedule(jobs,costs,'market')


def schedule(jobs,costs,phase):
    sizes={(s['symbol'],s['freq']):s['n'] for s in SOURCES}
    def cost(j):
        return (costs[j[:3]]+(0 if detection(j[0]) else 3e-6*len(seeds(j[0]))))*sizes[j[3:5]]
    groups=defaultdict(list)
    for job in jobs:groups[job[1],job[3],job[4]].append(job)
    tasks=[]
    for group in groups.values():
        chunk=[]
        budget=0.
        for job in sorted(group,key=cost,reverse=True):
            if budget>18:
                tasks.append(chunk)
                chunk=[];budget=0.
            budget+=cost(job)
            chunk.append(job)
        if chunk:tasks.append(chunk)
    tasks.sort(key=lambda chunk:-sum(map(cost,chunk)))
    print(phase,'tasks',len(jobs),len(tasks),flush=True)
    run_pool(replay_chunk,tasks)

def main():
    global SIGNATURE
    SIGNATURE=fingerprint()
    (RESULTS/'run.json').unlink(missing_ok=True)
    if set(VARIANTS)!=set(IDS):raise ValueError(sorted(set(IDS)^set(VARIANTS)))
    for folder in ('speed','quality','market','tuning'):
        (WORK/folder).mkdir(exist_ok=True)
    RESULTS.mkdir(exist_ok=True)
    save(RESULTS/'methods.json',[dict(method,implementation=VARIANTS[i],runs=len(seeds(i))) for i,method in METHODS.items()])
    save(RESULTS/'coverage.json',SOURCES)
    dev_quality()
    optimize()
    finals()
    markets()
    save(RESULTS/'run.json',dict(signature=SIGNATURE,cpus=CORES,seeds=SEEDS,cutoffs=CUTS))
    print('Replay complete',flush=True)

if __name__=='__main__':main()
