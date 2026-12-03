#ifndef FV5_FVS2_TEST_PROFILE_236_H
#define FV5_FVS2_TEST_PROFILE_236_H

// B236 is a disposable copied-runtime test build, never a normal-runtime release.
#include <windows.h>
#include <string>
#include <ctype.h>
#include <string.h>

namespace Fvs2TestProfile236 {
inline bool AllowedPathAndProfile(std::string path, const char* selected) {

#ifdef __FV5_EXPBOX_QA_PROFILE
    if (!selected || strcmp(selected, "FV5ORIG_MIGRATION_QA") != 0) return false;
#else
    if (!selected || strcmp(selected, "FV5ISO187_CHR") != 0) return false;
#endif
    for (size_t i = 0; i < path.size(); ++i)
        path[i] = static_cast<char>(tolower(static_cast<unsigned char>(path[i])));
    return path.find("\\fulldbclone175\\runtimebase\\server\\resource\\") != std::string::npos;
}

inline bool CopiedCharacterDsnTargets187() {
    HKEY key = NULL;
#ifdef __FV5_EXPBOX_QA_PROFILE
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\ODBC\\ODBC.INI\\FV5EXPBOX_QA_CHAR",
                      0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
#else
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\ODBC\\ODBC.INI\\FV5ISO175_CHAR",
                      0, KEY_QUERY_VALUE | KEY_WOW64_32KEY, &key) != ERROR_SUCCESS) return false;
#endif
    char database[128] = {0};
    char server[128] = {0};
    DWORD databaseSize = sizeof(database), serverSize = sizeof(server);
    DWORD databaseType = 0, serverType = 0;
    const LONG databaseResult = RegQueryValueExA(key, "Database", NULL, &databaseType,
                                                  reinterpret_cast<LPBYTE>(database), &databaseSize);
    const LONG serverResult = RegQueryValueExA(key, "Server", NULL, &serverType,
                                                reinterpret_cast<LPBYTE>(server), &serverSize);
    RegCloseKey(key);
    return databaseResult == ERROR_SUCCESS && serverResult == ERROR_SUCCESS &&
           databaseType == REG_SZ && serverType == REG_SZ &&
           databaseSize > 0 && databaseSize < sizeof(database) &&
           serverSize > 0 && serverSize < sizeof(server) &&

#ifdef __FV5_EXPBOX_QA_PROFILE
           strcmp(database, "FV5ORIG_MIGRATION_QA") == 0 &&
           strcmp(server, "lpc:localhost\\CIFRAPORTDEV") == 0;
#else
           strcmp(database, "FV5ISO187_CHR") == 0 &&
           strcmp(server, "lpc:.\\FLYFFV5DEV") == 0;
#endif
}

// The final Original profile has its own build flag and exact runtime target.
inline bool OriginalPathAndProfile(std::string path, const char* selected) {
    if (!selected || strcmp(selected, "CHARACTER_01_DBF") != 0) return false;
    for (size_t i = 0; i < path.size(); ++i)
        path[i] = static_cast<char>(tolower(static_cast<unsigned char>(path[i])));
    return path == "c:\\users\\jenca\\flyfforiginalv5\\server\\resource\\worldserver.exe" ||
           path == "c:\\users\\jenca\\flyfforiginalv5\\server\\resource\\databaseserver.exe";
}

inline bool OriginalCharacterDsnTargetsCharacter01() {
    HKEY key = NULL;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\ODBC\\ODBC.INI\\v5orig_character01",
                      0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
    char database[128] = {0};
    char server[128] = {0};
    DWORD databaseSize = sizeof(database), serverSize = sizeof(server);
    DWORD databaseType = 0, serverType = 0;
    const LONG databaseResult = RegQueryValueExA(key, "Database", NULL, &databaseType,
                                                  reinterpret_cast<LPBYTE>(database), &databaseSize);
    const LONG serverResult = RegQueryValueExA(key, "Server", NULL, &serverType,
                                                reinterpret_cast<LPBYTE>(server), &serverSize);
    RegCloseKey(key);
    return databaseResult == ERROR_SUCCESS && serverResult == ERROR_SUCCESS &&
           databaseType == REG_SZ && serverType == REG_SZ &&
           databaseSize > 0 && databaseSize < sizeof(database) &&
           serverSize > 0 && serverSize < sizeof(server) &&
           strcmp(database, "CHARACTER_01_DBF") == 0 &&
           strcmp(server, "lpc:localhost\\CIFRAPORTDEV") == 0;
}

inline const char* ExpectedDatabase() {
#if defined(__FV5_TEST_FVS2_236) && !defined(__FV5_FINAL_FVS2)
#ifdef __FV5_EXPBOX_QA_PROFILE
    return "FV5ORIG_MIGRATION_QA";
#else
    return "FV5ISO187_CHR";
#endif
#elif defined(__FV5_FINAL_FVS2) && !defined(__FV5_TEST_FVS2_236)
    return "CHARACTER_01_DBF";
#else
    return "";
#endif
}

inline const char* ExpectedDsn() {
#if defined(__FV5_TEST_FVS2_236) && !defined(__FV5_FINAL_FVS2)
#ifdef __FV5_EXPBOX_QA_PROFILE
    return "FV5EXPBOX_QA_CHAR";
#else
    return "FV5ISO175_CHAR";
#endif
#elif defined(__FV5_FINAL_FVS2) && !defined(__FV5_TEST_FVS2_236)
    return "v5orig_character01";
#else
    return "";
#endif
}

inline bool CharacterDsnMatchesProfile() {
#if defined(__FV5_TEST_FVS2_236) && !defined(__FV5_FINAL_FVS2)
    return CopiedCharacterDsnTargets187();
#elif defined(__FV5_FINAL_FVS2) && !defined(__FV5_TEST_FVS2_236)
    return OriginalCharacterDsnTargetsCharacter01();
#else
    return false;
#endif
}

inline bool AllowedExecutable() {
#if defined(__FV5_TEST_FVS2_236) && defined(__FV5_FINAL_FVS2)
    return false;
#elif defined(__FV5_FINAL_FVS2)
    char selected[64] = {0};
    const DWORD selectedLength = GetEnvironmentVariableA("FV5_FVS2_ORIGINAL_PROFILE", selected, sizeof(selected));
    if (selectedLength == 0 || selectedLength >= sizeof(selected)) return false;
    char module[MAX_PATH] = {0};
    const DWORD length = GetModuleFileNameA(NULL, module, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return false;
    return OriginalPathAndProfile(std::string(module, length), selected) &&
           OriginalCharacterDsnTargetsCharacter01();
#elif !defined(__FV5_TEST_FVS2_236)
    return false;
#else
    char selected[64] = {0};
    const DWORD selectedLength = GetEnvironmentVariableA("FV5_FVS2_DISPOSABLE_PROFILE", selected, sizeof(selected));
    if (selectedLength == 0 || selectedLength >= sizeof(selected)) return false;

    char module[MAX_PATH] = {0};
    const DWORD length = GetModuleFileNameA(NULL, module, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return false;
    return AllowedPathAndProfile(std::string(module, length), selected) &&
           CopiedCharacterDsnTargets187();
#endif
}
}

#endif
