// Standalone test shim. Production Query.cpp is compiled unchanged below it.
#pragma once
#include <windows.h>
#include <tchar.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
typedef __int64 EXPINTEGER;
#define SAFE_DELETE_ARRAY(p) do { delete[] (p); (p) = NULL; } while (0)
#define TRACE(...) ((void)0)
#include "../../Source/Program/_Database/Query.h"
