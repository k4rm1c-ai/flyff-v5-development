from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace

import database_health as health


def test_read_only_health_contract():
    query = health.sql_query()
    assert "COUNT_BIG(*)" in query
    assert "sys.parameters" in query
    assert not any(word in query.upper().split() for word in
                   ("INSERT", "UPDATE", "DELETE", "MERGE", "DROP", "ALTER", "CREATE"))
    output = "\n".join((
        "DB|ACCOUNT_DBF|ONLINE", "DB|CHARACTER_01_DBF|ONLINE",
        "TABLE|SAVE_IDEMPOTENCY_V2|7", "TABLE|PK_GROUND_FVS2_V1|MISSING",
        "PROC|EXP_BOX_SAVE_GUARD_V1|@owner|int",
        "PROC|EXP_BOX_SAVE_GUARD_V1|@revision|bigint",
        "PROC|PK_FVS2_DROP_STAGE_V1|MISSING|"))
    calls = []

    def runner(argv, **kwargs):
        calls.append((argv, kwargs))
        return SimpleNamespace(stdout=output)

    with TemporaryDirectory() as temporary:
        root = Path(temporary) / "FlyffOriginalV5"
        (root / "Server/Resource").mkdir(parents=True)
        result = health.snapshot(root, dsn=lambda: r"lpc:localhost\CIFRAPORTDEV", runner=runner)
    assert result["read_only"] and result["database"] == "CHARACTER_01_DBF"
    assert result["tables"][0]["rows"] == 7
    assert not next(row for row in result["tables"] if row["name"] == "PK_GROUND_FVS2_V1")["present"]
    assert len(result["procedures"][0]["parameters"]) == 2
    argv, kwargs = calls[0]
    assert "-E" in argv and "-b" in argv and "-Q" in argv
    assert "-U" not in argv and "-P" not in argv
    assert kwargs["timeout"] <= 12


if __name__ == "__main__":
    test_read_only_health_contract()
    print("PASS: Original database health read-only contract")
