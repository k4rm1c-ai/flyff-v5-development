"""Read-only, allowlisted source-intelligence catalog for the Studio."""
from __future__ import annotations

import hashlib
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
import studio_profile as workspace_profile
WORK = workspace_profile.WORK
REPAIR = workspace_profile.REPAIR
KNOWLEDGE = REPAIR / "CodebaseKnowledge"
ORIGINAL_KNOWLEDGE = HERE.parent / "Docs" / "knowledge"
if not ORIGINAL_KNOWLEDGE.is_dir():
    ORIGINAL_KNOWLEDGE = HERE.parent / "ProjectDocs" / "Original" / "knowledge"

# A deliberate allowlist: this is documentation, never arbitrary source browsing.
SOURCES = [
    (ORIGINAL_KNOWLEDGE / "PROJECT-PHASES-2026-12-02.md", "Phase 00 to end", "historical plan", "2026-12-02"),
    (ORIGINAL_KNOWLEDGE / "10_ROADMAP-PHASE-INTELLIGENCE.md", "Phase intelligence roadmap", "historical plan", ""),
    (ORIGINAL_KNOWLEDGE / "PHASE-EVIDENCE-AUDIT-2026-12-03.md", "Phase evidence audit", "historical comparison", "2026-12-03"),
    (ORIGINAL_KNOWLEDGE / "PHASE00-TO-CURRENT-INTEGRATION-AUDIT.md", "Phase integration audit", "historical comparison", "2026-12-03"),
    (ORIGINAL_KNOWLEDGE / "PHASE06-ACCEPTANCE-B067.md", "Phase 06 B067 acceptance", "historical QA", ""),
    (WORK / "PENDING-WORK-2026-12-03.md", "Current pending work", "current working checklist", "2026-12-03"),
    (WORK / "CURRENT-TASK-LEDGER.md", "Earlier task ledger", "historical ledger", "2026-12-02"),
    (KNOWLEDGE / "FINAL_REPORT.md", "Codebase intelligence report", "historical analysis", ""),
    (KNOWLEDGE / "STATUS.md", "Investigation status", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "01_ARCHITECTURE.md", "Architecture", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "02_BUILD.md", "Build ownership", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "03_NETWORK.md", "Network contracts", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "04_PERSISTENCE.md", "Persistence", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "05_GAMEPLAY.md", "Gameplay", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "06_SIMULATION_CLIENT.md", "Client and simulation", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "07_RESOURCES_SCRIPT.md", "Resources and scripts", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "08_OWNERSHIP_CONCURRENCY.md", "Ownership and concurrency", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "09_VERIFICATION.md", "Verification", "historical analysis", ""),
    (KNOWLEDGE / "docs" / "10_ROADMAP.md", "Earlier roadmap", "historical plan", ""),
    (KNOWLEDGE / "docs" / "29_CURRENT_INTELLIGENCE_AND_REFACTORING_BOUNDARY.md", "Refactoring boundary", "historical analysis", ""),
    (WORK / "Tools" / "RiokaEditor_Intelligence_2026-12-03.md", "Rioka editor intelligence", "donor comparison", "2026-12-03"),
    (WORK / "Tools" / "RiokaDatabase_Comparison_2026-12-03.md", "Rioka database comparison", "donor comparison", "2026-12-03"),
    (WORK / "Tools" / "RiokaProcedure_Matrix_2026-12-03.md", "Rioka procedure matrix", "donor comparison", "2026-12-03"),
    (HERE / "RESOURCE-STUDIO-SCOPE.md", "Resource Studio scope", "current tool specification", "2026-12-03"),
    (HERE / "AI-AUTHORING-CONTRACT.md", "AI authoring contract", "current tool specification", "2026-12-03"),
    (HERE / "STUDIO-SUITE-MAP.md", "Studio suite folder map", "current tool specification", "2026-12-03"),
    (HERE / "WORKSPACE-INVENTORY-2026-12-03.md", "Whole-project folder inventory", "metadata scan", "2026-12-03"),
    (HERE / "PRIVATE-GIT-BOUNDARY-2026-12-03.md", "Private Git boundary audit", "current working plan", "2026-12-03"),
    (HERE / "PHASE-EVIDENCE-AUDIT-2026-12-03.md", "Phase evidence audit", "current evidence comparison", "2026-12-03"),
    (HERE / "PREPHASE-BASELINE-AUDIT-2026-12-03.md", "Pre-Phase-00 runtime baseline", "current provenance audit", "2026-12-03"),
    (HERE / "CANONICAL-SOURCE-AUDIT-2026-12-03.md", "Canonical source comparison", "current promotion audit", "2026-12-03"),
    (HERE / "RESOURCE-PROMOTION-AUDIT-2026-12-03.md", "Canonical resource comparison", "current promotion audit", "2026-12-03"),
    (HERE / "CANONICAL-DATABASE-AUDIT-2026-12-03.md", "Canonical database comparison", "current promotion audit", "2026-12-03"),
    (HERE / "SAVE-GATE-AUDIT-2026-12-03.md", "FVS2 save gate audit", "current release gate", "2026-12-03"),
    (HERE / "PROMOTION-CONTRACT.md", "Canonical promotion gates", "current release contract", "2026-12-03"),
    (HERE / "ASSET-STORAGE-PLAN.md", "Binary asset storage plan", "current release plan", "2026-12-03"),
]

