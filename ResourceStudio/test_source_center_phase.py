from pathlib import Path
from tempfile import TemporaryDirectory

import source_center


def test_installed_phase_timeline():
    rows = source_center.index()["phases"]
    assert len(rows) == 12
    assert rows[0]["phase"].startswith("00")
    assert rows[-1]["phase"].startswith("End")
    assert all(row["evidence_date"] and row["provenance"] for row in rows)
    docs = source_center.index()["documents"]
    original = [row for row in docs if row["scope"] == "original_knowledge"]
    assert len(original) >= 5
    phase_doc = next(row for row in original if row["title"] == "Phase 00 to end")
    assert "| Phase |" in source_center.document(phase_doc["id"])["content"]
    page = (Path(__file__).resolve().parent / "source-center.html").read_text(encoding="utf-8")
    assert "Dated reported status" in page and "Dated evidence note" in page


def test_audit_fallback_when_plan_missing():
    with TemporaryDirectory() as temporary:
        root = Path(temporary)
        (root / "PHASE-EVIDENCE-AUDIT-2026-12-03.md").write_text(
            "| Phase | Dated status | Current evidence boundary |\n"
            "| --- | --- | --- |\n"
            "| 00 Intelligence | historical | source audit |\n", encoding="utf-8")
        old_knowledge, old_repair, old_here = (source_center.ORIGINAL_KNOWLEDGE,
                                               source_center.REPAIR, source_center.HERE)
        try:
            source_center.ORIGINAL_KNOWLEDGE = root
            source_center.REPAIR = root
            source_center.HERE = root
            rows = source_center.phases()
            assert len(rows) == 1 and rows[0]["phase"] == "00 Intelligence"
        finally:
            source_center.ORIGINAL_KNOWLEDGE = old_knowledge
            source_center.REPAIR = old_repair
            source_center.HERE = old_here


if __name__ == "__main__":
    test_installed_phase_timeline()
    test_audit_fallback_when_plan_missing()
    print("PASS: installed and fallback phase timeline")
