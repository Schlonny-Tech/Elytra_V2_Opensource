/*
 * Elytra Injector
 * Owned and made by Schlonny
 * License: Schlonny Tech Shared Source License
 * Repository: https://github.com/Schlonny-Tech/Elytra-V2
 *
 * This software is proprietary. All rights reserved.
 *
 * Note: Pipe connection and networking functionality removed for future use
 * to prevent leaking of internal systems.
 */

#include "injector.h"
#include "pidfinder.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <psapi.h>
#include <shlobj.h>
#include <thread>
#include <windows.h>

static int logCount = 0;
static bool testerMode = false;
static std::ofstream logFile;

void InitLogFile() {
  char desktop[MAX_PATH];
  if (SHGetFolderPathA(NULL, CSIDL_DESKTOP, NULL, 0, desktop) == S_OK) {
    std::string path = std::string(desktop) + "\\elytra_injector.log";
    logFile.open(path, std::ios::app);
  }
}

void Log(const char *msg) {
  char ts[64];
  SYSTEMTIME st;
  GetLocalTime(&st);
  snprintf(ts, sizeof(ts), "[%02d:%02d:%02d.%03d] #%d ", st.wHour, st.wMinute,
           st.wSecond, st.wMilliseconds, logCount++);
  std::string full = std::string(ts) + msg + "\n";

  if (testerMode) {
    OutputDebugStringA(full.c_str());
    if (logFile.is_open()) {
      logFile << full;
      logFile.flush();
    }
  } else {
    printf("%s", full.c_str());
    OutputDebugStringA(full.c_str());
  }
}

void SetupCompiler() {
  char exePath[MAX_PATH], tempPath[MAX_PATH];
  GetModuleFileNameA(NULL, exePath, MAX_PATH);
  GetTempPathA(MAX_PATH, tempPath);
  std::string src = std::string(exePath).substr(
                        0, std::string(exePath).find_last_of("\\/") + 1) +
                    "luau\\luau-compile.exe";
  std::string dst = std::string(tempPath) + "luau-compile.exe";
  if (GetFileAttributesA(dst.c_str()) == INVALID_FILE_ATTRIBUTES &&
      GetFileAttributesA(src.c_str()) != INVALID_FILE_ATTRIBUTES) {
    CopyFileA(src.c_str(), dst.c_str(), FALSE);
    Log("Compiler deployed");
  }
}

bool InjectDLL(DWORD pid, const std::string &dllPath) {
  char buf[256];
  snprintf(buf, sizeof(buf), "Opening PID %d...", pid);
  Log(buf);

  HANDLE hp = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
  if (!hp) {
    snprintf(buf, sizeof(buf), "OpenProcess error: %d", GetLastError());
    Log(buf);
    return false;
  }

  size_t sz = dllPath.length() + 1;
  LPVOID mem = VirtualAllocEx(hp, NULL, sz, MEM_COMMIT, PAGE_READWRITE);
  if (!mem) {
    Log("VirtualAllocEx failed");
    CloseHandle(hp);
    return false;
  }

  WriteProcessMemory(hp, mem, dllPath.c_str(), sz, NULL);
  Log("DLL path written");

  auto pLL = (LPTHREAD_START_ROUTINE)GetProcAddress(
      GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
  HANDLE ht = CreateRemoteThread(hp, NULL, 0, pLL, mem, 0, NULL);
  if (!ht) {
    Log("CreateRemoteThread failed");
    VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
    CloseHandle(hp);
    return false;
  }

  DWORD ec = WaitForSingleObject(ht, 5000) == WAIT_OBJECT_0 ? 1 : 0;
  GetExitCodeThread(ht, &ec);
  snprintf(buf, sizeof(buf), "Thread exit: %d (0x%X)", ec, ec);
  Log(buf);

  CloseHandle(ht);
  VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
  CloseHandle(hp);

  if (ec != 0) {
    Log("Injection successful");
    return true;
  }
  Log("Injection failed - DLL returned NULL");
  return false;
}

int main(int argc, char *argv[]) {
  const char *processName = "Polytoria Client";
  const char *dllPath = "elytra.dll"; // put your dll name here

  if (argc > 1)
    processName = argv[1];
  if (argc > 2)
    dllPath = argv[2];

  if (!testerMode) {
    AllocConsole();
    FILE *f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);
    SetConsoleTitleA("Elytra Inject");
  } else {
    InitLogFile();
  }

  Log("Elytra Injector - Made by Schlonny - https://discord.gg/MDcwwnbntX");

  SetupCompiler();

  char msg[512];
  char fullDllPath[MAX_PATH];
  GetFullPathNameA(dllPath, MAX_PATH, fullDllPath, NULL);

  if (GetFileAttributesA(fullDllPath) == INVALID_FILE_ATTRIBUTES) {
    Log("ERROR: DLL not found");
    return 1;
  }

  DWORD pid = find_pid(processName);
  if (!pid) {
    snprintf(msg, sizeof(msg), "ERROR: Process '%s' not found", processName);
    Log(msg);
    return 1;
  }

  snprintf(msg, sizeof(msg), "Target: %s (PID: %d)", processName, pid);
  Log(msg);

  return InjectDLL(pid, fullDllPath) ? 0 : 1;
}
