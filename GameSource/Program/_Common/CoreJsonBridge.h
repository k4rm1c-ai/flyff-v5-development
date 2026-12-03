#pragma once
#include <stdint.h>
#include <stddef.h>
// A narrow, non-owning view. Only CoreJsonClose destroys a staged session.
struct CoreJsonSession;
union CoreJsonValue { int64_t integer; float real; };
struct CoreJsonRow {
    CoreJsonValue values[159];
    char name[64], english[32], icon[64], textFile[64], command[128];
};
// 0 means absent opt-in directory, 1 means completely staged, -1 means rejected.
int CoreJsonOpen(const char* project, int language, unsigned codepage,
    int includeEnglish, CoreJsonSession** out, char* error, size_t capacity) noexcept;
void CoreJsonClose(CoreJsonSession* session) noexcept;
const CoreJsonRow* CoreJsonRows(const CoreJsonSession* session, unsigned table, size_t* count) noexcept;
bool CoreJsonReceipt(const CoreJsonSession* session) noexcept;
struct CoreJsonScope {
    CoreJsonSession* session = nullptr;
    ~CoreJsonScope() { CoreJsonClose(session); }
    CoreJsonScope() = default;
    CoreJsonScope(const CoreJsonScope&) = delete;
    CoreJsonScope& operator=(const CoreJsonScope&) = delete;
};
