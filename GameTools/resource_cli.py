
"""Offline CLI for resource review and isolated edit/export experiments."""
import argparse,copy,json
from pathlib import Path
import legacy_resources as codec
import legacy_blocks as blocks
import legacy_ui as ui
def read_bundle(source,json_dir):
 source=Path(source);json_dir=Path(json_dir)
 base={n:codec.parse(n,(source/n).read_bytes()) for n in codec.TABLES}
 docs={n:json.loads((json_dir/(n+'.json')).read_text(encoding='utf8')) for n in codec.TABLES}
 defs=codec.numeric_definitions(source)
 for n in codec.TABLES:codec.require_baseline_compatible(base[n],docs[n])
 return base,docs,defs
def checked_bundle(source,json_dir):
 base,docs,defs=read_bundle(source,json_dir)
 stats=codec.validate_bundle(docs,defs)
 return base,docs,defs,stats
def write_new_directory(path,payloads):
 dest=Path(path)
 # Require a new directory: never write into any existing source/runtime directory.
 if dest.exists():raise ValueError('Output directory already exists')
 if not dest.parent.is_dir():raise ValueError('Output parent does not exist')
 dest.mkdir(exist_ok=False)
 for name,data in payloads.items():
  if Path(name).name!=name:raise ValueError('Invalid output filename')
  with (dest/name).open('xb') as f:f.write(data)
