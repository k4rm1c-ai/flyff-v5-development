"""Pinned Original V5 static model registration preparation, never installation.

Only the verified current native registry/profile is supported. Propose the
next declared object ID, do not allocate it. No source, runtime, manifest or
CoreJson header is written. Export a separate review ZIP, not a deployable draft.
"""
from __future__ import annotations

import difflib
import io
import json
import re
import zipfile
from pathlib import Path

import native_model_create as create
import promotion as pm
import workspace as ws
from native_ui import sha

# Pin the observed Original resource profile and source loader contracts.
# A new registry/source revision requires explicit compatibility review.
REGISTRY_PINS = {
    'mdlObj.inc': '11723144d867a195850dfee5d306a85d13cc3baee7f4c0add4327c5767f35f01',
    'mdlDyna.inc': '44f424249d0eb9345c30957234459595373682b3c23c26fe12243a9d7a962a20',
    'defineObj.h': '5ce7133e6874b73f0e88dfd1dabc255395ceccb264bcbbdd931c732610dd470f',
}
SOURCE_PINS = {
    'Source/Program/_Common/ModelMng.cpp': '753042ab5791205a3be55f2391f6743c9edce9150b81d3be74f2b66a380fbe0e',
    'Source/Program/_Common/ModelMng.h': '1ec38eeb398c4a7106fe23bda71ce340826fd5e1064812780e05a536d6376126',
    'Source/Program/_Common/CoreJsonBridge.cpp': '9fa7e9ba0b88305b48eb3f4237d5871b3a581f8194013cac56ee0741a2ba17bf',
}
ROW = re.compile(r'(?m)^[ \t]*"([^"\r\n]+)"[ \t]+(\w+)[ \t]+(MODELTYPE_\w+)\b')
DEFAULT = '  "default" OI_DEFAULT MODELTYPE_MESH "" 0 0 0 1.000000 0 0 0 1\r\n}\r\n'
CHECKLIST = [
    'Registry-only proposal, not a reserved or assigned ID. Recheck other pending registration packages, world placements, scripts, source references and all registry mirrors before approval.',
    'The numeric mdlObj entry follows existing static rows and preserves defineObj.h; the OI_ symbol is a proposed label only. Do not change CoreJson-pinned headers or manifests.',
    'Review scale, shadow, picking, collision, transparency and render options in an isolated native acceptance environment; the proposed row uses conservative defaults, not verified gameplay semantics.',
    'Review the full native model package and texture files, resource packing, client/server mirrors and rollback together. No active registration or resource install is performed.',
    'Native engine acceptance and an explicit owner-approved registration/deployment plan are required. Do not extract these review candidates into the runtime.'
]


def need(ok, message):
    if not ok:
        raise ValueError(message)


def snapshot(root):
    root = Path(root)
    pins = {}
    raw = {}
    for filename, expected in REGISTRY_PINS.items():
        for prefix in create.PREFIXES:
            rel = prefix + '/' + filename
            data = pm.safe(root, rel).read_bytes()
            need(0 < len(data) <= 4*1024*1024, 'Registry size limit')
            need(sha(data) == expected, 'Unsupported or divergent native registry: ' + rel)
            raw[rel] = data
            pins[rel] = expected
        need(len({raw[p+'/'+filename] for p in create.PREFIXES}) == 1, 'Registry mirrors differ')
    for rel, expected in SOURCE_PINS.items():
        path = pm.safe(root, rel)
        need(0 < path.stat().st_size <= 4*1024*1024, 'Native source size limit')
        need(sha(path.read_bytes()) == expected, 'Unsupported native source revision: ' + rel)
        pins[rel] = expected
    return raw, pins


def candidate(raw, name):
    # This writer is intentionally limited to the reviewed registry layout.
    # The caller verifies the complete original file hash before using it.
    need(isinstance(name, str) and re.fullmatch(r'obj_[A-Za-z][A-Za-z0-9_]{1,39}', name, re.ASCII), 'Invalid static model name')
    need(sha(raw) == REGISTRY_PINS['mdlObj.inc'], 'Unsupported static registry revision')
    text, enc, bom = ws.decode_text(raw)
    need(enc == 'utf-16le' and bom == b'\xff\xfe' and text.endswith(DEFAULT), 'Unsupported native registry encoding or insertion anchor')
    need(text.count(DEFAULT) == 1 and text.count('\n') == text.count('\r\n'), 'Ambiguous native registration anchor')
    rows = ROW.findall(text)
    need(rows and [v for _, v, _ in rows if not v.isdecimal()] == ['OI_DEFAULT'], 'Unsupported symbolic object registry')
    ids = [int(v) if v.isdecimal() else 10 for _, v, _ in rows]
    need(len(ids) == len(set(ids)) and min(ids) > 0, 'Duplicate or invalid native object IDs')
    number = max(ids) + 1
    need(number <= 65535, 'Conservative review ID limit exceeded')
    stem = name[4:]
    need(stem.casefold() not in {n.casefold() for n, _, _ in rows}, 'Model already registered')
    line = f'  "{stem}" {number} MODELTYPE_MESH "" 0 0 0 1.000000 0 0 0 1\r\n'
    pos = len(text) - len(DEFAULT)
    offset = len(bom) + len(text[:pos].encode(enc))
    addition = line.encode(enc)
    after = raw[:offset] + addition + raw[offset:]
    need(after[:offset] + after[offset+len(addition):] == raw, 'Unrelated registry bytes changed')
    verified, _, _ = ws.decode_text(after)
    new_rows = ROW.findall(verified)
    need(new_rows == rows[:-1] + [(stem, str(number), 'MODELTYPE_MESH')] + rows[-1:], 'Native registration record round-trip failed')
    return after, {'candidate_object_id': number, 'previous_max_object_id': max(ids),
                   'existing_records': len(rows), 'candidate_records': len(new_rows),
                   'registry_row': line.rstrip('\r\n'), 'insert_offset_bytes': offset}


