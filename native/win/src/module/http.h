/*
 * Elytra HTTP Module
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
#include <string>

bool http_get(const char *url, std::string &response);
bool http_post(const char *url, const char *body, std::string &response);
