"""Source-backed V5/V15/V21 command registry comparison; no runtime writes."""
from pathlib import Path
import csv, hashlib, json, re

ROOT = Path(r'C:\Users\jenca\FlyffOriginalV5')
OUT = ROOT / 'Source' / 'docs' / 'integration'
SOURCES = {
    'v5': ROOT / 'Source' / 'Program' / '_Interface' / 'FuncTextCmd.cpp',
    'v15': Path(r'C:\Users\jenca\Downloads\FlyFF V15 Game Files\FlyFF V15\Source\_Interface\FuncTextCmd.cpp'),
    'v21': Path(r'C:\Users\jenca\Downloads\FlyFF V21 Game Files\Source\GameSource\_Interface\FuncTextCmd.cpp'),
}
REG = re.compile(r'ON_TEXTCMDFUNC\s*\(\s*(TextCmd_\w+)\s*,\s*(?:_T\s*\(\s*)?"([^"\r\n]+)"', re.I)
AUTH = re.compile(r'\bAUTH_\w+\b')
SIDE = re.compile(r'\bTCM_\w+\b')
DEF = re.compile(r'^\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)')


def dependency_group(name: str) -> tuple[str, str]:
    key = name.casefold()
    groups = [
        ('guild/land competition', ('guild', 'gc', 'tax', 'housing', 'layer')),
        ('election/campus/couple', ('election', 'campus', 'couple', 'propose', 'decouple')),
        ('later event framework', ('event', 'quiz', 'arena', 'rr', 'sr', 'wof', 'tdm', 'worldboss', 'invasion')),
        ('later pet/pocket system', ('pet', 'pocket', 'angel', 'transegg')),
        ('item mutation', ('item', 'inven', 'smelt', 'pierc', 'refine', 'jewel', 'randomoption', 'collector', 'bind', 'gold', 'coupon')),
        ('server operation', ('reload', 'shutdown', 'restart', 'lua', 'saveall', 'outall')),
    ]
    for group, tokens in groups:
        if any(token in key for token in tokens):
            return group, 'requires v5 subsystem and persistence review; donor handler is not a verified v5 implementation'
    return 'command-specific', 'requires v5 API, authority, argument and persistence review'


def registry(path: Path):
    raw = path.read_bytes()
    text = raw.decode('latin1')
    rows = {}
    stack = []
    for line_number, line in enumerate(text.splitlines(), 1):
        directive = DEF.match(line)
        if directive:
            kind, expression = directive.group(1), directive.group(2).strip()
            if kind in ('ifdef', 'ifndef', 'if'):
                stack.append(('#' + kind + ' ' + expression).strip())
            elif kind in ('elif', 'else') and stack:
                stack[-1] = ('#' + kind + ' ' + expression).strip()
            elif kind == 'endif' and stack:
                stack.pop()
        if line.lstrip().startswith('//'):
            continue
        match = REG.search(line)
        if not match:
            continue
        name, handler = match.group(2), match.group(1)
        role = AUTH.search(line)
        side = SIDE.search(line)
        rows[name.casefold()] = {
            'name': name, 'handler': handler, 'line': line_number,
            'role': role.group() if role else '', 'side': side.group() if side else '',
            'guards': ' | '.join(stack),
            'handler_body': bool(re.search(r'\bBOOL\s+' + re.escape(handler) + r'\s*\(', text)),
        }
    return {'sha256': hashlib.sha256(raw).hexdigest(), 'rows': rows}


def main():
    inventories = {version: registry(path) for version, path in SOURCES.items()}
    all_names = sorted(set().union(*(set(x['rows']) for x in inventories.values())))
    rows = []
    for key in all_names:
        entries = {version: inventories[version]['rows'].get(key) for version in SOURCES}
        current = entries['v5']
        donor = entries['v21'] or entries['v15']
        if current:
            status = 'present_in_original; gameplay QA may remain'
        elif donor['role'] == 'AUTH_GENERAL':
            status = 'not_a_GM_command; separate player-feature review'
        elif not donor['handler_body']:
            status = 'blocked: donor handler body not found'
        elif donor['guards']:
            status = 'candidate: feature guard and dependencies need source review'
        else:
            status = 'candidate: unguarded handler needs dependency and permission review'
        group, reason = dependency_group((current or donor)['name'])
        if current:
            reason = 'current v5 registration; behavior still needs command-specific QA'
        elif donor['role'] == 'AUTH_GENERAL':
            reason = 'donor registers this for normal players; not part of GM-only transfer'
        elif donor['guards']:
            reason = 'donor registration is conditional: ' + donor['guards'] + '; verify equivalent v5 feature'
        elif not donor['handler_body']:
            reason = 'donor registration has no found handler body'
        rows.append({
            'command': '/' + (current or donor)['name'], 'status': status,
            'dependency_group': group, 'blocking_evidence_or_review': reason,
            'v5_handler': current['handler'] if current else '',
            'v5_role': current['role'] if current else '',
            'v5_side': current['side'] if current else '',
            'v15_handler': entries['v15']['handler'] if entries['v15'] else '',
            'v15_role': entries['v15']['role'] if entries['v15'] else '',
            'v15_side': entries['v15']['side'] if entries['v15'] else '',
            'v15_guards': entries['v15']['guards'] if entries['v15'] else '',
            'v15_line': entries['v15']['line'] if entries['v15'] else '',
            'v21_handler': entries['v21']['handler'] if entries['v21'] else '',
            'v21_role': entries['v21']['role'] if entries['v21'] else '',
            'v21_side': entries['v21']['side'] if entries['v21'] else '',
            'v21_guards': entries['v21']['guards'] if entries['v21'] else '',
            'v21_line': entries['v21']['line'] if entries['v21'] else '',
        })
    path = OUT / 'gm-command-v15-v21-matrix-2026-12-03.csv'
    with path.open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)
    summary = {
        'schema': 'flyff-v5-v15-v21-gm-command-audit-v1',
        'sources': {version: {'path': str(SOURCES[version]), 'sha256': inv['sha256'], 'registrations': len(inv['rows'])} for version, inv in inventories.items()},
        'unique_names': len(rows),
        'v15_missing_from_v5': len(set(inventories['v15']['rows']) - set(inventories['v5']['rows'])),
        'v21_missing_from_v5': len(set(inventories['v21']['rows']) - set(inventories['v5']['rows'])),
        'shared_donor_missing_from_v5': len((set(inventories['v15']['rows']) & set(inventories['v21']['rows'])) - set(inventories['v5']['rows'])),
        'status_counts': {status: sum(row['status'] == status for row in rows) for status in sorted(set(row['status'] for row in rows))},
        'matrix': str(path),
        'limits': 'Registry/guard inventory, not handler behavior or gameplay proof. Feature guards may be conditional on parent project macros; source review required before port.'
    }
    (OUT / 'gm-command-v15-v21-summary-2026-12-03.json').write_text(json.dumps(summary, ensure_ascii=False, indent=2), encoding='utf-8')
    print(json.dumps({k: v for k, v in summary.items() if k != 'sources'}, indent=2))


if __name__ == '__main__':
    main()