def plan(data, root=None, *, drafts=None):
    root = Path(root or ws.ROOT)
    base = Path(drafts or ws.DRAFTS)
    need(isinstance(data, dict) and set(data) == {'id'}, 'Registration review accepts only a saved model draft ID')
    uid = data['id']
    need(isinstance(uid, str) and re.fullmatch(r'[a-f0-9]{16}', uid), 'Invalid model draft ID')
    folder = pm.check_chain(base, uid, directory=True)
    doc = json.loads(pm.safe(folder, 'manifest.json').read_bytes())
    raw, pins = snapshot(root)
    _, model, payloads = create.verify_payloads(root, folder, doc)
    need(model['creation_only'] is True and not model['registered'] and not model['deployment_supported'], 'Only unregistered new static O3D review packages are supported')
    need(all(model['dependencies'].get(rel) == pins[rel] for rel in create.REGISTRIES), 'Model registry dependencies do not match review snapshot')
    name = model['name']
    updated, identity = candidate(raw['Client/mdlObj.inc'], name)
    entries = []
    outputs = {}
    for prefix in create.PREFIXES:
        rel = prefix + '/mdlObj.inc'
        need(raw[rel] == raw['Client/mdlObj.inc'], 'Static registry mirrors differ')
        outputs[rel] = updated
        entries.append({'path': rel, 'before': sha(raw[rel]), 'after': sha(updated),
                        'before_bytes': len(raw[rel]), 'after_bytes': len(updated)})
    before_text = ws.decode_text(raw['Client/mdlObj.inc'])[0].splitlines()
    after_text = ws.decode_text(updated)[0].splitlines()
    diff = '\n'.join(difflib.unified_diff(before_text, after_text,
                     fromfile='before/mdlObj.inc', tofile='candidate/mdlObj.inc', lineterm='')) + '\n'
    meta = {'kind': 'Native static model registration review', 'draft_id': uid, 'name': name,
            'model_plan_sha256': model['plan_sha256'], 'proposed_symbol': model['symbol_proposal'],
            **identity, 'registry_files': entries, 'model_files': model['files'],
            'dependency_hashes': {**model['dependencies'], **pins},
            'defineObj_unchanged': True, 'id_reserved': False, 'numeric_id_assigned': False,
            'world_and_script_references_cleared': False, 'registered': False,
            'runtime_modified': False, 'deployment_supported': False,
            'native_engine_verified': False, 'diff': diff, 'checklist': CHECKLIST}
    need(snapshot(root)[1] == pins, 'Registry snapshot changed during review')
    meta['review_sha256'] = sha(json.dumps(meta, sort_keys=True, separators=(',', ':'), allow_nan=False).encode())
    return meta, outputs


def preview(data, root=None, *, drafts=None):
    return plan(data, root, drafts=drafts)[0]


def archive(data, root=None, *, drafts=None):
    root = Path(root or ws.ROOT)
    need(isinstance(data, dict) and set(data) == {'id', 'review_sha256'}, 'Invalid registration ZIP request')
    meta, outputs = plan({'id': data['id']}, root, drafts=drafts)
    need(meta['review_sha256'] == data['review_sha256'], 'Registration review changed; preview again')
    model_zip, model_name = create.archive(data['id'], root, drafts=drafts)
    need(model_name == meta['name'], 'Model package identity changed')
    with zipfile.ZipFile(io.BytesIO(model_zip)) as z:
        need(z.testzip() is None, 'Invalid model review ZIP')
        m = json.loads(z.read('manifest.json'))
        need(m['validation']['plan_sha256'] == meta['model_plan_sha256'] and m['files'] == meta['model_files'], 'Model review package changed')
        need(all(sha(z.read(row['path'])) == row['after'] for row in meta['model_files']), 'Model ZIP payload hash mismatch')
    need(plan({'id': data['id']}, root, drafts=drafts)[0] == meta, 'Registration dependencies changed during export')
    out = io.BytesIO()
    with zipfile.ZipFile(out, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        z.writestr('manifest.json', json.dumps({**meta, 'model_review_zip_sha256': sha(model_zip)}, indent=2)+'\n')
        z.writestr('REVIEW-ONLY.txt', 'NOT FOR DEPLOYMENT\n\n'+'\n'.join(CHECKLIST)+'\n')
        z.writestr('registry-review.diff', meta['diff'])
        z.writestr('model-review.zip', model_zip)
        for rel, raw in outputs.items():
            z.writestr('registry-candidate/'+rel, raw)
    return out.getvalue(), meta['name']
