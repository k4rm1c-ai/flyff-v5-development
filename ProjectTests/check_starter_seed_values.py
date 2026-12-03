"""Independently compare both shipped SQL starter rows to canonical JSON (read-only)."""
from pathlib import Path
import hashlib,json,re
root=Path(__file__).resolve().parents[1]
raw=(root/'Tools/minimal-starter-profile.json').read_bytes()
canonical=json.loads(raw)
sql=(root/'Database/7.Apply-Minimal-V5-Starter-Profile.sql').read_text(encoding='latin1')
assert hashlib.sha256(raw).hexdigest() in sql
rows=[]
for match in re.finditer(r'INSERT\s+dbo\.BASE_VALUE_TBL\(([^)]+)\)\s*SELECT\s+(.*?)\s+WHERE NOT EXISTS',sql,re.S|re.I):
    names=re.findall(r'\[([^]]+)\]',match[1]);text=match[2]
    values=[];start=0;quoted=False;index=0
    while index<len(text):
        if text[index]=="'":
            if quoted and index+1<len(text) and text[index+1]=="'":index+=2;continue
            quoted=not quoted
        elif text[index]==',' and not quoted:
            values.append(text[start:index].strip());start=index+1
        index+=1
    assert not quoted
    values.append(text[start:].strip())
    parsed=[value[1:-1].replace("''","'") if value.startswith("'") and value.endswith("'") else float(value) if '.' in value else int(value) for value in values]
    assert len(names)==len(parsed)==64
    assert len(set(names))==64
    rows.append(dict(zip(names,parsed)))
assert len(rows)==2 and rows==canonical['templates']
print('PASS: all 128 SQL starter field values match canonical JSON and its SHA256')
