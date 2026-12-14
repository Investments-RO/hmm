import csv
import numpy as np
from run import (RESULTS, WORK, SOURCES, METHODS, VARIANTS, NAMES, CUTS, START, PERIODS,
                 HORIZONS, MARKETS, ARM, read_quality, financial_path, data_for, seeds, control, detection,
                 loss_series, clean, save, run_pool)
import json
from report import render
from annotations import agreement
from descriptive import label_stats, EXTRA_FIELDS
from quality import alarm_indices, WARM
import periods

B=10000
FIRST=(CUTS[1]-START)//86400
TRACK_NAMES=dict(u='Single series',m='Three synchronized series',e='Time between price changes')
BY_ID={s['symbol']:s['group'] for s in SOURCES}
HIDDEN=[sym for sym,(_,i,_) in NAMES.items() if i>=4]
KNOWN=[sym for sym in NAMES if sym not in HIDDEN]
FIELDS=('id','name','track','task','cfg','seeds','eligible','budget_eligible','alarm_cfg','alarm_pass','reasons','score','seed_sd','known','f1','f1_1','f1_20',
        'precision','recall','recurrence','novelty','ari','coverage','false_rate','delay','delay95','obs_s',
        'median_ns','p99_ns','peak_kb','delta_kb','warmup_ns','scale10','observations','transitions','replay_s','history_obs_s','validation_score',*periods.YEARS,*periods.LEVELS,
        'Missed changes (%)','Predicted states','Predicted episode length (steps)','Fragmentation','Confusion',*EXTRA_FIELDS)

def read(path):
    return json.loads(path.read_text(encoding='utf-8'))

def write_csv(name,items,fields):
    with (RESULTS/name).open('w',newline='',encoding='utf-8-sig') as file:
        output=csv.DictWriter(file,fieldnames=fields,extrasaction='ignore')
        output.writeheader()
        output.writerows(items)

def intervals(values,samples,ids,margin):
    n=len(ids)
    best=int(np.argmax(values))
    if n==1:return dict(leader=ids[0],value=values[0],against=[],separated=False)
    col,row=np.triu_indices(n,1)
    centered=samples-samples.mean(axis=0)
    cov=np.cov(centered.T)
    se=np.sqrt(np.maximum(0,cov[col,col]+cov[row,row]-2*cov[col,row]))
    maximum=np.zeros(len(samples))
    for k in range(0,len(row),96):
        a,b=col[k:k+96],row[k:k+96]
        standardized=np.abs(centered[:,a]-centered[:,b])/np.maximum(1e-12,se[k:k+96])
        maximum=np.maximum(maximum,standardized.max(axis=1))
    crit=float(np.quantile(maximum,.95))
    against=[]
    for j in np.argsort(-values):
        if j==best:continue
        uncertainty=crit*np.std(samples[:,best]-samples[:,j],ddof=1)
        delta=values[best]-values[j]
        against.append(dict(id=ids[j],value=values[j],difference=delta,lower=delta-uncertainty,upper=delta+uncertainty))
    return dict(leader=ids[best],value=values[best],critical=crit,against=against,
                separated=all(a['lower']>margin for a in against))

def detection_result(rows):
    if not rows:return {}
    families=sorted(f for f,s in rows[0]['families'].items() if s.get('f1') is not None)
    if any({k for k,q in r['families'].items() if q.get('f1') is not None}!=set(families) for r in rows):
        raise ValueError('Different family coverage in the detection ranking')
    a=np.array([[r['families'][f]['f1'] for f in families] for r in rows],float)
    draws=np.random.default_rng(814733).integers(0,len(families),(B,len(families)))
    outcome=intervals(a.mean(axis=1),a[:,draws].mean(axis=-1).T,[r['id'] for r in rows],0.)
    outcome['families']=families
    outcome['leave_family_out']={}
    for j,f in enumerate(families):
        remaining=np.delete(a,j,axis=1).mean(axis=1)
        high=remaining.max()
        outcome['leave_family_out'][f]=dict(value=high,leaders=[r['id'] for r,v in zip(rows,remaining) if v==high],
                                               previous=remaining[int(np.argmax(a.mean(axis=1)))])
    outcome['flips']=sum(outcome['leader'] not in item['leaders'] for item in outcome['leave_family_out'].values())
    outcome['stable']=not outcome['flips']
    outcome['confirmed']=outcome['stable'] and outcome['separated']
    ties=[outcome['leader']]+[x['id'] for x in outcome['against'] if x['lower']<=0]
    outcome['fastest_near']=max((r for r in rows if r['id'] in ties and r['metrics']['f1']>=outcome['value']-.01),
                                key=lambda r:r['speed']['obs_s'])['id']
    return outcome

