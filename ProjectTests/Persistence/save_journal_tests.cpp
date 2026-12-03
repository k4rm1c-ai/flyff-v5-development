#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../../Source/Program/_Database/SaveJournal.h"

static unsigned checks = 0;
static void Check(bool ok, const char* name)
{
    ++checks;
    if (!ok) { fprintf(stderr, "FAIL: %s\n", name); exit(1); }
}
int main()
{
    PLAYER_SAVE_JOB original;
    original.playerId = 123;
    original.serverId = 1;
    original.statements.push_back("CHARACTER_STR 'U1','000123','01'");
    original.statements.push_back("MESSENGER_STR 'A1','000123','01','000456'");
    original.expLog = "LOG_STR 'L1'";
    std::vector<BYTE> bytes;
    Check(SaveJournal::Encode(original, bytes) != FALSE, "encode valid snapshot");
    PLAYER_SAVE_JOB decoded;
    Check(SaveJournal::Decode(bytes, decoded) != FALSE, "decode valid snapshot");
    Check(decoded.playerId == 123 && decoded.serverId == 1
        && decoded.statements == original.statements && decoded.expLog == original.expLog, "round trip all fields");
    for (size_t length = 0; length < bytes.size(); ++length)
    {
        std::vector<BYTE> shortRecord(bytes.begin(), bytes.begin() + length);
        Check(!SaveJournal::Decode(shortRecord, decoded), "reject every truncated record boundary");
    }
    for (size_t offset = 0; offset < bytes.size(); ++offset)
    {
        std::vector<BYTE> corrupt(bytes);
        corrupt[offset] ^= 1;
        Check(!SaveJournal::Decode(corrupt, decoded), "reject single-byte corruption");
    }
    PLAYER_SAVE_JOB invalid(original);
    invalid.statements[0].assign("bad\0sql", 7);
    Check(!SaveJournal::Encode(invalid, bytes), "reject embedded NUL in SQL");
    invalid = original;
    invalid.statements[0].assign(SaveJournal::MAX_STATEMENT_BYTES + 1, 'x');
    Check(!SaveJournal::Encode(invalid, bytes), "reject oversized SQL statement");
    invalid = original;
    invalid.statements.resize(SaveJournal::MAX_STATEMENTS + 1, "SELECT 1");
    Check(!SaveJournal::Encode(invalid, bytes), "reject oversized command count");
    invalid = original;
    invalid.playerId = 0;
    Check(!SaveJournal::Encode(invalid, bytes), "reject missing owner");
    Check(SaveJournal::Persist(original) != FALSE, "flush and atomically publish pending file");
    std::vector<PLAYER_SAVE_JOB*> recovered;
    Check(SaveJournal::Recover(recovered, 1) && recovered.size() == 1, "recover pending save");
    Check(recovered[0]->statements == original.statements, "recovery retains immutable SQL");
    for (size_t i = 0; i < recovered.size(); ++i) delete recovered[i];
    recovered.clear();
    Check(!SaveJournal::Recover(recovered, 2), "reject wrong-server recovery");
    for (size_t i = 0; i < recovered.size(); ++i) delete recovered[i];
    recovered.clear();
    Check(SaveJournal::Acknowledge(original) != FALSE, "retire committed record");
    Check(SaveJournal::Recover(recovered, 1) && recovered.empty(), "do not replay acknowledged record");
    HANDLE incomplete = CreateFileA("PendingSaves\\incomplete.save.tmp", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    Check(incomplete != INVALID_HANDLE_VALUE, "make interrupted temporary record");
    CloseHandle(incomplete);
    Check(SaveJournal::Recover(recovered, 1) && recovered.empty(), "ignore uncommitted temporary record");
    DeleteFileA("PendingSaves\\incomplete.save.tmp");
    printf("PASS: %u journal checks; no database connections made\n", checks);
    return 0;
}
