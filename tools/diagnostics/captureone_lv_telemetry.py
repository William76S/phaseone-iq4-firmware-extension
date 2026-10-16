#!/usr/bin/env python3
"""Extract bounded IQ4 performance evidence from existing Capture One logs.

Read-only host-side parser; no camera commands, raw log copies, pixel data,
serials, security properties, paths from images or network endpoints are saved.
Delivery cadence does not by itself establish distinct sensor exposures.
"""
import argparse
from collections import Counter
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import statistics

STAMP = re.compile(r'^(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d{3})')
FRAME = re.compile(r'LVIM frameNumber\s+(\d+)')
DIM = re.compile(r'LVIM (width|height)\s+(\d+)')
LATENCY = re.compile(r'Current frame latency = (\d+) ms')
RGB = re.compile(r'delivering live view image \(id=(\d+), size=(\d+) .*filename="LV\d+\.rgb"')
PROP = re.compile(r'PROP: (0x[0-9A-Fa-f]+)\s+(.+?)\s{2,}(.+?)\s*(?:\[.*\])?$')

def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[min(len(ordered)-1, int((len(ordered)-1)*fraction))] if ordered else None

def cadence(frames):
    if len(frames)<2: return {'frames':len(frames),'delivered_fps':None}
    seconds=(datetime.fromisoformat(frames[-1]['time'])-datetime.fromisoformat(frames[0]['time'])).total_seconds()
    intervals=[(datetime.fromisoformat(b['time'])-datetime.fromisoformat(a['time'])).total_seconds()*1000 for a,b in zip(frames,frames[1:])]
    return {'frames':len(frames),'first':frames[0]['time'],'last':frames[-1]['time'],'seconds':seconds,
            'delivered_fps':(len(frames)-1)/seconds if seconds>0 else None,
            'interarrival_ms_median':statistics.median(intervals),
            'interarrival_ms_p95':percentile(intervals,.95),
            'adjacent_repeated_frame_numbers':sum(a['frame_number']==b['frame_number'] for a,b in zip(frames,frames[1:])),
            'counter_resets_or_reversals':sum(b['frame_number']<a['frame_number'] for a,b in zip(frames,frames[1:]))}

def extract(path, since, until=None):
    frames=[];latencies=[];rgb=[];temps=[];versions=[];pending=None
    # Snapshot file extent: the app may continue appending. This is a prefix
    # identity, not a claim that the whole mutable source log has that hash.
    digest=hashlib.sha256();size=path.stat().st_size
    with path.open('rb') as source:
        remaining=size
        while remaining:
            raw=source.readline(remaining)
            if not raw:break
            remaining-=len(raw);digest.update(raw)
            line=raw.decode('utf-8',errors='replace');m=STAMP.match(line)
            if not m:continue
            when=m[1]
            if when<since or until and when>until:continue
            if m:=FRAME.search(line):
                pending={'time':when,'frame_number':int(m[1])};frames.append(pending)
            elif pending and (m:=DIM.search(line)):
                pending[m[1]]=int(m[2])
            if m:=LATENCY.search(line):latencies.append(int(m[1]))
            if m:=RGB.search(line):rgb.append({'time':when,'bytes':int(m[2])})
            if m:=PROP.search(line):
                prop,label,value=m.groups()
                if prop.lower()=='0x051603ee':
                    try:temps.append({'time':when,'cfexpress_temperature_c':float(value.strip())})
                    except ValueError:pass
                elif prop.lower()=='0x012e0004':
                    if re.fullmatch(r'\d+\.\d+\.\d+',value.strip()):versions.append({'time':when,'version':value.strip()})
    dimensions=Counter((f.get('width'),f.get('height')) for f in frames)
    summary=cadence(frames)
    early=late={}
    if len(frames)>1:
        first=datetime.fromisoformat(frames[0]['time']);last=datetime.fromisoformat(frames[-1]['time'])
        early=cadence([f for f in frames if (datetime.fromisoformat(f['time'])-first).total_seconds()<=30])
        late=cadence([f for f in frames if (last-datetime.fromisoformat(f['time'])).total_seconds()<=30])
    return {'schema':1,'level':'physical camera through existing Capture One connection; host log observation',
            'source':{'name':path.name,'snapshot_bytes':size-remaining,'prefix_sha256':digest.hexdigest()},
            'filter':{'since_log_local_time':since,'until_log_local_time':until},
            'firmware':versions,'cadence':summary,'first_30_seconds':early,'last_30_seconds':late,
            'dimensions':[{'width':w,'height':h,'frames':n} for (w,h),n in dimensions.items()],
            'rgb_transport':{'messages':len(rgb),'payload_sizes':dict(Counter(x['bytes'] for x in rgb)),
                             'format_claim':'Native log identifies .rgb; compare payload against width*height*3 plus header.'},
            'host_reported_latency_ms':{'samples':len(latencies),'median':statistics.median(latencies) if latencies else None,'p95':percentile(latencies,.95)},
            'cfexpress_temperatures':temps,'frames':frames,
            'limitations':['CFexpress temperature is not SoC/sensor-board temperature.',
                           'Delivered headers/cadence are not pixel comparisons or proof of distinct sensor exposures.',
                           'No camera CPU usage, clock, watts, thermal-throttle state or PS/PL power-domain measurement.',
                           'No unmodified factory-firmware A/B comparison.']}

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--log',type=Path,required=True)
    ap.add_argument('--since',required=True);ap.add_argument('--until');ap.add_argument('--out',type=Path,required=True)
    args=ap.parse_args();result=extract(args.log,args.since,args.until)
    args.out.parent.mkdir(parents=True,exist_ok=True);args.out.write_text(json.dumps(result,indent=2)+'\n')
    brief={k:v for k,v in result.items() if k not in ('frames','cfexpress_temperatures')}
    brief['cfexpress_temperature_events']=len(result['cfexpress_temperatures']);print(json.dumps(brief,indent=2))
if __name__=='__main__':main()