def blocks(size,block):
    rng=np.random.default_rng(98315+block)
    cursor=rng.integers(0,size,B)
    weights=np.zeros((B,size))
    sample=np.arange(B)
    for _ in range(size):
        weights[sample,cursor]+=1
        cursor=(cursor+1)%size
        reset=rng.random(B)<1/block
        cursor[reset]=rng.integers(0,size,reset.sum())
    return weights

def bootstrap(errors,reference):
    table=errors.reshape(-1,errors.shape[-1]).T.copy()
    for length in (32,64):
        weights=blocks(reference.shape[1],length)
        draws=[]
        for start in range(0,B,128):
            w=weights[start:start+128]
            den=w@reference.T
            num=(w@table).reshape(len(w),len(errors),-1)
            use=np.all(den>0,axis=1)
            draws.append(100*(1-(num[use]/den[use,None]).mean(axis=2)))
        sample=np.concatenate(draws)
        if len(sample)<.99*B:raise ValueError('Insufficient observed days')
        yield length,sample


def control_precision(signature):
    import run
    run.SIGNATURE=signature
    ids=[241,242,243]
    start=(CUTS[0]-START)//86400
    days=FIRST-start
    jobs=run.batches([(i,t,1) for t in ('u','m') for i in ids],'tuning')
    run_pool(run.financial,jobs)
    report={}
    for t in ('u','m'):
        raw=[]
        for i in ids:
            cells=[]
            for args in jobs:
                if args[:2]!=(i,t):continue
                with np.load(financial_path(*args)) as a:
                    cells.extend(a['loss'][:,start:FIRST])
            raw.append(cells)
        errors=np.array(raw)[:,:,:,0]
        reference=errors[0]
        estimates={}
        for length,sample in bootstrap(errors,reference):
            stats=intervals(sample.mean(axis=0),sample,ids,0.)
            difference=sample[:,2]-sample[:,0]
            variation=difference-difference.mean()
            half=stats['critical']*variation.std(ddof=1)
            margin80=half-np.quantile(variation,.2)
            estimates[length]=dict(days=days,replicates=len(sample),critical=stats['critical'],
                                   power_one_point=np.mean(variation+1>half),margin80=margin80,
                                   days80_approx=int(np.ceil(days*margin80**2)))
        report[t]=estimates
    return report


def market_result(rows,losses):
    raw=np.array([losses[r['id']] for r in rows])
    reference=raw[0,:,:,1]
    if not np.allclose(raw[:,:,:,1],reference[None],rtol=1e-10,atol=1e-14):
        raise ValueError('Mismatched reference distributions')
    errors=raw[:,:,:,0]
    if (reference.sum(axis=1)<=0).any():raise ValueError('Undefined skill')
    values=100*(1-(errors.sum(axis=2)/reference.sum(axis=1)).mean(axis=1))
    values=np.where(np.abs(values)<1e-11,0.,values)
    report={}
    for length,sample in bootstrap(errors,reference):
        stats=intervals(values,sample,[r['id'] for r in rows],1.)
        stats['replicates']=len(sample)
        report[length]=stats
    first=report[32]['leader']
    top=next(r for r in rows if r['id']==first)
    report['positive_classes']=sum(v>0 for v in top['by_group'].values())
    report['confirmed']=bool(top['eligible'] and not top['control'] and report['positive_classes']>=4 and
                             all(report[n]['separated'] for n in (32,64)))
    report['leave_class_out']={}
    for group in top['by_group']:
        scores={r['id']:np.mean([v for g,v in r['by_group'].items() if g!=group]) for r in rows}
        report['leave_class_out'][group]=max(scores,key=scores.get)
    report['stable']=all(winner==first for winner in report['leave_class_out'].values())
    report['confirmed']=report['confirmed'] and report['stable']
    return report


