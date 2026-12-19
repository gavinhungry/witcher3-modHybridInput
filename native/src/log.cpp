#include "log.h"

#include <windows.h>
#include <cstdarg>
#include <cstdio>

static FILE* g_log = nullptr;
static CRITICAL_SECTION g_lock;

void LogOpen(const wchar_t* path)
{
  InitializeCriticalSection(&g_lock);
  g_log = _wfopen(path, L"w");
}

void Log(const char* fmt, ...)
{
  if (!g_log)
    return;

  SYSTEMTIME t;
  GetLocalTime(&t);

  EnterCriticalSection(&g_lock);
  fprintf(g_log, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
  va_list args;
  va_start(args, fmt);
  vfprintf(g_log, fmt, args);
  va_end(args);
  fputc('\n', g_log);
  fflush(g_log);
  LeaveCriticalSection(&g_lock);
}
