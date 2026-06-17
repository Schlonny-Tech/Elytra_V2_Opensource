/*
 * Elytra Pidfinder
 * Owned and made by Schlonny
 * License: STS 1
 * Repository: https://github.com/Schlonny-Tech/Elytra-V2
 *
 * This software is proprietary. All rights reserved.
 *
 * Note: Pipe connection and networking functionality removed for future use
 * to prevent leaking of internal systems.
 */

#define _WIN32_WINNT 0x0600
#define WINVER 0x0600

#include "pidfinder.h"

#include <cctype>
#include <cstring>
#include <psapi.h>
#include <tlhelp32.h>
#include <windows.h>

using namespace std;

int find_pid(const char *target) {
  char target_lower[256];
  int i;
  for (i = 0; target[i] && i < 255; i++) {
    target_lower[i] = tolower(target[i]);
  }
  target_lower[i] = '\0';

  DWORD pids[1024];
  DWORD bytesReturned;

  if (!EnumProcesses(pids, sizeof(pids), &bytesReturned))
    return 0;

  DWORD count = bytesReturned / sizeof(DWORD);

  for (DWORD i = 0; i < count; i++) {
    if (pids[i] == 0)
      continue;

    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
                                  FALSE, pids[i]);
    if (!hProcess)
      continue;

    char exeName[MAX_PATH];
    DWORD size = MAX_PATH;

    if (QueryFullProcessImageNameA(hProcess, 0, exeName, &size)) {
      char *filename = strrchr(exeName, '\\');
      if (!filename)
        filename = exeName;
      else
        filename++;

      char name_lower[256];
      int j;
      for (j = 0; filename[j] && j < 255; j++) {
        name_lower[j] = tolower(filename[j]);
      }
      name_lower[j] = '\0';

      if (strstr(name_lower, target_lower)) {
        CloseHandle(hProcess);
        return pids[i];
      }
    } else {
      char name_lower[256];
      int j;
      for (j = 0; pids[i] && j < 255; j++) {
        name_lower[j] = pids[i];
      }
    }

    CloseHandle(hProcess);
  }

  return 0;
}
