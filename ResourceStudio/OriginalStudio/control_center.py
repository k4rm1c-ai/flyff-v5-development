'''Read-only operations overview plus existing guarded server actions.'''
from __future__ import annotations
import json,subprocess,time
from pathlib import Path
import workspace as ws
import server_control
CHANNELS=(('Bubble',32401,101,False),('Shade',32501,201,False),('Iblis',32601,301,True))
def snapshot(root=ws.ROOT):
    state=server_control.status(root)
    worlds=next(x['pids'] for x in state['services'] if x['name']=='WorldServer')
    ps="$ErrorActionPreference='Stop'; $rows=@(Get-NetTCPConnection -State Listen | Where-Object {$_.LocalPort -in 32401,32501,32601} | Select-Object LocalPort,OwningProcess,LocalAddress); ConvertTo-Json -InputObject $rows -Compress"
    result=subprocess.run(['powershell.exe','-NoProfile','-NonInteractive','-Command',ps],capture_output=True,text=True,timeout=12,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    if result.returncode:raise ValueError('Channel listener inventory unavailable')
    listeners=json.loads(result.stdout or '[]');listeners=listeners if isinstance(listeners,list) else [listeners]
    channels=[]
    for name,port,key,pk in CHANNELS:
        matches=[x for x in listeners if x['LocalPort']==port and x['OwningProcess'] in worlds]
        channels.append({'name':name,'port':port,'key':key,'pk':pk,'listener':bool(matches),'pids':sorted({x['OwningProcess'] for x in matches}),'note':'Listener ownership only; does not certify registration, login or world entry'})
    journals={}
    for n in ('PendingSaves','PendingSavesV2'):
        p=root/'Server/Resource'/n
        journals[n]=len(list(p.iterdir())) if p.is_dir() else None
    backups=sorted((root/'Database/Backups').glob('*.bak'),key=lambda p:p.stat().st_mtime,reverse=True)[:12]
    return {**state,'channels':channels,'journals':journals,'backup_history':[{'name':p.name,'bytes':p.stat().st_size,'modified':p.stat().st_mtime} for p in backups],
            'all_channels_listening':all(x['listener'] for x in channels),'timestamp':time.time(),'gameplay_verified':False}
