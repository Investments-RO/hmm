from pathlib import Path
import hashlib
import inspect
import time

import numpy as np

import run
from quality import WARM, alarm_indices
from run import (ARM, CAL_DAYS, CUTS, DAYS, END, HORIZONS, IDS, MARKETS, METHODS, PERIODS, RESULTS, START,
                 VARIANTS, WORK, arm, batches, control, data_for, detection, financial_path, infer, loss_series,
                 run_pool, save, seeds, speed, validation_scores)
from analysis import FIRST, market_result, read, show, write_csv


UNIVERSE=[r for r in run.SOURCES if r['group']!='Cryptoassets']
HIDDEN=list(dict.fromkeys(r['symbol'] for r in UNIVERSE if r['blind']))
KNOWN=list(dict.fromkeys(r['symbol'] for r in UNIVERSE if not r['blind']))
CLASSES={g:syms for g,syms in MARKETS.items() if g!='Cryptoassets'}
ENTRY=[(i,t) for i in IDS for t in (ARM if control(i) else [arm(i)])]


def points(v,z,lo,hi,days,phase):
    segment=np.cumsum(z==1,dtype=np.int32)
    losses=np.zeros((6,DAYS,2))
    for j,h in enumerate(HORIZONS):
        for vol in (0,1):
            values=loss_series(v,segment,lo,hi,h,vol,50,1)
            if phase=='tuning':
                for bound in np.searchsorted(days,CAL_DAYS[1:-1]):
                    values[max(0,bound-h):bound]=0
            for col in (0,1):
                losses[2*j+vol,:,col]=np.bincount(days,weights=values[:,col],minlength=DAYS)
    return losses


def alarm_path(i,t,c,s,f,phase):
    return ROOT/f'{phase}-{t}-{i}-{c}-{s}-{f}.npz'


def alarm_batch(job):
    t,s,f,phase,entries=job
    times,x,v=data_for(s,f,t)
    lo,hi=np.searchsorted(times,CUTS if phase=='tuning' else (CUTS[1],END))
    x=x[:hi];v=v[:hi]
    days=(times[lo:hi]-START)//86400
    for i,c in entries:
        dest=alarm_path(i,t,c,s,f,phase)
        if dest.exists():continue
        loss=np.zeros((6,DAYS,2))
        elapsed=0
        count=0
        predictions=[]
        for seed in seeds(i):
            start=time.perf_counter_ns()
            z=infer(i,x,c,seed)
            elapsed+=time.perf_counter_ns()-start
            if phase=='market':predictions.append(z)
            count+=len(alarm_indices(z,True))
            loss+=points(v,z,lo,hi,days,phase)
        stage=dest.with_suffix('.partial.npz')
        np.savez_compressed(stage,loss=loss/len(seeds(i)),elapsed=elapsed,n=hi,alarms=count,
                            labels=np.asarray(predictions,dtype=np.int32),signature=run.SIGNATURE)
        stage.replace(dest)


def alarm_jobs(configs,phase):
    jobs=[]
    for src in UNIVERSE:
        if phase=='tuning' and src['blind']:continue
        for t in ('u','m'):
            group=[]
            cost=0
            for i,track,c in configs:
                if track!=t:continue
                group.append((i,c))
                cost+=len(seeds(i))*src['n']
                if cost>=700000:
                    jobs.append((cost,(t,src['symbol'],src['freq'],phase,group)))
                    group=[];cost=0
            if group:jobs.append((cost,(t,src['symbol'],src['freq'],phase,group)))
    run_pool(alarm_batch,[job for _,job in sorted(jobs,reverse=True)])


def prepare():
    global ROOT
    if len(KNOWN)!=16 or len(HIDDEN)!=8 or len(UNIVERSE)!=72 or set(KNOWN)&set(HIDDEN):
        raise ValueError('Incomplete ETF universe')
    run.SOURCES=UNIVERSE
    run.SIGNATURE=run.fingerprint()
    key=hashlib.md5((inspect.getsource(points)+inspect.getsource(alarm_batch)).encode()).hexdigest()
    ROOT=WORK/'etf'/run.SIGNATURE/key
    for folder in (ROOT,RESULTS,WORK/'tuning',WORK/'market',WORK/'speed'):
        folder.mkdir(exist_ok=True,parents=True)


def alarm_windows(i,t,c):
    daily=[]
    for src in UNIVERSE:
        if src['blind']:continue
        with np.load(alarm_path(i,t,c,src['symbol'],src['freq'],'tuning')) as item:
            daily.append(item['loss'][:,CAL_DAYS[0]:CAL_DAYS[-1]])
    sums=np.add.reduceat(np.asarray(daily),CAL_DAYS[:-1]-CAL_DAYS[0],axis=2)
    if not np.isfinite(sums).all() or np.any(sums[...,1]<=0):raise ValueError((i,c,'Missing calibration'))
    return 100*(1-(sums[...,0]/sums[...,1]).mean(axis=(0,1)))