def duration_data():
    meta={}
    for track in ARM:
        for record in SOURCES:
            s,f=record['symbol'],record['freq']
            times,_,_=data_for(s,f,track)
            metrics=dict(n=len(times))
            for h in HORIZONS:
                minutes=(times[h:]-times[:-h])/60.
                key='step' if h==1 else str(h)
                metrics['median_'+key+'_min']=float(np.median(minutes))
                metrics['p95_'+key+'_min']=float(np.quantile(minutes,.95))
            meta[track,s,f]=metrics
    return meta


def summary(job):
    q,cal=job
    i=q['id'];t=q['track'];cfg=q['cfg']
    key=WORK/'speed'/f'{t}-{i}-{cfg}.json'
    row={**METHODS[i],**q,'variant':VARIANTS[i],'seeds':len(seeds(i)),'speed':read(key),'control':control(i)}
    row.update(score=None,known=None,by_asset={},by_freq={},by_group={},by_cell={},by_activity={},by_target={},
               observations=0,transitions=0,replay_s=0.,seed_sd=None)
    row['label_stats']=label_stats(i,t,cfg)
    alert=q['alarm']
    ac=alert['cfg']
    labels=row['label_stats'] if ac==cfg else label_stats(i,t,ac)
    row['alarm_cfg']=ac
    row['alarm_pass']=alert['eligible']
    row['alarm']={k:alert[k] for k in ('cfg','metrics','families','eligible','reasons')}
    row['alarm']['speed']=read(WORK/'speed'/f'{t}-{i}-{ac}.json')
    row['alarm']['label_stats']={k:v for k,v in labels.items() if k in EXTRA_FIELDS or k=='Missed changes (%)'}
    if not control(i):
        option=cal['options'][str(i)][0]
        if option['cfg']!=cfg:raise ValueError((i,cfg,'Selection mismatch'))
        if not detection(i):
            row['validation_score']=option['validation_score']
            row['window_scores']=option['window_scores']
    if 'validation' in row['reasons']:
        row['reasons'][0]='tuning ('+', '.join(cal['options'][str(i)][0]['violations'])+')'
    cube=[]
    detail=[]
    hidden_seeds=[]
    for item in SOURCES:
        sym=item['symbol'];f=item['freq']
        with np.load(financial_path(i,t,cfg,sym,f,'market')) as saved:
            if saved['signature'].item()!=SIGNATURE:raise ValueError((sym,i,'Cache identity'))
            z=saved['labels']
            n=int(saved['n'])
            if z.shape!=(len(seeds(i)),n):raise ValueError((sym,i,z.shape))
            meta=DURATIONS[t,sym,f]
            if n!=meta['n']:raise ValueError((i,sym,f,'Clock mismatch'))
            switches=sum(len(alarm_indices(zz,detection(i))) for zz in z)
            activity=dict(**meta,seeds=len(z),transitions=switches,alarms_1000=1000.*switches/((n-WARM)*len(z)))
            row['by_activity'].setdefault(sym,{})[f]=activity
            elapsed=float(saved['ns'].sum())/1e9
            row['observations']+=n*len(z)
            row['transitions']+=int(switches)
            row['replay_s']+=elapsed
            part=dict(id=i,track=t,cfg=cfg,symbol=sym,freq=f,blind=item['blind'],**activity,
                      coverage=float((z[:,WARM:]>=0).mean()),replay_s=elapsed,history_obs_s=n*len(z)/elapsed)
            detail.append(part)
            if detection(i):continue
            loss=saved['loss'][:,FIRST:,:]
            sums=loss.sum(axis=1)
            per=100*(1-sums[:,0]/sums[:,1])
            if not np.isfinite(per).all() or not np.allclose(per,saved['scores'].mean(axis=0),atol=1.e-8,rtol=1.e-10):
                raise ValueError((sym,f,i,'Inconsistent daily and per-run scores'))
            if item['blind']:
                cube.extend(loss)
                hidden_seeds.append(saved['scores'].mean(axis=1))
            for j,h in enumerate(HORIZONS):
                part['return_'+str(h)]=per[2*j]
                part['risk_'+str(h)]=per[2*j+1]
            part['score']=float(per.mean())
            row['by_cell'].setdefault(sym,{})[f]=part['score']
    row['history_obs_s']=row['observations']/row['replay_s']
    if not detection(i):
        row.update(periods.profile(t,i,cfg))
        row['by_asset']={s:np.mean(list(v.values())) for s,v in row['by_cell'].items()}
        row['by_freq']={f:np.mean([row['by_cell'][s][f] for s in HIDDEN]) for f in PERIODS}
        row['by_group']={g:np.mean([row['by_asset'][s] for s in HIDDEN if BY_ID[s]==g]) for g in MARKETS}
        row['by_target']={name:np.mean([item[name] for item in detail if item['blind']])
                          for name in ('return_1','return_5','return_20','risk_1','risk_5','risk_20')}
        row['score']=np.mean(list(row['by_group'].values()))
        row['known']=np.mean([row['by_asset'][s] for s in KNOWN])
        row['seed_sd']=np.std(np.mean(hidden_seeds,axis=0))
        np.save(WORK/'summaries'/f'{t}-{i}.npy',np.array(cube))
    save(WORK/'summaries'/f'{t}-{i}.json',dict(row=row,detail=detail))

