
"""Lossless legacy resource codec. Format v1 is a staging contract, not an engine loader."""
from pathlib import Path
import hashlib,json,re,collections
VERSION=1
TABLES={
 "propItem.txt":("II_","\t",("dwID","dwPackMax","dwCost","dwItemLV","dwItemKind3"),(173,175)),
 "propSkill.txt":("SI_","\t",("dwID","dwProbability","dwSkillTime"),(173,)),
 "propSkillAdd.csv":("SA_",",",("dwID","dwName","dwSkillLvl","dwProbability","dwSkillTime"),(31,)),
 "propMover.txt":("MI_","\t",("dwID","dwAI","dwLevel","dwExpValue"),(93,))
}
# Only these numeric cells are supported for isolated editor experiments.
EDITABLE={"propItem.txt":{"dwCost","dwPackMax","dwItemLV"},"propMover.txt":{"dwLevel","dwExpValue"},"propSkill.txt":set(),"propSkillAdd.csv":set()}
SYMBOL=re.compile(r"[A-Za-z_][A-Za-z0-9_]*\Z")
INTEGER=re.compile(r"[+-]?\d+\Z")
def digest(data):return hashlib.sha256(data).hexdigest()
def require(ok,msg):
 if not ok:raise ValueError(msg)
def decode(raw):
 for bom,enc in [(b'\xff\xfe','utf-16-le'),(b'\xfe\xff','utf-16-be'),(b'\xef\xbb\xbf','utf-8')]:
  if raw.startswith(bom):return raw[len(bom):].decode(enc),enc,bom.hex()
 try:return raw.decode('utf-8'),'utf-8',''
 except UnicodeDecodeError:return raw.decode('latin-1'),'latin-1',''
def physical(text):
 return [(m[0],m[1]) for m in re.findall(r"([^\r\n]*)(\r\n|\r|\n|$)",text) if m[0] or m[1]]
def mask_comments(text):
 # Character-preserving block comment masking for these four characterized tables.
 # Reject an unterminated block instead of guessing an active record.
 pieces=[];pos=0
 while True:
  start=text.find('/*',pos)
  if start<0:pieces.append(text[pos:]);return ''.join(pieces)
  end=text.find('*/',start+2)
  require(end>=0,'Unterminated block comment')
  pieces.append(text[pos:start]);pieces.append(re.sub(r'[^\r\n]',' ',text[start:end+2]));pos=end+2
def columns(header,sep):
 counts=collections.Counter();out=[]
 for i,label in enumerate(header.lstrip('/').split(sep)):
  name=label.strip();counts[name]+=1
  out.append({"index":i,"label":name,"key":f"c{i:03d}","occurrence":counts[name]})
 return out
def token(raw):
 s=raw.strip()
 if s=='=':return {"kind":"sentinel","value":"="}
 if INTEGER.fullmatch(s):return {"kind":"integer","value":int(s)}
 if SYMBOL.fullmatch(s):return {"kind":"symbol","value":s}
 return {"kind":"opaque","value":s}
def field_indices(doc):
 counts=collections.Counter(c['label'] for c in doc['columns'])
 names=TABLES[doc['table']][2];result={}
 for name in names:
  require(counts[name]==1,f"Missing/ambiguous field {name}")
  result[name]=next(c['index'] for c in doc['columns'] if c['label']==name)
 return result
