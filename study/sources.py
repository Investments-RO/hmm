from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
from pathlib import Path
from urllib.parse import quote
from urllib.request import Request, urlopen
import hashlib
import json
import time
from zoneinfo import ZoneInfo
from zipfile import ZipFile
from io import BytesIO
import numpy as np
import pyarrow.parquet as pq

WORK = Path('.work')
DATA = WORK / 'sources'
TSB = 'https://raw.githubusercontent.com/fchavelli/TSB-SEG/fe31fe08a313a8d853fa45584bce4df63758bc0c/data/registry.json'
TCPD = 'https://raw.githubusercontent.com/alan-turing-institute/TCPD/e8f19a3635e3b7f1a8aff59ce7f4d9bea17525c0/'
TAGS = ('mocap','skab','actrectut','pump','tssb')
MARKETS = {
    'Equities': ['SPY','QQQ','EWG','EWJ','EWU','EWZ'],
    'Bonds': ['SHY','IEF','TLT','LQD','HYG','TIP'],
    'Currencies': ['FXE','FXB','FXY','FXF','FXC','FXA'],
    'Commodities': ['GLD','SLV','USO','UNG','DBA','CPER'],
    'Cryptoassets': ['BTCUSDT','ETHUSDT','LTCUSDT','XRPUSDT','ADAUSDT','DOGEUSDT']
}
START = 1672531200
END = int(datetime(2026,12,13,tzinfo=timezone.utc).timestamp())
CUTS = [START + int((END-START)*f/86400)*86400 for f in (0.6,0.8)]
PERIODS={'5m':300,'60m':3600,'1d':86400}
HISTORY = 'https://huggingface.co/datasets/syncster-data/historical-market-data/resolve/eff0dac55d843b3b83caec819efa213021a3e3e5/data/stocks/1m/'
SWITCH = int(datetime(2026,10,26,tzinfo=timezone.utc).timestamp())
HYG_SWITCH = int(datetime(2024,7,24,tzinfo=timezone.utc).timestamp())
HYG_DATA = 'https://huggingface.co/datasets/ggaddam/OHLCV-1m/resolve/ef1551b11d8ee3e35c7521cf36deee155b43e77d/data/'
HYG_FILES = [f'ohlcv_{year}-{month:02d}.parquet' for year in (2023,2024) for month in range(1,13 if year==2023 else 8)]

CLOSED = frozenset("""
2023-01-02 2023-01-16 2023-02-20 2023-04-07 2023-05-29 2023-06-19 2023-07-04 2023-09-04 2023-11-23 2023-12-25
2024-01-01 2024-01-15 2024-02-19 2024-03-29 2024-05-27 2024-06-19 2024-07-04 2024-09-02 2024-11-28 2024-12-25
2025-01-01 2025-01-09 2025-01-20 2025-02-17 2025-04-18 2025-05-26 2025-06-19 2025-07-04 2025-09-01 2025-11-27 2025-12-25
2026-01-01 2026-01-19 2026-02-16 2026-04-03 2026-05-25 2026-06-19 2026-07-03 2026-09-07 2026-11-26
""".split())
SHORT = frozenset("""
2023-07-03 2023-11-24 2024-07-03 2024-11-29 2024-12-24
2025-07-03 2025-11-28 2025-12-24 2026-11-27
""".split())


def session_bounds(day):
    noon=datetime.fromtimestamp(int(day*86400+43200),ZoneInfo('America/New_York'))
    date=noon.date().isoformat()
    first=int(noon.replace(hour=9,minute=30).timestamp())
    if noon.weekday()>=5 or date in CLOSED:return first,first
    return first,int(noon.replace(hour=13 if date in SHORT else 16).timestamp())


def request(url, name, size=None):
    target = DATA / name
    if not target.exists():
        for attempt in range(4):
            try:
                with urlopen(Request(url, headers={'User-Agent':'Mozilla/5.0'}),timeout=90) as f:
                    data = f.read()
                if size is not None and size != len(data):
                    raise ValueError(f'Incomplete download {name}')
                if name.endswith('.json'):
                    json.loads(data)
                stage = target.with_suffix('.part')
                stage.write_bytes(data)
                stage.replace(target)
                break
            except (OSError,ValueError):
                if attempt == 3:
                    raise
                time.sleep(2**attempt)
    if size is not None and target.stat().st_size != size:
        raise ValueError(name)
    return target