def totals(path,weight,current):
    t,i,c,s,f=path
    days,_,v=data_for(s,f,t)
    with np.load(financial_path(i,t,c,s,f,'market')) as archive:
        lo,hi=int(archive['begin']),int(archive['n'])
        labels=archive['labels']
    values=np.zeros((6,2))
    for z in labels:
        for j,h in enumerate(HORIZONS):
            for vol in (0,1):
                values[2*j+vol]+=loss_series(v,z,lo,hi,h,vol,weight,current).sum(axis=0)
    return 100*(1-values[:,0]/values[:,1]).mean()

def extra(job):
    t,i,c,s,f=job
    gain={}
    for weight,current in ((20,0),(100,0),(50,1)):
        gain[f'{weight}-{current}']=totals(job,weight,current)
    save(WORK/'extra'/f'{t}-{i}-{s}-{f}.json',gain)

def sensitivity(leaders):
    jobs=[(r['track'],r['id'],r['cfg'],s,f) for s in HIDDEN for f in PERIODS for r in leaders]
    (WORK/'extra').mkdir(exist_ok=True)
    run_pool(extra,jobs)
    out={}
    for r in leaders:
        items=[read(WORK/'extra'/f"{r['track']}-{r['id']}-{s}-{f}.json") for s in HIDDEN for f in PERIODS]
        out[f"{r['track']}-{r['id']}"]={k:np.mean([o[k] for o in items]) for k in items[0]}
    return out

def show(v,d=2):
    return f'{v:.{d}f}'

def speed_text(r):
    s=r['speed']
    return f"{int(s['obs_s']):,}"+' observations/s, P99 '+show(s['p99_ns']/1000,3)+' µs'

def top_label(title,r):
    return f"{title} · {r['name']} (#{r['id']})"

def findrow(rows,i):
    return next(r for r in rows if r['id']==i)

