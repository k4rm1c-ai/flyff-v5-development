#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Compile the actual production wrapper against deterministic ODBC fault hooks.
#define SQLAllocHandle TestAllocHandle
#define SQLFreeHandle TestFreeHandle
#define SQLSetEnvAttr TestSetEnvAttr
#define SQLSetConnectAttr TestSetConnectAttr
#define SQLConnect TestConnect
#define SQLDriverConnect TestDriverConnect
#define SQLDisconnect TestDisconnect
#define SQLExecDirect TestExecDirect
#define SQLNumResultCols TestNumResultCols
#define SQLBindCol TestBindCol
#define SQLDescribeCol TestDescribeCol
#define SQLFetch TestFetch
#define SQLMoreResults TestMoreResults
#define SQLCloseCursor TestCloseCursor
#define SQLFreeStmt TestFreeStmt
#define SQLEndTran TestEndTran
#define SQLGetDiagRec TestGetDiagRec
#include "../../Source/Program/_Database/Query.cpp"

static int liveHandles, allocated, released, executions, commits, rollbacks, checks;
static int failedAllocation, explicitBegins, manualCommitRequests;
static SQLPOINTER boundTarget;
static SQLLEN boundCapacity, payloadLength;
static SQLLEN* boundIndicator;
static bool simulatePayload, fetchWarning, truncationDiagnostic;
static bool failConnect, failExec, failColumns, failBind, failDescribe, failFetch;
static bool failMore, failCommit, failAutoCommitReset, failAutoCommitOff;
static void Check(bool value, const char* name)
{
    ++checks;
    if (!value) { fprintf(stderr, "FAIL: %s\n", name); exit(1); }
}
static void Reset()
{
    Check(liveHandles == 0, "all handles released before next case");
    executions = commits = rollbacks = explicitBegins = manualCommitRequests = 0;
    boundTarget = NULL; boundIndicator = NULL; boundCapacity = payloadLength = 0;
    simulatePayload = fetchWarning = truncationDiagnostic = false;
    failedAllocation = 0;
    failConnect = failExec = failColumns = failBind = failDescribe = failFetch = false;
    failMore = failCommit = failAutoCommitReset = failAutoCommitOff = false;
}
SQLRETURN SQL_API TestAllocHandle(SQLSMALLINT type, SQLHANDLE, SQLHANDLE* result)
{
    if (failedAllocation == type) { *result = SQL_NULL_HANDLE; return SQL_ERROR; }
    *result = reinterpret_cast<SQLHANDLE>(static_cast<ULONG_PTR>(++allocated));
    ++liveHandles;
    return SQL_SUCCESS;
}
SQLRETURN SQL_API TestFreeHandle(SQLSMALLINT, SQLHANDLE handle)
{
    if (handle) { --liveHandles; ++released; }
    return SQL_SUCCESS;
}
SQLRETURN SQL_API TestSetEnvAttr(SQLHENV, SQLINTEGER, SQLPOINTER, SQLINTEGER) { return SQL_SUCCESS; }
SQLRETURN SQL_API TestSetConnectAttr(SQLHDBC, SQLINTEGER attribute, SQLPOINTER value, SQLINTEGER)
{
    if (attribute == SQL_ATTR_AUTOCOMMIT && value == reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_OFF))
    {
        ++manualCommitRequests;
        return failAutoCommitOff ? SQL_ERROR : SQL_SUCCESS;
    }
    return failAutoCommitReset && attribute == SQL_ATTR_AUTOCOMMIT
        && value == reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_ON) ? SQL_ERROR : SQL_SUCCESS;
}
SQLRETURN SQL_API TestConnect(SQLHDBC, SQLCHAR*, SQLSMALLINT, SQLCHAR*, SQLSMALLINT, SQLCHAR*, SQLSMALLINT)
{ return failConnect ? SQL_ERROR : SQL_SUCCESS; }
SQLRETURN SQL_API TestDriverConnect(SQLHDBC, SQLHWND, SQLCHAR*, SQLSMALLINT, SQLCHAR*, SQLSMALLINT, SQLSMALLINT*, SQLUSMALLINT)
{ return failConnect ? SQL_ERROR : SQL_SUCCESS; }
SQLRETURN SQL_API TestDisconnect(SQLHDBC) { return SQL_SUCCESS; }
SQLRETURN SQL_API TestExecDirect(SQLHSTMT, SQLCHAR* text, SQLINTEGER)
{
    if (!strcmp(reinterpret_cast<char*>(text), "BEGIN TRANSACTION"))
    {
        ++explicitBegins;
        return SQL_ERROR; // Manual-commit mode already owns the transaction.
    }
    ++executions;
    return failExec ? SQL_ERROR : SQL_SUCCESS;
}
SQLRETURN SQL_API TestNumResultCols(SQLHSTMT, SQLSMALLINT* count)
{ *count = 1; return failColumns ? SQL_ERROR : SQL_SUCCESS; }
SQLRETURN SQL_API TestBindCol(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT, SQLPOINTER target, SQLLEN capacity, SQLLEN* indicator)
{
    if (failBind) return SQL_ERROR;
    boundTarget = target; boundCapacity = capacity; boundIndicator = indicator;
    strcpy(reinterpret_cast<char*>(target), "1");
    if (indicator) *indicator = 1;
    return SQL_SUCCESS;
}
SQLRETURN SQL_API TestDescribeCol(SQLHSTMT, SQLUSMALLINT, SQLCHAR* name, SQLSMALLINT, SQLSMALLINT*, SQLSMALLINT*, SQLULEN*, SQLSMALLINT*, SQLSMALLINT*)
{ strcpy(reinterpret_cast<char*>(name), "fError"); return failDescribe ? SQL_ERROR : SQL_SUCCESS; }
SQLRETURN SQL_API TestFetch(SQLHSTMT)
{
    if (failFetch) return SQL_ERROR;
    if (simulatePayload && boundTarget && boundCapacity > 0)
    {
        SQLLEN copied = payloadLength < boundCapacity - 1 ? payloadLength : boundCapacity - 1;
        memset(boundTarget, 'x', (size_t)copied);
        ((char*)boundTarget)[copied] = 0;
        if (boundIndicator) *boundIndicator = payloadLength;
    }
    return fetchWarning ? SQL_SUCCESS_WITH_INFO : SQL_SUCCESS;
}
SQLRETURN SQL_API TestMoreResults(SQLHSTMT) { return failMore ? SQL_ERROR : SQL_NO_DATA; }
SQLRETURN SQL_API TestCloseCursor(SQLHSTMT) { return SQL_SUCCESS; }
SQLRETURN SQL_API TestFreeStmt(SQLHSTMT, SQLUSMALLINT) { return SQL_SUCCESS; }
SQLRETURN SQL_API TestEndTran(SQLSMALLINT, SQLHANDLE, SQLSMALLINT completion)
{
    if (completion == SQL_COMMIT) { ++commits; return failCommit ? SQL_ERROR : SQL_SUCCESS; }
    ++rollbacks;
    return SQL_SUCCESS;
}
SQLRETURN SQL_API TestGetDiagRec(SQLSMALLINT, SQLHANDLE, SQLSMALLINT record, SQLCHAR* state, SQLINTEGER*, SQLCHAR*, SQLSMALLINT, SQLSMALLINT*)
{
    if (truncationDiagnostic && record == 1) { strcpy((char*)state, "01004"); return SQL_SUCCESS; }
    return SQL_NO_DATA;
}

