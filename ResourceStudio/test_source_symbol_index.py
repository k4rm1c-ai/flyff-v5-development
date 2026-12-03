from pathlib import Path
from tempfile import TemporaryDirectory

import source_symbol_index as index


def test_source_symbols_and_references():
    with TemporaryDirectory() as temporary:
        root = Path(temporary)
        world = root / "Source/Program/WorldServer"
        world.mkdir(parents=True)
        (world / "DPCoreClient.cpp").write_text(
            "#define PACKETTYPE_GM_REBUFF 0x123\n"
            "void CDPCoreClient::SendGMRebuff(int target) {\n"
            "  Send(PACKETTYPE_GM_REBUFF);\n}\n", encoding="ascii")
        migration = root / "Database/PendingMigrations"
        migration.mkdir(parents=True)
        (migration / "GM.sql").write_text(
            "CREATE PROCEDURE dbo.LoadGMRebuff AS SELECT 1\n", encoding="ascii")
        assert {row["kind"] for row in index.declarations("rebuff", root)["results"]} == {
            "packet", "function", "sql procedure"}
        refs = index.references("PACKETTYPE_GM_REBUFF", root)
        assert len(refs["results"]) == 2
        assert all(row["path"].startswith("Source/Program/") for row in refs["results"])
        for invalid in ("a", "../secret", "x; del", "A" * 81):
            try:
                index.references(invalid, root)
            except ValueError:
                pass
            else:
                raise AssertionError(f"unsafe symbol accepted: {invalid}")
        (root / "Source/Program/WorldServer/huge.cpp").write_bytes(b"x" * (index.MAX_BYTES + 1))
        assert not index.declarations("huge", root)["results"]

        git_root = root / "git"
        git_world = git_root / "GameSource/Program/WorldServer"
        git_world.mkdir(parents=True)
        (git_world / "World.cpp").write_text("void CWorld::Join() {}\n", encoding="ascii")
        git_migrations = git_root / "GameDatabase/Original/PendingMigrations"
        git_migrations.mkdir(parents=True)
        (git_migrations / "join.sql").write_text("CREATE PROC dbo.JoinWorld AS SELECT 1\n", encoding="ascii")
        assert index.declarations("Join", git_root)["results"]
        assert index.references("JoinWorld", git_root)["results"]


if __name__ == "__main__":
    test_source_symbols_and_references()
    print("PASS: bounded source symbol and reference map")