def detail_notes():
    return [
        'The study starts on January 1, 2023. December 12, 2026 was the last complete UTC day when the data were collected. We used all available observations in that period and left missing bars unfilled.',
        'The 24 US-listed ETFs cover equities, bonds, currencies and commodities. Closing prices come from Syncster through October 23, 2026 and Yahoo Finance thereafter. The New York session runs from 9:30 a.m. to 4 p.m., with a 1 p.m. close on short days. UNG prices reflect the one-for-four reverse split on January 24, 2024. The cryptoasset sample consists of six USDT spot pairs from Binance Public Data.',
        'When a session or bar is missing, the next return spans the two available closes. Elapsed time can exceed the nominal interval. The last hourly ETF bar covers 30 minutes on a normal trading day. The three-series track uses closing prices at timestamps shared by all three instruments.',
        'Development ended on May 14, 2025. Tuning ran from May 15, 2025 through February 26, 2026, followed by final evaluation. The 10 held-out instruments are '+', '.join(HIDDEN)+'. We exclude incomplete targets at the end of each series. Scores by asset class and frequency cover the held-out instruments.',
        'Detection settings maximize tuning F1 within the alarm budget. For regime models, strict qualification takes priority, followed by the criteria based on benchmarks within budget, then the alarm cap and coverage. Within each category, we choose the largest average CRPS reduction across four windows. A diagnostic result does not confer eligibility.',
        'When a series has alarms but no labeled changes, F1 and precision are zero. Cases with neither changes nor alarms are counted separately. All annotators must agree that a series has no changes for it to enter the unchanged-series statistics. The false alarm cap applies only to controlled noise trials.',
        'The warm-up period spans 64 observations. Each candidate has three configurations. Randomized methods run ten times and deterministic methods once. For configurations that do not qualify, market results are descriptive and the reasons for exclusion remain visible.',
        'We use controlled series, a deterministic selection from TSB-SEG and eligible TCPD series that permit redistribution. For an abrupt change, one alarm counts from the change through the next five observations, stopping before the next change. For gradual changes, delay starts at the end of the transition. The delay columns average the statistics across families.',
        'Regime identification requires at least 99% coverage, at most one false alarm per 1,000 stationary observations and a positive adjusted Rand index (ARI). F1 for changes, recurrence and novelty must each fall no more than 0.05 below the corresponding benchmark or exceed it. Eligibility is checked during tuning and final evaluation. Dedicated detectors must meet the coverage and alarm requirements.',
        'CRPS comparisons cover returns and volatility at horizons of 1, 5 and 20 observations, with a regularization weight of 50. Asset classes carry equal weight. Confirmation requires qualification, positive results in at least four classes and a simultaneous 95% lower confidence bound above a one-point advantage in both sets of 10,000 resamples, using average block lengths of 32 and 64 days.',
        'Annual scores use all available days for the 10 held-out instruments after the first 120 observations in 2023, with cumulative history. Targets crossing into the next year are excluded. Final volatility bands use the sum of the last 20 squared returns and terciles estimated before May 15, 2025 for each instrument and frequency. Only cells with positive benchmark error are included.',
        'Fragmentation measures the average number of distinct predicted labels per true episode. Confusion measures the average number of distinct true states associated with each predicted label.',
        'In the instrument and frequency breakdowns, durations in minutes include calendar gaps. Signal counts cover every run after warm-up. Historical throughput uses only inference time on the full data.',
        'The change detection ranking also includes regime models that independently meet the alarm criteria. For F1, we resample series families with replacement 10,000 times. The small number of families and uncertainty in the labels limit precision.',
        'We corrected implementation errors after the first evaluation and repeated the calculations. The results remain exploratory. Independent confirmation requires a fresh sample.',
        'Reported speed is median throughput over three passes of 20,000 SPY observations on the relevant track, with one CPU core per process on the same server. Per-observation timing is measured separately and includes clock reads. Memory is the peak for the process. Throughput on market history may differ.',
        'The results describe the implementations in the individual profiles, including simplified models and streaming adaptations. The study does not measure trading profitability or establish that the implementations reproduce the original papers in full.'
    ]