CURRENT_PHASE_NOTES = {
    '00': 'Source inventory exists; exhaustive semantics and runtime coverage remain open.',
    '01': 'Historical 9/9 build; newer combined candidate still needs a clean build.',
    '02': 'Batch041 stabilization counts are supported; live behavior gates remain.',
    '03': 'FVS2 ordinary-save activation and failure/rejoin checks remain open.',
    '04': 'Copied resource registry and Studio editors advanced; full semantic export remains open.',
    '05': 'Four native JSON tables are historical; new families need loader tests.',
    '06': 'Catcher and later UI/pet checks have user passes; Messenger typing and combined save QA remain.',
    '07': 'Release hardening and rollback matrix remain open.',
    '08': 'Resource tooling advanced; engine refactor is not complete.',
    '09': 'No current x64 parity build in the reviewed evidence.',
    '10': 'Additional platforms remain optional and unverified.',
    'End': 'Maintained release gate remains open.',
}

# Include the full authored intelligence series and top-level batch handoffs.
# These are still documentation snapshots, never evidence of active binaries.
_listed = {path for path, *_ in SOURCES}
_selected_entry_points = set(_listed)
for _path in sorted((KNOWLEDGE / "docs").glob("[0-9][0-9]_*.md")):
    if _path not in _listed:
        SOURCES.append((_path, _path.stem.replace('_', ' ').title(), "historical analysis", ""))
for _path in sorted(WORK.glob("*.md")):
    if _path not in _listed:
        _kind = "historical batch handoff" if _path.name.startswith("README-BATCH") else "working report (date/status unverified)"
        SOURCES.append((_path, _path.stem.replace('_', ' ').replace('-', ' ').title(), _kind, ""))


def document_catalog() -> list[dict]:
    result = []
    for path, title, provenance, date in SOURCES:
        if not path.is_file():
            continue
        raw = path.read_bytes()
        if path.is_relative_to(ORIGINAL_KNOWLEDGE):
            scope, anchor = 'original_knowledge', ORIGINAL_KNOWLEDGE
        else:
            scope, anchor = ('repair', REPAIR) if path.is_relative_to(REPAIR) else ('studio', HERE)
        relative = str(path.relative_to(anchor)).replace('\\', '/')
        key = hashlib.sha256(f'{scope}:{relative}'.encode()).hexdigest()[:20]
        result.append({"id": key, "title": title, "scope": scope, "relative_path": relative,
                       "provenance": provenance, "evidence_date": date or "not recorded",
                       "sha256": hashlib.sha256(raw).hexdigest(), "bytes": len(raw),
                       "index_scope": "selected entry point" if path in _selected_entry_points else "metadata indexed; content not reviewed here",
                       "scope_note": "Documentation snapshot; inspect owning source and active build before relying on behavior."})
    return result


def document(key: str) -> dict:
    row = next((row for row in document_catalog() if row['id'] == key), None)
    if row is None:
        raise ValueError("Unknown document ID")
    anchor = (ORIGINAL_KNOWLEDGE if row['scope'] == 'original_knowledge' else
              REPAIR if row['scope'] == 'repair' else HERE)
    path = (anchor / row['relative_path']).resolve()
    if not path.is_relative_to(anchor.resolve()):
        raise ValueError("Document path escapes selected source")
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != row['sha256']:
        raise ValueError("Document changed during read")
    if len(raw) > 100_000:
        raise ValueError("Document exceeds preview limit")
    return {**row, "content": raw.decode('utf-8-sig', errors='replace')}


def phases() -> list[dict]:
    """The authored phase map is evidence, not a reconstructed completion claim."""
    path = ORIGINAL_KNOWLEDGE / "PROJECT-PHASES-2026-12-02.md"
    if not path.is_file():
        path = REPAIR / "PROJECT-PHASES.md"
    if not path.is_file():
        # The installed Original keeps the dated evidence audit, not the old
        # repair-workspace phase plan. Use that authored table as the fallback.
        audit = HERE / "PHASE-EVIDENCE-AUDIT-2026-12-03.md"
        if not audit.is_file():
            return []
        output = []
        for line in audit.read_text(encoding='utf-8-sig').splitlines():
            if not line.startswith('| '):
                continue
            cells = [cell.strip() for cell in line.strip('|').split('|')]
            if len(cells) != 3 or not re.match(r'^(?:\d\d|End)\b', cells[0]):
                continue
            output.append({"phase": cells[0], "purpose": "Dated phase evidence",
                           "reported_status": cells[1], "completion_gate": "Review current Original runtime and QA evidence.",
                           "evidence_date": "2026-12-03", "provenance": audit.name,
                           "verification": "Historical comparison; current source and runtime may have advanced.",
                           "current_evidence": cells[2]})
        return output
    output = []
    for line in path.read_text(encoding='utf-8-sig').splitlines():
        if not line.startswith('| ') or line.startswith('| ---') or line.startswith('| Phase '):
            continue
        cells = [re.sub(r'\*\*', '', cell.strip()) for cell in line.strip('|').split('|')]
        if len(cells) != 4:
            continue
        first = cells[0]
        if not re.match(r'^(\d\d|End)\b', first):
            continue
        output.append({"phase": first, "purpose": cells[1], "reported_status": cells[2],
                       "completion_gate": cells[3], "evidence_date": "2026-12-02",
                       "provenance": "PROJECT-PHASES.md historical working map",
                       "verification": "current note is a separate 2026-12-03 evidence comparison",
                       "current_evidence": CURRENT_PHASE_NOTES.get(first.split()[0], 'No current evidence note.')})
    return output


def index(query: str = '') -> dict:
    if len(query) > 200:
        raise ValueError('Search too long')
    docs = document_catalog()
    if query:
        word = query.casefold()
        docs = [row for row in docs if word in (' '.join([row['title'], row['relative_path'], row['provenance']])).casefold()]
    return {"schema": "flyff-source-center-v1", "read_only": True,
            "documents": docs, "phases": phases(),
            "boundary": "Phase statuses are dated working-map reports. Staged code, copied runtime and live runtime are distinct."}