def choices(job):
    i,t=job
    scores=alarm_windows if detection(i) else validation_scores
    menu=[]
    for cfg in ([1] if control(i) else range(3)):
        values=scores(i,t,cfg)
        menu.append(dict(id=i,track=t,cfg=cfg,mean=float(values.mean()),windows=values.tolist()))
    menu.sort(key=lambda a:(-a['mean'],abs(a['cfg']-1)))
    save(ROOT/f'{t}-{i}.json',menu)


def select():
    configs=[(i,t,cfg) for i,t in ENTRY if not detection(i) for cfg in ([1] if control(i) else range(3))]
    run_pool(run.financial,batches(configs,'tuning'))
    alarm_jobs([(i,t,c) for i,t in ENTRY if detection(i) for c in range(3)],'tuning')
    run_pool(choices,ENTRY)
    menus=[read(ROOT/f'{t}-{i}.json') for i,t in ENTRY]
    save(RESULTS/'etf_selection.json',menus)
    return [menu[0] for menu in menus]


def final_replay(picked):
    keys=[(r['id'],r['track'],r['cfg']) for r in picked]
    run_pool(run.financial,batches([j for j in keys if not detection(j[0])],'market'))
    alarm_jobs([j for j in keys if detection(j[0])],'market')
    run_pool(speed,keys)


def summarize(pick):
    i,t,c=pick['id'],pick['track'],pick['cfg']
    cube=[]
    observations=elapsed=count=exposure=0
    cells={}
    for src in UNIVERSE:
        s,f=src['symbol'],src['freq']
        path=(alarm_path if detection(i) else financial_path)(i,t,c,s,f,'market')
        with np.load(path) as a:
            n=int(a['n'])
            if a['signature'].item()!=run.SIGNATURE:raise ValueError((s,i,'Cache identity'))
            if detection(i):
                elapsed+=int(a['elapsed'])
                count+=int(a['alarms'])
            else:
                elapsed+=int(a['ns'].sum())
                count+=sum(len(alarm_indices(z,False)) for z in a['labels'])
            observations+=len(seeds(i))*n
            exposure+=len(seeds(i))*(n-WARM)
            if not src['blind']:continue
            loss=a['loss'][:,FIRST:,:]
            totals=loss.sum(axis=1)
            if not np.isfinite(totals).all() or np.any(totals[:,1]<=0):raise ValueError((i,s,f))
            cells.setdefault(s,{})[f]=float(100*(1-(totals[:,0]/totals[:,1]).mean()))
            cube.extend(loss)
    asset={s:np.mean(list(v.values())) for s,v in cells.items()}
    row={**METHODS[i],'variant':VARIANTS[i],'track':t,'cfg':c,'control':control(i),
         'validation_score':pick['mean'],'window_scores':pick['windows'],'by_asset':asset,'by_cell':cells,
         'by_freq':{f:np.mean([cells[s][f] for s in HIDDEN]) for f in PERIODS},
         'by_group':{g:np.mean([asset[s] for s in HIDDEN if s in syms]) for g,syms in CLASSES.items()},
         'positive_assets':sum(v>0 for v in asset.values()),
         'without_asset':{s:np.mean([v for k,v in asset.items() if k!=s]) for s in HIDDEN},
         'score':np.mean(list(asset.values())),'speed':read(WORK/'speed'/f'{t}-{i}-{c}.json'),
         'history_obs_s':1.e9*observations/elapsed,'alarms_1000':1000.*count/exposure,
         'observations':observations,'transitions':count,'eligible':True}
    np.save(ROOT/f'{t}-{i}-loss.npy',np.array(cube))
    save(ROOT/f'{t}-{i}-summary.json',row)


def compare(rows):
    results={}
    for t in ARM:
        for task in ('state','change'):
            group=[r for r in rows if r['track']==t and r['task']==task]
            if not group:continue
            group.sort(key=lambda r:(-r['score'],r['id']))
            for position,r in enumerate(group,1):r['rank']=position
            losses={r['id']:np.load(ROOT/f"{t}-{r['id']}-loss.npy") for r in group}
            stats=market_result(group,losses)
            if not np.isclose(stats[32]['value'],group[0]['score'],atol=1.e-9):raise ValueError((t,task,'Rank mismatch'))
            omitted={s:max(group,key=lambda r:r['without_asset'][s])['id'] for s in HIDDEN}
            stats['leave_asset_out']=omitted
            stats['stable_assets']=all(i==group[0]['id'] for i in omitted.values())
            stats['confirmed']=bool(stats['confirmed'] and stats['stable_assets'] and group[0]['score']>0)
            results[t+'-'+task]=stats
            print(t,task,[(r['id'],round(r['score'],5),r['positive_assets']) for r in group[:3]],omitted,flush=True)
    return results