def main():
    global SIGNATURE,DURATIONS
    from run import fingerprint
    SIGNATURE=fingerprint()
    if read(RESULTS/'run.json')['signature']!=SIGNATURE:raise ValueError('Run inputs changed')
    qs=read(RESULTS/'qualification.json')
    cal=read(RESULTS/'calibration.json')
    periods.collect(qs,SIGNATURE)
    DURATIONS=duration_data()
    (WORK/'summaries').mkdir(exist_ok=True)
    run_pool(summary,[(q,cal[q['track']]) for q in qs])
    rows=[]; details=[]
    for q in qs:
        res=read(WORK/'summaries'/f"{q['track']}-{q['id']}.json")
        rows.append(res['row']);details.extend(res['detail'])
    write_csv('ranking.csv',({**r,**r['speed'],**r['metrics'],**r.get('by_year',{}),**r.get('by_volatility',{}),
                              **r['label_stats'],'reasons':', '.join(r['reasons'])} for r in rows),FIELDS)
    alarm_fields=('id','name','track','task','cfg','seeds','eligible','reasons','f1','f1_1','f1_20','precision','recall',
                  'false_rate','coverage','delay','delay95','obs_s','median_ns','p99_ns','peak_kb','Missed changes (%)',*EXTRA_FIELDS)
    write_csv('alarms.csv',({**r,**r['alarm'],**r['alarm']['metrics'],**r['alarm']['speed'],**r['alarm']['label_stats'],
                             'reasons':', '.join(r['alarm']['reasons'])} for r in rows),alarm_fields)
    write_csv('validation.csv',({'id':int(key),'name':METHODS[int(key)]['name'],'track':t,'cfg':option['cfg'],
                                 'selected':option['cfg']==opts[0]['cfg'],'violations':', '.join(option['violations']),
                                 'budget_gaps':', '.join(option['budget_gaps']),'mean':option['validation_score'],
                                 **dict(zip(('w1','w2','w3','w4'),option['window_scores'],strict=True))}
                                for t,section in cal.items() for key,opts in section['options'].items() if not detection(int(key))
                                for option in opts),('id','name','track','cfg','selected','violations','budget_gaps','w1','w2','w3','w4','mean'))
    write_csv('instruments.csv',details,tuple(next(x for x in details if 'score' in x)))
    verdict=[]; stats={};leaders=[]
    raters=agreement()
    save(RESULTS/'annotations.json',raters)
    passed=sum(r['eligible'] for r in rows if not r['control'] and r['task']=='state')
    detectors=sum(r['eligible'] for r in rows if not r['control'] and r['task']=='change')
    verdict.append('We evaluated all 504 regime configurations across four windows. Of the 168 regime models, '+str(passed)+' meet the strict criteria. Of the 72 dedicated detectors, '+str(detectors)+' meet the change detection thresholds.')
    if not passed:verdict.append('No regime model qualifies as a winner. The market ranking is descriptive.')
    otherwise=sum(r['task']=='state' and not r['control'] and r['alarm_pass'] for r in rows)
    verdict.append('The separate detection track also admits '+str(otherwise)+' regime models based on the configurations selected for alarms.')
    for track in ARM:
        pool=[r for r in rows if r['track']==track]
        alert=[{**r,**r['alarm']} for r in pool if not r['control'] and r['alarm_pass']]
        state=[r for r in pool if not r['control'] and r['task']=='state']
        qualified=[r for r in state if r['eligible']]
        candidates=[r for r in pool if r['task']=='state' and (not qualified or r['control'] or r['eligible'])]
        losses={r['id']:np.load(WORK/'summaries'/f"{track}-{r['id']}.npy") for r in candidates}
        rank=market_result(candidates,losses)
        alarm=detection_result(alert)
        budget_ids=[r['id'] for r in state if r['budget_eligible']]
        stats[track]=dict(market=rank,alarm=alarm,eligible_states=len(qualified),budget_states=budget_ids,
                          strict_controls=cal[track]['controls'],budget_controls=cal[track]['budget_controls'])
        if alarm:
            lead=findrow(alert,alarm['leader'])
            text=top_label('Change detection, '+TRACK_NAMES[track].lower(),lead)+', F1 '+show(lead['metrics']['f1'],4)+', '+speed_text(lead)+'.'
            if not alarm['separated']:text+=' The lead over the next group is inconclusive.'
            near=findrow(alert,alarm['fastest_near'])
            text+=' The leader changes in '+str(alarm['flips'])+' of '+str(len(alarm['families']))+' comparisons that omit one family at a time.'
            if near['id']!=lead['id']:
                text+=' Among methods within 0.01 F1 of the leader with no statistically clear separation, '+near['name']+' is fastest, with an F1 of '+show(near['metrics']['f1'],4)+' and '+speed_text(near)+'.'
            verdict.append(text)
        if track=='e':
            verdict.append('The only candidate for time between price changes did not qualify.' if not qualified else 'Only one candidate entered the track for time between price changes.')
            continue
        lead=max(qualified or state,key=lambda r:r['score'])
        leaders.append(lead)
        title='Confirmed winner' if rank['confirmed'] else 'Highest candidate score'
        text=top_label(title+', '+TRACK_NAMES[track].lower(),lead)+', CRPS reduction '+show(lead['score'],3)+'%, '+speed_text(lead)+'.'
        text+=' It recorded '+show(lead['metrics']['false_rate'],2)+' false alarms per 1,000 stationary observations against a cap of one.'
        baseline=max((r for r in pool if r['control']),key=lambda r:r['score'])
        text+=' The best benchmark, '+baseline['name']+', scored '+show(baseline['score'],3)+'%.'
        if qualified and not rank['confirmed']:text+=' The criteria for a single winner were not met.'
        verdict.append(text)
    model=findrow(rows,1)
    direction='increased' if model['score']<0 else 'decreased'
    im=model['alarm']
    verdict.append('iHMM · The detection configuration recorded an F1 of '+show(im['metrics']['f1'],4)+', '+show(im['metrics']['false_rate'],2)+' false alarms per 1,000 noise observations and '+speed_text(im)+'. The regime configuration recorded an F1 of '+show(model['metrics']['f1'],4)+', and CRPS '+direction+' by '+show(abs(model['score']),3)+'% relative to the pooled history.')
    print('Summary',verdict,flush=True)
    if all(r['id']!=model['id'] for r in leaders):leaders.append(model)
    stats['sensitivity']=sensitivity(leaders)
    stats['controls_precision']=control_precision(SIGNATURE)
    notes=detail_notes()
    notes.append('F1 determines the separate detection ranking, with no minimum score required. F1 on labeled series does not measure trading profitability. F1, precision and recall are averaged separately across series, initializations and families.')
    for t in ('u','m'):
        limits={p:{k:max(0.,read_quality(i,t,1,p)['metrics'][k]-.05) for k,i in cal[t]['controls'].items()} for p in ('dev','final')}
        stats[t]['minimum_f1']=limits
        for phase,name in (('dev','tuning'),('final','final evaluation')):
            v=limits[phase]
            notes.append(TRACK_NAMES[t]+' · Minimum F1 scores for regime models during '+name+' are '+show(v['f1'],4)+' for changes, '+show(v['recurrence'],4)+' for recurrence and '+show(v['novelty'],4)+' for novelty. Coverage, ARI and the alarm cap also apply.')
        ids=stats[t]['budget_states']
        ref_ids=set(cal[t]['controls'].values())
        for ref_id in sorted(ref_ids):
            ref=next(r for r in rows if r['track']==t and r['id']==ref_id)
            notes.append(TRACK_NAMES[t]+' · '+ref['name']+' was used to set strict thresholds during tuning. In the final evaluation it produced '+show(ref['metrics']['false_rate'],2)+' false alarms per 1,000 noise observations.')
        names=', '.join(METHODS[i]['name'] for i in sorted(set(cal[t]['budget_controls'].values())))
        notes.append(TRACK_NAMES[t]+' · The comparison under the same alarm cap uses '+names+
                     '. Models meeting the additional thresholds in both stages · '+(', '.join(METHODS[i]['name'] for i in ids) if ids else 'none')+'. A constant benchmark scores zero F1 for changes and novelty. This weak criterion leaves strict qualification unchanged.')
    if raters['pairwise_f1'] is not None:
        notes.append('Mean agreement between TCPD annotators was F1 '+show(raters['pairwise_f1'],3)+' across '+str(raters['series_with_pairs'])+' series with scorable pairs, using a symmetric tolerance of five observations.')
    notes.append('The retrospective precision estimate uses only the three benchmarks and the 20 known instruments during tuning. It measures the HMM advantage over the pooled history and assumes uncertainty falls in proportion to the inverse square root of the number of days. It does not estimate statistical power for the comparison across all candidates.')
    for t in ('u','m'):
        estimate=max(stats['controls_precision'][t].values(),key=lambda d:d['days80_approx'])
        notes.append(TRACK_NAMES[t]+' · For a true difference one point above the threshold, estimated power for the benchmarks is '+show(100*estimate['power_one_point'],1)+'% over '+str(estimate['days'])+' days. The estimate for 80% power is approximately '+str(estimate['days80_approx'])+' days, using the more conservative duration from the 32-day and 64-day block estimates.')
        result=stats[t]['alarm']
        if not result or not result['against']:continue
        rival=result['against'][0]
        notes.append(TRACK_NAMES[t]+' · The F1 gap between the top two methods is '+show(rival['difference'],5)+', with a simultaneous 95% confidence interval from '+show(rival['lower'],4)+' to '+show(rival['upper'],4)+'.')
    quiet=[r['name'] for r in rows if r['task']=='change' and not r['transitions']]
    if quiet:notes.append('Detectors with no alarms over the entire market history · '+', '.join(quiet)+'. Change detection eligibility is based on labeled series and stationary noise.')
    for r in leaders:
        a=stats['sensitivity'][f"{r['track']}-{r['id']}"]
        notes.append(f"{r['name']} · CRPS reductions at regularization weights of 20 and 100 were {show(a['20-0'],3)}% and {show(a['100-0'],3)}%, respectively. Including the current episode gave {show(a['50-1'],3)}%.")
    save(RESULTS/'statistics.json',stats)
    data=clean(dict(rows=rows,verdict=verdict,notes=notes,coverage=SOURCES))
    save(RESULTS/'report.json',data)
    render(data,RESULTS/'report.html')
    print('Report ready',flush=True)

if __name__=='__main__':main()
