/*
 * Elytra Logging System
 * Owned and made by Schlonny
 * License: STS 1
 * Repository: https://github.com/Schlonny-Tech/Elytra-V2
 *
 * This software is proprietary. All rights reserved.
 *
 * Note: Pipe connection and networking functionality removed for future use
 * to prevent leaking of internal systems.
 */

#pragma once
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <mutex>
#include <shlobj.h>
#include <string>
#include <vector>
#include <windows.h>

static std::mutex g_logMutex;
static std::vector<std::string> g_logBuffer;
static int g_logCount = 0;
static std::ofstream g_logFile;
static bool g_logFileInitialized = false;

inline void InitLogFile() {
  if (g_logFileInitialized)
    return;

  char desktopPath[MAX_PATH];
  if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_DESKTOP, NULL, 0, desktopPath))) {
    std::string logPath = std::string(desktopPath) + "\\elytra.log";
    g_logFile.open(logPath, std::ios::out | std::ios::trunc);
    if (g_logFile.is_open()) {
      g_logFileInitialized = true;

      SYSTEMTIME st;
      GetLocalTime(&st);
      char header[128];
      snprintf(header, sizeof(header),
               "===== Elytra Session %02d/%02d/%04d %02d:%02d:%02d =====\n",
               st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
      g_logFile << header;
      g_logFile.flush();
    }
  }
}

inline void LOG(const char *fmt, ...) {
  InitLogFile();

  char buf[2048];
  char timestamp[32];

  SYSTEMTIME st;
  GetLocalTime(&st);
  snprintf(timestamp, sizeof(timestamp), "[%02d:%02d:%02d.%03d] #%d ", st.wHour,
           st.wMinute, st.wSecond, st.wMilliseconds, g_logCount);

  va_list args;
  va_start(args, fmt);
  int msgLen = vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  std::string fullMsg = std::string(timestamp) + buf;

  if (fullMsg.empty() || fullMsg.back() != '\n') {
    fullMsg += '\n';
  }

  printf("%s", fullMsg.c_str());

  OutputDebugStringA(fullMsg.c_str());

  if (g_logFile.is_open()) {
    g_logFile << fullMsg;
    g_logFile.flush();
  }

  {
    std::lock_guard<std::mutex> lock(g_logMutex);
    g_logBuffer.push_back(fullMsg);

    if (g_logBuffer.size() > 1000) {
      g_logBuffer.erase(g_logBuffer.begin());
    }
  }

  g_logCount++;
}
