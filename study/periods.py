from functools import lru_cache
import hashlib
import os
from pathlib import Path
import numpy as np
from run import WORK, CUTS, SOURCES, HORIZONS, data_for, financial_path, loss_series, run_pool, seeds, detection

WINDOW=120
YEARS=tuple(str(y) for y in range(2023,2027))
LEVELS=('Low','Medium','High')
FOLDER=WORK/'periods'


@lru_cache(maxsize=3)
def calendar(sym,freq,track):
    times,_,v=data_for(sym,freq,track)
    boundaries=np.searchsorted(times,np.array([year+'-01-01' for year in YEARS],dtype='datetime64[s]').astype('int64'))
    boundaries=np.r_[WINDOW,boundaries[1:],len(v)]
    dates=np.searchsorted(times,CUTS)
    total=np.cumsum(np.r_[0.,v*v])
    trailing=total[20:]-total[:-20]
    thresholds=np.quantile(trailing[:dates[0]-19],(1/3,2/3))
    bucket=np.searchsorted(thresholds,trailing[dates[1]-19:])
    return v,boundaries,dates[1],bucket


def period_path(track,i,c,s,f):
    return FOLDER/f'{track}-{i}-{c}-{s}-{f}.npy'


def measure(batch):
    for track,i,c,s,f in batch:
        output=period_path(track,i,c,s,f)
        if output.exists():continue
        v,bounds,cut,bucket=calendar(s,f,track)
        with np.load(financial_path(i,track,c,s,f,'market')) as archive:
            if archive['signature'].item()!=SIGNATURE:raise ValueError((s,i,'Cache identity'))
            labels=archive['labels']
        score=np.zeros((7,6,2))
        for z in labels:
            for j,h in enumerate(HORIZONS):
                for vol in (0,1):
                    loss=loss_series(v,z,WINDOW,len(v),h,vol)
                    sub=score[:,2*j+vol]
                    for p,(left,right) in enumerate(zip(bounds,bounds[1:])):
                        sub[p]+=loss[left-WINDOW:right-WINDOW-h].sum(axis=0)
                    for col in (0,1):
                        sub[4:,col]+=np.bincount(bucket,weights=loss[cut-WINDOW:,col],minlength=3)
        temp=output.with_suffix(f'.{os.getpid()}.partial.npy')
        np.save(temp,score/len(labels))
        temp.replace(output)


def collect(entries,signature):
    global FOLDER,SIGNATURE
    SIGNATURE=signature
    digest=hashlib.md5(Path(__file__).read_bytes()).hexdigest()
    FOLDER=WORK/'periods'/SIGNATURE/digest
    FOLDER.mkdir(parents=True,exist_ok=True)
    jobs=[]
    for src in SOURCES:
        if not src['blind']:continue
        for t in ('u','m','e'):
            chunk=[]
            cost=0
            for q in entries:
                i=q['id']
                if q['track']!=t or detection(i):continue
                args=t,i,q['cfg'],src['symbol'],src['freq']
                if period_path(*args).exists():continue
                chunk.append(args)
                cost+=len(seeds(i))*src['n']
                if cost>=4200000:
                    jobs.append((cost,chunk))
                    chunk=[]
                    cost=0
            if chunk:jobs.append((cost,chunk))
    if jobs:run_pool(measure,[batch for _,batch in sorted(jobs,reverse=True)])


def profile(t,i,c):
    totals=np.stack([np.load(period_path(t,i,c,src['symbol'],src['freq'])) for src in SOURCES if src['blind']])
    denominator=totals[:,:,:,1]
    ratios=np.divide(totals[:,:,:,0],denominator,out=np.full_like(denominator,np.nan),where=denominator>0)
    if not np.isfinite(ratios[:,:4]).all():raise ValueError((t,i,'Partial calendar'))
    values=100*(1-np.nanmean(ratios,axis=(0,2)))
    counts=np.sum(denominator>0,axis=(0,2))
    return dict(by_year=dict(zip(YEARS,values[:4])),by_volatility=dict(zip(LEVELS,values[4:])),
                volatility_cells=dict(zip(LEVELS,counts[4:])))
