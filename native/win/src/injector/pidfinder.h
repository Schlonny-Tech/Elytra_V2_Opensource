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

#pragma once

#ifdef _WIN32
#include <windows.h>
#endif
#include <tlhelp32.h>
int find_pid(const char *target);