def parse(name,raw):
 require(name in TABLES,'Unsupported resource table')
 prefix,sep,known,widths=TABLES[name];text,encoding,bom=decode(raw)
 lines=physical(text);mask=physical(mask_comments(text))
 require(len(lines)==len(mask),'Comment masking changed line count')
 require(len(lines)>2 and lines[1][0].startswith('//dwID'),'Unexpected resource header')
 doc={"schema_version":VERSION,"table":name,"source_sha256":digest(raw),"encoding":encoding,"bom_hex":bom,"delimiter":sep,"columns":columns(lines[1][0],sep),"rows":[]}
 ix=field_indices(doc)
 for n,((body,eol),(active_body,_)) in enumerate(zip(lines,mask),1):
  first=active_body.split(sep,1)[0].strip()
  if first.startswith(prefix) and SYMBOL.fullmatch(first):
   require(active_body==body,f"Mixed comment/record at {n}")
   cells=body.split(sep);require(len(cells) in widths,f"Unexpected record width at {n}: {len(cells)}")
   values={f:token(cells[i]) for f,i in ix.items()}
   require(values['dwID']=={"kind":"symbol","value":first},f"Invalid identity at {n}")
   require(all(x['kind']!='opaque' for x in values.values()),f"Unknown typed token at {n}")
   doc['rows'].append({"line":n,"kind":"record","id":first,"cells":cells,"values":values,"eol":eol})
  else:
   doc['rows'].append({"line":n,"kind":"opaque","text":body,"eol":eol})
 validate(doc)
 return doc
def validate(doc):
 require(type(doc) is dict and type(doc.get('schema_version')) is int and doc.get('schema_version')==VERSION,'Unsupported schema version')
 name=doc.get('table');require(name in TABLES,'Unknown table')
 prefix,sep,known,widths=TABLES[name]
 require(doc.get('delimiter')==sep,'Delimiter mismatch')
 require(doc.get('encoding') in ('utf-8','utf-16-le','utf-16-be','latin-1'),'Unknown encoding')
 require(doc.get('bom_hex') in ('','efbbbf','fffe','feff'),'Invalid BOM')
 require({'fffe':'utf-16-le','feff':'utf-16-be','efbbbf':'utf-8'}.get(doc['bom_hex'],doc['encoding'])==doc['encoding'],'BOM/encoding mismatch')
 require(isinstance(doc.get('rows'),list) and len(doc['rows'])>=2,'Missing rows')
 require(doc['rows'][1].get('kind')=='opaque','Header not retained')
 require(doc['columns']==columns(doc['rows'][1]['text'],sep),'Header schema drift')
 ix=field_indices(doc);ids=set()
 for n,row in enumerate(doc['rows'],1):
  require(row.get('line')==n and row.get('eol') in ('','\r','\n','\r\n'),'Invalid line metadata')
  require(row['eol'] or n==len(doc['rows']),'Missing intermediate line ending')
  if row.get('kind')=='opaque':
   require(isinstance(row.get('text'),str) and '\r' not in row['text'] and '\n' not in row['text'],'Invalid opaque row')
   continue
  require(row.get('kind')=='record','Invalid row type')
  c=row.get('cells');require(isinstance(c,list) and len(c) in widths,'Record width mismatch')
  require(all(isinstance(x,str) and sep not in x and '\r' not in x and '\n' not in x for x in c),'Invalid cell')
  id=c[0].strip()
  require(id==row.get('id') and id.startswith(prefix) and SYMBOL.fullmatch(id) and id not in ids,'Invalid/duplicate row identity')
  ids.add(id)
  require(row.get('values')=={f:token(c[i]) for f,i in ix.items()},'Typed/raw value mismatch')
  require(all(type(x['value']) is int if x['kind']=='integer' else type(x['value']) is str for x in row['values'].values()),'Invalid typed value type')
  require(all(x['kind']!='opaque' for x in row['values'].values()),'Unrecognized typed value')
 return ids
def export(doc):
 validate(doc)
 sep=doc['delimiter'];text=''.join((sep.join(x['cells']) if x['kind']=='record' else x['text'])+x['eol'] for x in doc['rows'])
 return bytes.fromhex(doc['bom_hex'])+text.encode(doc['encoding'])
def verify_reimport(doc):
 # The exported file must reproduce the active identities, values and opaque rows.
 again=parse(doc['table'],export(doc))
 for f in ('schema_version','table','encoding','bom_hex','delimiter','columns','rows'):
  require(again[f]==doc[f],f"Reimport mismatch: {f}")