def crypto_paths(symbol):
    for year in range(2023,2027):
        for month in range(1,13 if year<2026 else 12):
            yield 'monthly', f'{symbol}-5m-{year}-{month:02d}.zip'
    for d in range(1,13):
        yield 'daily', f'{symbol}-5m-2026-12-{d:02d}.zip'

def fetch_crypto(item):
    symbol,kind,name = item
    request(f'https://data.binance.vision/data/spot/{kind}/klines/{symbol}/5m/{name}',name)

def fetch_etf(symbol):
    request(f'{HISTORY}{symbol[0]}/{symbol}.parquet',symbol+'.parquet')
    for start,interval,suffix in ((SWITCH,'5m','tail'),(START,'1d','daily')):
        url = (f'https://query1.finance.yahoo.com/v8/finance/chart/{quote(symbol,safe="")}'
               f'?period1={start}&period2={END}&interval={interval}&includePrePost=false&events=div%2Csplits')
        request(url,f'{symbol}-{suffix}.json')
    if symbol=='HYG':
        for name in HYG_FILES:request(HYG_DATA+name,name)

def get_sources():
    DATA.mkdir(parents=True,exist_ok=True)
    reg = json.loads(request(TSB,'registry.json').read_bytes())
    for name in TAGS:
        spec = reg[name]
        file = f'data/{name}.parquet'
        url = f"https://huggingface.co/datasets/{spec['repo']}/resolve/{spec['revision']}/{file}"
        request(url, name+'.parquet',spec['files'][file]['bytes'])
    tcp = json.loads(request(TCPD+'annotations.json','annotations.json').read_bytes())
    tree = json.loads(request('https://api.github.com/repos/alan-turing-institute/TCPD/git/trees/e8f19a3635e3b7f1a8aff59ce7f4d9bea17525c0?recursive=1','tree.json').read_bytes())
    names = {p['path'] for p in tree['tree']}
    with ThreadPoolExecutor(4) as pool:
        paths = [f'datasets/{s}/{s}.json' for s in tcp if f'datasets/{s}/{s}.json' in names]
        list(pool.map(lambda p:request(TCPD+p,'tcp-'+p.split('/')[-1]),paths))
    print('TSB-SEG',len(TAGS),'TCPD',len(paths),flush=True)
    with ThreadPoolExecutor(5) as pool:
        list(pool.map(fetch_etf,[s for group in list(MARKETS.values())[:4] for s in group]))
        print('ETF 24',flush=True)
        list(pool.map(fetch_crypto,[(s,k,f) for s in MARKETS['Cryptoassets'] for k,f in crypto_paths(s)]))
    print('Crypto 6',flush=True)
    manifest = {f.name:hashlib.md5(f.read_bytes()).hexdigest() for f in sorted(DATA.iterdir()) if f.is_file() and not f.name.endswith(('_5m.json','_60m.json','_1d.json'))}
    (WORK/'sources.json').write_text(json.dumps(manifest,indent=2))

