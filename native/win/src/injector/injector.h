/*
 * Elytra Injector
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

#ifdef _WIN32
#include <string>
#include <windows.h>
#endif

bool InjectDLL(DWORD pid, const std::string &dllPath);