def main(argv=None):
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--source',required=True,type=Path,help='Legacy baseline resource directory, read-only')
 p.add_argument('--json-dir',required=True,type=Path,help='Imported or staged JSON bundle')
 sub=p.add_subparsers(dest='command',required=True)
 sub.add_parser('import',help='Import a fresh read-only baseline into a new JSON directory')
 sub.add_parser('extra-import',help='Losslessly import definitions, models and packs to new JSON directory')
 sub.add_parser('ui-import',help='Import UI layouts and IDs to new semantic JSON directory')
 sub.add_parser('ui-compact',help='Write readable UI JSON indexes and immutable source sidecars')
 sub.add_parser('ui-validate',help='Validate staged UI JSON and references')
 ui_export=sub.add_parser('ui-export',help='Round-trip UI JSON to a new legacy directory')
 ui_export.add_argument('--output',required=True,type=Path)
 ui_show=sub.add_parser('ui-show',help='Show UI applet or control by ID@line')
 ui_show.add_argument('id')
 ui_edit=sub.add_parser('ui-edit',help='Stage one UI image or geometry edit')
 ui_edit.add_argument('id');ui_edit.add_argument('field');ui_edit.add_argument('value')
 ui_edit.add_argument('--output',required=True,type=Path)
 sub.add_parser('extra-validate',help='Validate extended JSON against the read-only baseline')
 pair=sub.add_parser('extra-pair-check',help='Check client/server extended resources have identical bytes')
 pair.add_argument('--peer-source',required=True,type=Path)
 extra_export=sub.add_parser('extra-export',help='Round-trip extended JSON to a new legacy directory')
 extra_export.add_argument('--output',required=True,type=Path)
 extra_show=sub.add_parser('extra-show',help='Show one named extended resource record')
 extra_show.add_argument('table',choices=blocks.FILES);extra_show.add_argument('id')
 extra_edit=sub.add_parser('extra-edit',help='Stage one constrained extended field edit in new JSON directory')
 extra_edit.add_argument('table',choices=blocks.FILES);extra_edit.add_argument('id')
 extra_edit.add_argument('field');extra_edit.add_argument('value');extra_edit.add_argument('--output',required=True,type=Path)
 sub.add_parser('validate')
 show=sub.add_parser('show');show.add_argument('table',choices=codec.TABLES);show.add_argument('id')
 exp=sub.add_parser('export');exp.add_argument('--output',required=True,type=Path)
 edit=sub.add_parser('edit');edit.add_argument('table',choices=codec.TABLES);edit.add_argument('id');edit.add_argument('field');edit.add_argument('value',type=int);edit.add_argument('--output',required=True,type=Path)
 args=p.parse_args(argv)
 if args.command=='ui-import':
  docs=ui.import_directory(args.source)
  for n,d in docs.items():
   if ui.export(d)!=(args.source/n).read_bytes():raise ValueError('UI baseline changed during import')
  write_new_directory(args.json_dir,{n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in docs.items()})
  print(json.dumps({'imported':len(docs),'output':str(args.json_dir),'runtime_modified':False},indent=2));return 0
 if args.command=='ui-compact':
  docs=ui.import_directory(args.source)
  payload={}
  for n,d in docs.items():
   payload[n+'.json']=(json.dumps(ui.compact_view(d),ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8')
   payload[n+'.source']=ui.export(d)
   ui.from_compact(json.loads(payload[n+'.json']),payload[n+'.source'])
  write_new_directory(args.json_dir,payload)
  print(json.dumps({'indexed':len(docs),'output':str(args.json_dir),'runtime_modified':False},indent=2));return 0
 if args.command in ('ui-validate','ui-export','ui-show','ui-edit'):
  base=ui.import_directory(args.source)
  docs={n:json.loads((args.json_dir/(n+'.json')).read_text(encoding='utf8')) for n in ui.FILES}
  for n in ui.FILES:ui.require_baseline(base[n],docs[n])
  refs=ui.reference_report(docs,args.source)
  if args.command=='ui-validate':
   print(json.dumps({'files':{n:ui.validate(d) for n,d in docs.items()},'references':refs},indent=2));return 0
  if args.command=='ui-show':
   records=[a for a in docs['resdata.inc']['applets'] if a['record_key']==args.id]
   records += [c for a in docs['resdata.inc']['applets'] for c in a['controls'] if c['record_key']==args.id]
   if len(records)!=1:raise ValueError('Unknown or ambiguous UI record')
   print(json.dumps(records[0],indent=2));return 0
  if args.command=='ui-edit':
   images={p.name.lower() for p in args.source.rglob('*') if p.is_file()}
   docs['resdata.inc']=ui.staged_edit(base['resdata.inc'],args.id,args.field,args.value,images)
   write_new_directory(args.output,{n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in docs.items()})
   print(json.dumps({'output':str(args.output),'record':args.id,'field':args.field,'runtime_modified':False},indent=2));return 0
  write_new_directory(args.output,{n:ui.export(d) for n,d in docs.items()})
  print(json.dumps({'output':str(args.output),'files':len(docs),'runtime_modified':False},indent=2));return 0
 if args.command=='extra-pair-check':
  left=blocks.import_directory(args.source);right=blocks.import_directory(args.peer_source)
  defs_left=codec.numeric_definitions(args.source);defs_right=codec.numeric_definitions(args.peer_source)
  blocks.validate_bundle(left,defs_left);blocks.validate_bundle(right,defs_right)
  hashes={}
  for n in blocks.FILES:
   a=blocks.export(left[n]);b=blocks.export(right[n])
   if a!=b:raise ValueError('Paired resource drift: '+n)
   hashes[n]=left[n]['source_sha256']
  print(json.dumps({'paired_files':len(hashes),'sha256':hashes,'runtime_modified':False},indent=2));return 0
 if args.command=='extra-import':
  docs=blocks.import_directory(args.source)
  blocks.validate_bundle(docs,codec.numeric_definitions(args.source))
  for n,d in docs.items():
   if blocks.export(d)!=(args.source/n).read_bytes():raise ValueError('Extended baseline changed during import')
  write_new_directory(args.json_dir,{n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in docs.items()})
  print(json.dumps({'imported':len(docs),'output':str(args.json_dir),'runtime_modified':False},indent=2));return 0
 if args.command in ('extra-validate','extra-export','extra-show','extra-edit'):
  base=blocks.import_directory(args.source)
  docs={n:json.loads((args.json_dir/(n+'.json')).read_text(encoding='utf8')) for n in blocks.FILES}
  for n in blocks.FILES:
   blocks.require_baseline(base[n],docs[n])
  stats=blocks.validate_bundle(docs,codec.numeric_definitions(args.source))
  if args.command=='extra-validate':
   print(json.dumps(stats,indent=2));return 0
  if args.command=='extra-show':
   key='record_key' if args.table=='mdlDyna.inc' else 'id'
   rows=[r for r in docs[args.table]['records'] if str(r.get(key))==args.id]
   if len(rows)!=1:raise ValueError('Unknown or ambiguous extended record')
   print(json.dumps(rows[0],indent=2));return 0
  if args.command=='extra-edit':
   value=int(args.value) if args.field in ('numeric_id','duration_minutes') else args.value
   docs[args.table]=blocks.staged_edit(base[args.table],args.id,args.field,value)
   blocks.validate_bundle(docs,codec.numeric_definitions(args.source))
   write_new_directory(args.output,{n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in docs.items()})
   print(json.dumps({'output':str(args.output),'edited':args.table,'field':args.field,'runtime_modified':False},indent=2));return 0
  write_new_directory(args.output,{n:blocks.export(docs[n]) for n in blocks.FILES})
  print(json.dumps({'output':str(args.output),'files':len(docs),'runtime_modified':False},indent=2));return 0
 if args.command=='import':
  docs={n:codec.parse(n,(args.source/n).read_bytes()) for n in codec.TABLES}
  codec.validate_bundle(docs,codec.numeric_definitions(args.source))
  for n,d in docs.items():
   codec.verify_reimport(d)
   if codec.export(d)!=(args.source/n).read_bytes():raise ValueError('Baseline changed during import')
  write_new_directory(args.json_dir,{n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in docs.items()})
  print(json.dumps({'imported':len(docs),'output':str(args.json_dir),'runtime_modified':False},indent=2));return 0
 base,docs,defs,stats=checked_bundle(args.source,args.json_dir)
 if args.command=='validate':print(json.dumps(stats,indent=2));return 0
 if args.command=='show':
  rows=[x for x in docs[args.table]['rows'] if x.get('id')==args.id]
  if len(rows)!=1:raise ValueError('Unknown row')
  print(json.dumps({'table':args.table,'id':args.id,'values':rows[0]['values']},indent=2));return 0
 if args.command=='edit':
  codec.staged_edit(docs[args.table],args.id,args.field,args.value)
  codec.require_baseline_compatible(base[args.table],docs[args.table])
  codec.validate_bundle(docs,defs)
  data={n+'.json':(json.dumps(d,ensure_ascii=True,separators=(',',':'))+'\n').encode('utf8') for n,d in docs.items()}
 else:
  data={n:codec.export(d) for n,d in docs.items()}
 write_new_directory(args.output,data)
 print(json.dumps({'output':str(args.output),'files':len(data),'runtime_modified':False},indent=2));return 0
if __name__=='__main__':
 try:raise SystemExit(main())
 except (ValueError,OSError,KeyError,TypeError) as e:
  import sys
  print(str(e),file=sys.stderr);raise SystemExit(2)
