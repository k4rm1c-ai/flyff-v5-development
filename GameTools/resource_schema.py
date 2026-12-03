
"""Source-backed read-only schema projection for lossless resource drafts."""
from pathlib import Path
import json,re,decimal,collections
import legacy_resources as codec
WORK=Path(__file__).resolve().parents[1]
SCHEMA=WORK/'Evidence/LoaderContracts002/positional-schema.json'
TRIPLE=re.compile(r'"([^"]*)"\s*"([^"]*)"\s*"([^"]*)"\Z')
DECIMAL=re.compile(r'[+-]?(?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?\Z')
def load_schema(docs,path=SCHEMA):
 schema=json.loads(Path(path).read_text(encoding='utf8'))
 codec.require(schema['version']==1 and set(schema['tables'])==set(codec.TABLES),'Unsupported schema')
 for name,doc in docs.items():
  fields=schema['tables'][name]['fields']
  codec.require(len(fields)==len(doc['columns']),'Schema width mismatch')
  for field,col in zip(fields,doc['columns']):
   codec.require((field['index'],field['key'],field['legacy_label'])==(col['index'],col['key'],col['label']),'Schema column mismatch')
  codec.require(len({f['destination'] for f in fields})==len(fields),'Duplicate destination')
 return schema
def projection(field,raw,defs,table):
 v=raw.strip();typ=field['input_type']
 if typ=='triple_string':
  m=TRIPLE.fullmatch(v);codec.require(m is not None,'Unexpected string group')
  return {'kind':'legacy_string_group','value':m[2],'strings':list(m.groups())}
 if v=='=':
  return {'kind':'sentinel','value':'=','scanner_value':-1 if typ.startswith('float') else 4294967295,'interpretation':'legacy sentinel; final signedness depends on destination'}
 if not v and table.endswith('.csv'):
  return {'kind':'empty_csv','value':0}
 if codec.INTEGER.fullmatch(v):return {'kind':'integer','value':int(v)}
 if re.fullmatch(r'0x[0-9a-fA-F]+',v):return {'kind':'hex','value':int(v,16)}
 if DECIMAL.fullmatch(v):
  codec.require(typ.startswith('float'),'Decimal in non-float field')
  codec.require(decimal.Decimal(v).is_finite(),'Nonfinite decimal')
  return {'kind':'decimal_text','value':v}
 if codec.SYMBOL.fullmatch(v):
  values=defs.get(v,set())
  codec.require(len(values)==1,'Unresolved or ambiguous literal definition: '+v)
  return {'kind':'symbol','value':v,'literal_definition':next(iter(values))}
 raise ValueError('Unsupported resource input: '+v)
def inspect_row(schema,table,row,defs):
 fields=schema['tables'][table]['fields'];codec.require(len(row['cells'])>=len(fields),'Short record')
 result=[]
 for field,raw in zip(fields,row['cells']):
  dest=field['destination'];role='consumed_comment' if table=='propMover.txt' and field['index']>=87 else 'loader_field_or_group'
  result.append({'key':field['key'],'legacy_label':field['legacy_label'],'destination':dest,'input_type':field['input_type'],'role':role,'raw':raw,**projection(field,raw,defs,table)})
 for i,raw in enumerate(row['cells'][len(fields):],len(fields)):
  codec.require(raw.strip()=='','Unexpected extra physical cell')
  result.append({'key':f'c{i:03d}','legacy_label':'extra legacy field','destination':None,'role':'trailing_whitespace','raw':raw,'kind':'opaque','value':raw})
 return result
def summarize(schema,docs,defs):
 result={}
 for table,doc in docs.items():
  kinds=collections.Counter();fields=0;extras=0;rows=0
  for row in doc['rows']:
   if row['kind']!='record':continue
   rows+=1
   for x in inspect_row(schema,table,row,defs):
    if x['role']=='trailing_whitespace':extras+=1
    else:fields+=1;kinds[x['kind']]+=1
  result[table]={'records':rows,'mapped_cells':fields,'extra_whitespace_cells':extras,'kinds':dict(kinds)}
 return result
def display_value(x):
 if x['kind']=='symbol':return 'symbol: '+str(x['literal_definition'])
 if x['kind']=='sentinel':return 'sentinel (=)'
 if x['kind']=='legacy_string_group':return 'text: '+x['value']
 return x['kind']+': '+str(x['value'])