def crypto(symbol):
    blocks=[]
    for _,name in crypto_paths(symbol):
        with ZipFile(DATA / name) as z:
            a = np.loadtxt(BytesIO(z.read(name[:-3]+'csv')),delimiter=',',usecols=(0,4))
        stamps=a[:,0].astype(np.int64)
        blocks.append((stamps//(1000000 if stamps[0]>10**14 else 1000),a[:,1]))
    return tuple(np.concatenate(x) for x in zip(*blocks))

def check_closes(symbol,t,p):
    daily=json.loads((DATA/(symbol+'-daily.json')).read_bytes())['chart']['result'][0]
    days=np.asarray(daily['timestamp'],dtype=np.int64)//86400
    prices=np.asarray(daily['indicators']['quote'][0]['close'],dtype=float)
    if daily['meta']['symbol']!=symbol or np.any(np.diff(days)<=0):
        raise ValueError(f'Invalid daily reference {symbol}')
    last=np.flatnonzero(np.r_[np.diff(t//86400)!=0,True])
    sessions=t[last]//86400
    pos=np.searchsorted(days,sessions)
    if np.any(pos==len(days)) or np.any(days[pos]!=sessions):
        raise ValueError(f'Unmatched daily reference {symbol}')
    ref=prices[pos]
    bad=np.flatnonzero(~np.isfinite(ref) | (ref<=0) | (np.abs(p[last]-ref)>.01*ref))
    if len(bad):
        j=bad[0]
        date=datetime.fromtimestamp(int(sessions[j])*86400,timezone.utc).date()
        raise ValueError(f'Inconsistent close {symbol} {date} {p[last[j]]} vs {ref[j]}')

def etf(symbol):
    f=pq.read_table(DATA/(symbol+'.parquet'),columns=['ts','close'])
    t=f['ts'].to_numpy().astype('datetime64[s]').astype('int64')
    p=f['close'].to_numpy()
    a=(t>=START)&(t<SWITCH)
    tail=json.loads((DATA/(symbol+'-tail.json')).read_bytes())['chart']['result'][0]
    if tail['meta']['symbol']!=symbol:raise ValueError(f'Invalid intraday symbol {symbol}')
    t=np.r_[t[a],np.array(tail['timestamp'],dtype=np.int64)]
    p=np.r_[p[a],np.array(tail['indicators']['quote'][0]['close'],dtype=float)]
    if symbol=='HYG':
        parts=[pq.read_table(DATA/name,columns=['timestamp','close'],filters=[('ticker','=','HYG')]) for name in HYG_FILES]
        stamps=np.concatenate([f['timestamp'].to_numpy().astype('datetime64[s]').astype('int64') for f in parts])
        prices=np.concatenate([f['close'].to_numpy() for f in parts])
        idx=np.argsort(stamps,kind='stable')
        idx=idx[(stamps[idx]>=START)&(stamps[idx]<HYG_SWITCH)]
        idx=idx[np.r_[np.diff(stamps[idx])!=0,True]]
        later=t>=HYG_SWITCH
        t=np.r_[stamps[idx],t[later]]
        p=np.r_[prices[idx],p[later]]
    if symbol=='UNG':
        p[t<1706054400]*=4
    days,inv=np.unique(t//86400,return_inverse=True)
    first,last=np.asarray([session_bounds(day) for day in days]).T
    keep=(t>=first[inv])&(t<last[inv])&(t>=START)&(t<END)&np.isfinite(p)&(p>0)
    t,p=t[keep],p[keep]
    if symbol=='HYG' and len(np.unique(t[t<HYG_SWITCH]//86400))!=390:
        raise ValueError('Incomplete HYG history')
    check_closes(symbol,t,p)
    return t,p,last[inv[keep]]

def prepare():
    root=WORK/'prices'
    root.mkdir(exist_ok=True)
    report=[]
    for group,syms in MARKETS.items():
        for i,sym in enumerate(syms):
            digital=group=='Cryptoassets'
            if digital:
                t,p=crypto(sym)
            else:
                t,p,session_end=etf(sym)
            if np.any(np.diff(t)<=0) or not np.isfinite(p).all() or p.min()<=0:
                raise ValueError(f'Corrupt series {sym}')
            for freq,seconds in PERIODS.items():
                offset=1800 if not digital and seconds==3600 else 0
                buckets=(t-offset)//seconds
                idx=np.flatnonzero(np.r_[np.diff(buckets)!=0,True])
                close=p[idx]
                stamps=(buckets[idx]+1)*seconds+offset
                if not digital:
                    stamps=np.minimum(stamps,session_end[idx])
                changes=np.diff(np.log(close))
                labels=stamps[1:]-1
                if np.any(np.diff(labels)<=0) or not np.isfinite(changes).all():
                    raise ValueError(f'Invalid observations {sym} {freq}')
                if len(changes)<300 or t[0]>START+7*86400 or t[-1]<END-7*86400:
                    raise ValueError(f'Insufficient history {sym}')
                np.savez(root/f'{sym}-{freq}.npz',time=labels,x=changes)
                report.append(dict(symbol=sym,group=group,blind=i>=4,freq=freq,n=len(changes),
                                   first=int(labels[0]),last=int(labels[-1]),days=len(np.unique(labels//86400)),
                                   max_gap_hours=round(float(np.max(np.diff(labels)))/3600,2),
                                   max_abs_return=float(np.max(abs(changes)))))
            print(sym, len(t), report[-1]['days'],report[-1]['max_gap_hours'], flush=True)
    (WORK/'coverage.json').write_text(json.dumps(report,ensure_ascii=False,indent=1))

if __name__=='__main__':
    get_sources()
    prepare()