int main()
{
    for (int stage = SQL_HANDLE_ENV; stage <= SQL_HANDLE_STMT; ++stage)
    {
        Reset(); failedAllocation = stage;
        { CQuery query; Check(!query.Connect(3, "test", "user", "password"), "allocation failure reported"); }
        Check(liveHandles == 0, "partial allocations cleaned");
    }
    Reset(); failConnect = true;
    {
        CQuery query;
        for (int i = 0; i < 100; ++i)
        {
            Check(!query.Connect(3, "test", "user", "password"), "connection outage reported");
            Check(liveHandles == 0, "no leaked handle across repeated connection failures");
        }
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password") != FALSE, "connect wrapper");
        failExec = true;
        Check(!query.Exec("UPDATE test SET value=value+1"), "mutation failure returned");
        Check(executions == 1, "failed mutation never automatically replayed");
    }
    Reset(); failAutoCommitOff = true;
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password"), "connect manual-commit failure case");
        CQueryTransaction transaction(query);
        Check(!transaction.IsActive(), "failed AUTOCOMMIT_OFF cannot begin a transaction");
        Check(manualCommitRequests == 1 && explicitBegins == 0 && executions == 0,
            "failed manual-commit setup sends no SQL");
        Check(!transaction.Commit() && commits == 0 && rollbacks == 0,
            "failed manual-commit setup cannot commit or roll back an unstarted transaction");
        Check(liveHandles == 0, "failed manual-commit setup disconnects and releases handles");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password"), "connect driver-owned transaction case");
        CQueryTransaction transaction(query);
        Check(manualCommitRequests == 1 && explicitBegins == 0 && executions == 0,
            "begin selects manual-commit mode without explicit BEGIN TRANSACTION");
        Check(transaction.IsActive(), "driver-owned transaction becomes active");
        Check(query.Exec("UPDATE test SET value=10"), "first statement starts the driver transaction");
        Check(transaction.Commit(), "driver-owned transaction commits");
        Check(commits == 1 && rollbacks == 0 && explicitBegins == 0 && executions == 1,
            "driver-owned transaction uses one statement and one ODBC commit");
    }
    for (int failure = 0; failure < 6; ++failure)
    {
        Reset();
        {
            CQuery query; Check(query.Connect(3, "test", "user", "password") != FALSE, "connect transaction test");
            {
                CQueryTransaction transaction(query);
                Check(transaction.IsActive() != FALSE, "begin transaction");
                if (failure == 0) failExec = true;
                if (failure == 1) failColumns = true;
                if (failure == 2) failBind = true;
                if (failure == 3) failDescribe = true;
                const BOOL executed = query.Exec("SELECT fError=1");
                if (failure < 4) Check(!executed, "statement/metadata failure returned");
                if (failure == 4) { failFetch = true; Check(!query.Fetch(), "fetch failure returned"); }
                if (failure == 5) { failMore = true; Check(!query.DrainResults(), "late procedure failure returned"); }
                Check(!transaction.Commit(), "failed batch cannot commit");
            }
            Check(rollbacks == 1 && commits == 0, "scope rolls failed transaction back");
        }
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password") != FALSE, "connect commit failure test");
        { CQueryTransaction transaction(query); Check(query.Exec("SELECT fError=1") != FALSE, "execute before lost commit response");
          failCommit = true; Check(!transaction.Commit(), "ambiguous commit not acknowledged"); }
        Check(commits == 1 && rollbacks == 1 && executions == 1, "no statement replay after ambiguous commit");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password") != FALSE, "connect success case");
        CQueryTransaction transaction(query);
        Check(query.Exec("SELECT fError=1") && query.Fetch() && query.GetInt("fError") == 1, "read successful operation status");
        failAutoCommitReset = true;
        Check(transaction.Commit() != FALSE, "acknowledged commit stays successful if idle reset fails");
        Check(commits == 1 && rollbacks == 0 && liveHandles == 0, "idle failure cleaned without replay");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password"), "connect inventory capacity case");
        Check(query.Exec("SELECT inventory"), "bind inventory capacity");
        Check(boundCapacity == 12000, "production default column supports 11999 content bytes plus NUL");
        simulatePayload = true; payloadLength = 11999;
        Check(query.Fetch(), "maximum saved inventory fetch accepted");
        char inventory[12000]; query.GetStr("fError", inventory);
        Check(strlen(inventory) == 11999 && inventory[11998] == 'x', "maximum inventory value round trips without prefix loss");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password") && query.Exec("SELECT oversized"), "bind oversized value");
        simulatePayload = true; payloadLength = 12000;
        Check(!query.Fetch(), "oversized indicator rejects partial default column even if driver reports success");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password"), "connect custom binding truncation case");
        char value[8]; SQLLEN length = 0;
        QUERY_BINDINFO binding = {SQL_C_CHAR, value, sizeof(value), &length};
        Check(query.Exec("SELECT custom", 1, &binding), "custom target bound");
        simulatePayload = fetchWarning = truncationDiagnostic = true; payloadLength = 20;
        Check(!query.Fetch(), "SQLSTATE01004 rejects truncated custom binding");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password") && query.Exec("SELECT warning"), "bind benign warning case");
        fetchWarning = true;
        Check(query.Fetch(), "nontruncation warning remains accepted");
    }
    Reset();
    {
        CQuery query; Check(query.Connect(3, "test", "user", "password"), "connect empty builder result case");
        Check(!query.Exec("") && executions == 0, "failed builder empty SQL never reaches ODBC");
        Check(!query.Exec((const char*)NULL) && executions == 0, "null SQL never reaches ODBC");
    }
    for(int overload = 0; overload < 2; ++overload)
    {
        Reset();
        CQuery query; Check(query.Connect(3, "test", "user", "password"), "connect failed builder transaction case");
        CQueryTransaction transaction(query);
        Check(transaction.IsActive(), "begin failed builder transaction");
        Check(query.Exec("UPDATE test SET value=1"), "earlier mutation succeeds before failed builder");
        const BOOL built = overload ? query.Exec("",0,NULL) : query.Exec("");
        Check(!built && executions == 1, "empty result rejects both execution overloads");
        Check(!transaction.Commit(), "ignored failed builder cannot commit earlier mutations");
    }
    Check(liveHandles == 0, "final handle balance");
    printf("PASS: %d production CQuery fault checks; %d handles allocated, %d released; no database connections made\n",
        checks, allocated, released);
    return 0;
}