def numeric_definitions(root):
 values=collections.defaultdict(set)
 for p in sorted(Path(root).glob('define*.h')):
  t,_,_=decode(p.read_bytes());t=mask_comments(t)
  for name,num in re.findall(r'(?m)^\s*#define\s+([A-Za-z_]\w*)\s+(0[xX][0-9a-fA-F]+|\d+)\b',t):
   values[name].add(int(num,16 if num.lower().startswith('0x') else 10))
 return values
def validate_bundle(docs,defs):
 require(set(docs)==set(TABLES),'Bundle missing tables')
 ids={n:validate(d) for n,d in docs.items()};result={}
 for name,d in docs.items():
  resolved={}
  for id in ids[name]:
   require(len(defs.get(id,()))==1,f"Unresolved/ambiguous numeric ID {id}")
   resolved[id]=next(iter(defs[id]))
  require(len(set(resolved.values()))==len(resolved),f"Duplicate numeric identity in {name}")
  result[name]={"active_records":len(resolved),"numeric_ids_resolved":len(resolved)}
 for row in docs['propSkillAdd.csv']['rows']:
  if row['kind']!='record':continue
  v=row['values']['dwName'];require(v['kind']=='symbol' and v['value'] in ids['propSkill.txt'],'Unresolved skill reference')
  lvl=row['values']['dwSkillLvl'];require(lvl['kind']=='integer' and lvl['value']>0,'Invalid skill level')
 return result
def staged_edit(doc,id,field,value):
 require(field in EDITABLE[doc['table']],'Field is not enabled for editing')
 require(type(value) is int and 0<=value<=0x7fffffff,'Integer outside supported range')
 if field in ('dwPackMax','dwLevel'):require(value>0,'Value must be positive')
 ix=field_indices(doc);rows=[x for x in doc['rows'] if x.get('id')==id];require(len(rows)==1,'Unknown identity')
 row=rows[0];old=row['cells'][ix[field]]
 require(token(old)['kind']=='integer','Cannot replace a sentinel or symbol by numeric edit')
 row['cells'][ix[field]]=re.sub(r'[+-]?\d+',str(value),old,count=1)
 row['values'][field]=token(row['cells'][ix[field]])
 validate(doc)
def require_baseline_compatible(base,candidate):
 # Any change other than an explicitly supported numeric cell is rejected.
 require(base['source_sha256']==candidate['source_sha256'],'Source baseline identity changed')
 for f in ('schema_version','table','encoding','bom_hex','delimiter','columns'):
  require(base[f]==candidate[f],f"Structural metadata changed: {f}")
 validate(base);validate(candidate)
 require(len(base['rows'])==len(candidate['rows']),'Record count changed')
 ix=field_indices(base);allowed={ix[f] for f in EDITABLE[base['table']]}
 for a,b in zip(base['rows'],candidate['rows']):
  require(a['kind']==b['kind'] and a['line']==b['line'] and a['eol']==b['eol'],'Row structure changed')
  if a['kind']=='opaque':require(a==b,'Opaque content changed');continue
  require(a['id']==b['id'] and len(a['cells'])==len(b['cells']),'Identity or width changed')
  for i,(x,y) in enumerate(zip(a['cells'],b['cells'])):
   if x==y:continue
   require(i in allowed,'Unapproved cell changed')
   field=next(f for f,j in ix.items() if i==j)
   require(token(x)['kind']==token(y)['kind']=='integer','Sentinel or symbol edit')
   v=token(y)['value'];require(0<=v<=0x7fffffff and (v>0 if field in ('dwPackMax','dwLevel') else True),'Invalid numeric edit')
   require(re.sub(r'[+-]?\d+',str(v),x,count=1)==y,'Noncanonical edit or changed whitespace')
 verify_reimport(candidate)
