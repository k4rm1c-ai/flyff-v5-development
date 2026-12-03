#include <windows.h>
#include <cstdio>
#include <cstring>
#include <share.h>
#include <string>
#include "../SaveAudit069.h"

static bool Check(const char* path, const char* expected)
{
    char id[SaveAudit069::JOB_ID_BYTES] = {};
    const bool valid = SaveAudit069::JobId(path, id) != FALSE;
    return expected ? valid && strcmp(id, expected) == 0 : !valid;
}

int main()
{
    const char* oldId = "0123456789abcdef";
    const char* newId = "0123456789abcdef-00112233445566778899aabbccddeeff";
    if (!Check("PendingSaves\\0123456789abcdef.save", oldId) ||
        !Check("PendingSavesV2\\0123456789abcdef-00112233445566778899aabbccddeeff.fvs2", newId) ||
        !Check("PendingSaves\\0123456789abcdeg.save", NULL) ||
        !Check("PendingSavesV2\\0123456789abcdef_00112233445566778899aabbccddeeff.fvs2", NULL) ||
        !Check("PendingSavesV2\\0123456789abcdef-00112233445566778899aabbccddeefg.fvs2", NULL) ||
        !Check("PendingSavesV2\\0123456789abcdef-00112233445566778899aabbccddeeff.save", NULL) ||
        !Check(NULL, NULL)) return 1;

    SaveAudit069::Record(1, 2, 1, "sql_committed", "PendingSaves\\0123456789abcdef.save");
    SaveAudit069::Record(1, 2, 1, "journal_retired",
        "PendingSavesV2\\0123456789abcdef-00112233445566778899aabbccddeeff.fvs2");
    if (!SaveAudit069::Flush(5000)) return 2;

    char filename[MAX_PATH] = {};
    DWORD length = GetModuleFileNameA(NULL, filename, MAX_PATH);
    if (!length || length >= MAX_PATH) return 3;
    while (length && filename[length - 1] != '\\' && filename[length - 1] != '/') --length;
    strcpy_s(filename + length, MAX_PATH - length, "SaveAudit.jsonl");
    FILE* file = _fsopen(filename, "rb", _SH_DENYNO);
    if (!file) return 4;
    char line[SaveAudit069::LINE_BYTES] = {};
    bool foundOld = false, foundNew = false;
    while (fgets(line, sizeof(line), file))
    {
        std::string row(line);
        if (row.find("\"job\":\"0123456789abcdef\"") != std::string::npos &&
            row.find("\"event\":\"sql_committed\"") != std::string::npos) foundOld = true;
        if (row.find("\"job\":\"0123456789abcdef-00112233445566778899aabbccddeeff\"") != std::string::npos &&
            row.find("\"event\":\"journal_retired\"") != std::string::npos) foundNew = true;
    }
    fclose(file);
    return foundOld && foundNew ? 0 : 5;
}