def describe(rows,results):
    group=sorted([r for r in rows if r['track']=='u' and r['task']=='state'],key=lambda r:r['rank'])
    first,second=group[:2]
    base=next(r for r in group if r['id']==1)
    top=results['u-state']
    adverse=min(HIDDEN,key=first['without_asset'].get)
    other=next(r for r in group if r['id']==top['leave_asset_out'][adverse])
    paired=next(a for a in top[32]['against'] if a['id']==second['id'])
    performance=next(r for r in rows if r['track']=='u' and r['task']=='change' and r['rank']==1)
    ed=next(r for r in rows if r['id']==223)
    verdict=[
        first['name']+' leads the single-series regime ranking with a '+show(first['score'],3)+'% reduction in CRPS and positive scores on '+str(first['positive_assets'])+' of 8 ETFs. '+second['name']+' scored '+show(second['score'],3)+'%, and iHMM scored '+show(base['score'],3)+'%.',
        'Across the full history, '+first['name']+' processed '+show(first['history_obs_s']/1e6,2)+' million observations per second and '+second['name']+' processed '+show(second['history_obs_s']/1e6,2)+' million. '+second['name']+' reduced error on '+str(second['positive_assets'])+' of 8 ETFs.',
        'Excluding '+adverse+' puts the score for '+first['name']+' at '+show(first['without_asset'][adverse],3)+'%. The top spot goes to '+other['name']+'.',
        'The gap between the top two methods is '+show(paired['difference'],3)+' percentage points. With a mean block length of 32 days, the simultaneous 95% confidence interval runs from '+show(paired['lower'],3)+' to '+show(paired['upper'],3)+' percentage points.'+
        (' The statistical criteria are met.' if top['confirmed'] else ' The comparison does not establish a stable statistical lead.'),
        'For single-series alarms, '+performance['name']+' leads with '+show(performance['score'],3)+'%. E-Divisive ranks '+str(ed['rank'])+' out of 57. These methods detect changes without identifying recurring regimes.']
    notes=[
        'The available market history runs from January 1, 2023 through December 12, 2026 UTC, at five-minute, hourly and daily frequencies. The sample contains 24 US-listed ETFs. Selection, ranking and tie-breaking use no external labels or simulations.',
        'The 390 HYG sessions through July 23, 2024 come from the ggaddam/OHLCV-1m archive. For every ETF, we check the final intraday quote of each available session against the Yahoo Finance daily close, allowing a 1% difference.',
        'Tuning uses '+', '.join(KNOWN)+'. We select the best of three configurations by average relative CRPS performance across four windows from May 15, 2025 through February 26, 2026. Ties favor the middle setting. Earlier data provide the initial history.',
        'The ranking covers '+', '.join(HIDDEN)+' from February 27, 2026 through the last available session. The 144 combinations of instrument, frequency, horizon and target receive equal weight. Only incomplete targets at the end of each series are excluded.',
        'Regime models use observed outcomes from earlier episodes of the same state. Detectors use only outcomes whose forecast horizons have elapsed in the most recent segment. Both estimates incorporate the equivalent of 50 observations from the pooled history. The two rankings answer different questions.',
        'The targets are cumulative log return and the square root of the sum of squared returns over 1, 5 and 20 observations. Each observation is an available bar, so elapsed time may exceed the nominal interval.',
        'Alarms per 1,000 observations measure signal frequency after warm-up. Market data lack the labels needed to estimate F1 or false alarms. We report speed on 20,000 SPY observations separately from throughput across all runs on the 24 ETFs.',
        'We draw 10,000 shared calendar resamples with average block lengths of 32 and 64 days. A clear lead requires a simultaneous lower confidence bound above one point in both calculations, positive scores in all four asset classes and the same leader when each ETF and each asset class is omitted in turn.',
        'These implementations are online adaptations. The results are exploratory because the broader comparison already covered this period. Independent confirmation requires fresh data.']
    return verdict,notes


def publish(picked):
    from report import render_etf
    run_pool(summarize,picked)
    rows=[read(ROOT/f'{t}-{i}-summary.json') for i,t in ENTRY]
    if len(rows)!=len(ENTRY) or any(set(row['by_asset'])!=set(HIDDEN) for row in rows):
        raise ValueError('Incomplete ETF results')
    results=compare(rows)
    verdict,notes=describe(rows,results)
    rows.sort(key=lambda r:(ARM.index(r['track']),r['task']!='state',r['rank']))
    data=run.clean(dict(verdict=verdict,notes=notes,rows=rows,hidden=HIDDEN,known=KNOWN))
    save(RESULTS/'etf.json',data)
    save(RESULTS/'etf_statistics.json',results)
    fields=('rank','id','name','task','track','control','cfg','score','validation_score','positive_assets',
            'obs_s','p99_ns','history_obs_s','alarms_1000','observations','transitions',*HIDDEN,*PERIODS,*CLASSES)
    write_csv('etf.csv',({**r,**r['speed'],**r['by_asset'],**r['by_freq'],**r['by_group']} for r in rows),fields)
    render_etf(data,RESULTS/'etf.html')
    print('ETF report ready',flush=True)


def main():
    prepare()
    picked=select()
    final_replay(picked)
    publish(picked)


if __name__=='__main__':main()
