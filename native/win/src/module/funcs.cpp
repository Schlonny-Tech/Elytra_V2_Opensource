/*
 * Elytra Lua API Registration
 * Owned and made by Schlonny
 * License: STS 1
 * Repository: https://github.com/Schlonny-Tech/Elytra-V2
 *
 * This software is proprietary. All rights reserved.
 *
 * Note: Pipe connection and networking functionality removed for future use
 * to prevent leaking of internal systems.
 */

#include "elytra.h"
#include "http.h"
#include "log.h"
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <windows.h>

#ifndef LUA_TVECTOR
#define LUA_TVECTOR 11
#endif

static int func_http_get(lua_State *S) {
  if (!g_Elytra.api.lua_type || g_Elytra.api.lua_type(S, 1) != LUA_TSTRING) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "expected URL string");
    return 2;
  }

  const char *url = to_str(S, 1);
  if (!url) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "failed to get URL");
    return 2;
  }

  std::string response;
  if (http_get(url, response)) {
    g_Elytra.api.lua_pushstring(S, response.c_str());
    return 1;
  }

  g_Elytra.api.lua_pushnil(S);
  g_Elytra.api.lua_pushstring(S, "HTTP GET failed");
  return 2;
}

static int func_http_post(lua_State *S) {
  if (!g_Elytra.api.lua_type || g_Elytra.api.lua_type(S, 1) != LUA_TSTRING) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "expected URL string");
    return 2;
  }

  const char *url = to_str(S, 1);
  const char *body = nullptr;

  if (g_Elytra.api.lua_gettop(S) >= 2 &&
      g_Elytra.api.lua_type(S, 2) == LUA_TSTRING) {
    body = to_str(S, 2);
  }

  std::string response;
  if (http_post(url, body, response)) {
    g_Elytra.api.lua_pushstring(S, response.c_str());
    return 1;
  }

  g_Elytra.api.lua_pushnil(S);
  g_Elytra.api.lua_pushstring(S, "HTTP POST failed");
  return 2;
}
void push_func(const char *name, lua_CFunction fn) {
  lua_State *LS = g_mainL;
  if (!LS)
    return;

  if (!g_Elytra.api.lua_gettop || !g_Elytra.api.lua_pushvalue ||
      !g_Elytra.api.lua_pushcclosurek || !g_Elytra.api.lua_rawset ||
      !g_Elytra.api.lua_settop || !g_Elytra.api.lua_pushstring)
    return;

  int top = g_Elytra.api.lua_gettop(LS);
  if (top < 0 || top > 100000)
    return;

  g_Elytra.api.lua_pushvalue(LS, LUA_GLOBALSINDEX);
  if (g_Elytra.api.lua_type(LS, -1) != LUA_TTABLE) {
    g_Elytra.api.lua_settop(LS, top);
    return;
  }

  g_Elytra.api.lua_pushstring(LS, name);
  g_Elytra.api.lua_pushcclosurek(LS, fn, name, 0, nullptr);
  g_Elytra.api.lua_rawset(LS, -3);
  g_Elytra.api.lua_settop(LS, top);

  LOG("[REGISTER] %s", name);
}
const char *to_str(lua_State *S, int idx) {
  if (!g_Elytra.api.lua_tolstring)
    return nullptr;
  return g_Elytra.api.lua_tolstring(S, idx, nullptr);
}

static int func_identifyexecutor(lua_State *S) {
  g_Elytra.api.lua_pushstring(S, "Elytra V2");
  return 1;
}

static int func_getgenv(lua_State *S) {
  g_Elytra.api.lua_pushvalue(S, LUA_GLOBALSINDEX);
  return 1;
}

static int func_getrenv(lua_State *S) {
  g_Elytra.api.lua_pushvalue(S, LUA_GLOBALSINDEX);
  return 1;
}

static int func_iscclosure(lua_State *S) {
  int r = g_Elytra.api.lua_iscfunction ? g_Elytra.api.lua_iscfunction(S, 1) : 0;
  g_Elytra.api.lua_pushboolean(S, r);
  return 1;
}

static int func_islclosure(lua_State *S) {
  int r = g_Elytra.api.lua_iscfunction ? g_Elytra.api.lua_iscfunction(S, 1) : 0;
  g_Elytra.api.lua_pushboolean(S, !r);
  return 1;
}

static int func_clonefunction(lua_State *S) {
  if (!g_Elytra.api.lua_clonefunction) {
    g_Elytra.api.lua_pushnil(S);
    return 1;
  }
  g_Elytra.api.lua_clonefunction(S, 1);
  return 1;
}

static int func_getrawmetatable(lua_State *S) {
  if (!g_Elytra.api.lua_getmetatable) {
    g_Elytra.api.lua_pushnil(S);
    return 1;
  }
  if (!g_Elytra.api.lua_getmetatable(S, 1))
    g_Elytra.api.lua_pushnil(S);
  return 1;
}

static int func_loadstring(lua_State *S) {
  if (!g_Elytra.api.lua_gettop || !g_Elytra.api.lua_type) {
    return 0;
  }

  int top = g_Elytra.api.lua_gettop(S);
  LOG("[loadstring] Called with %d arguments", top);

  if (top < 1) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "expected string or URL");
    return 2;
  }

  int t = g_Elytra.api.lua_type(S, 1);
  LOG("[loadstring] Arg 1 type: %d (string=%d)", t, LUA_TSTRING);

  if (t != LUA_TSTRING) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "expected string or URL");
    return 2;
  }

  size_t len = 0;
  const char *input = g_Elytra.api.lua_tolstring(S, 1, &len);

  if (!input || len == 0) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "empty string");
    return 2;
  }

  LOG("[loadstring] Input: %.100s (%zu bytes)", input, len);

  std::string code;

  if (len > 7 && strncmp(input, "http://", 7) == 0) {
    LOG("[loadstring] HTTP URL detected");
    if (!http_get(input, code)) {
      g_Elytra.api.lua_pushnil(S);
      g_Elytra.api.lua_pushstring(S, "failed to download URL");
      return 2;
    }
  } else if (len > 8 && strncmp(input, "https://", 8) == 0) {
    LOG("[loadstring] HTTPS URL detected");
    if (!http_get(input, code)) {
      g_Elytra.api.lua_pushnil(S);
      g_Elytra.api.lua_pushstring(S, "failed to download URL");
      return 2;
    }
  } else {
    code.assign(input, len);
    LOG("[loadstring] Direct code");
  }

  if (code.empty()) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "empty code");
    return 2;
  }

  if (!g_Elytra.api.luau_compile || !g_Elytra.api.luau_load) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "compiler not available");
    return 2;
  }

  uint8_t out[8] = {};
  void *bc = g_Elytra.api.luau_compile((void *)code.c_str(), code.length(),
                                       nullptr, out);

  if (!bc) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "compilation failed");
    return 2;
  }

  uint32_t size = *(uint32_t *)out;

  if (size == 0) {
    free(bc);
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "empty bytecode");
    return 2;
  }

  int status = g_Elytra.api.luau_load(S, "=loadstring", bc, (int)size, nullptr,
                                      nullptr, nullptr, nullptr, 0);

  free(bc);

  if (status != LUA_OK) {
    g_Elytra.api.lua_pushnil(S);
    if (g_Elytra.api.lua_insert) {
      g_Elytra.api.lua_insert(S, -2);
    }
    return 2;
  }

  LOG("[loadstring] Success");
  return 1;
}

static int func_loadfile(lua_State *S) {
  if (!g_Elytra.api.lua_type || g_Elytra.api.lua_type(S, 1) != LUA_TSTRING) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "expected file path");
    return 2;
  }

  const char *path = to_str(S, 1);
  if (!path) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "failed to get path");
    return 2;
  }

  std::ifstream file(path, std::ios::binary);
  if (!file.is_open()) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "failed to open file");
    return 2;
  }

  std::stringstream ss;
  ss << file.rdbuf();
  std::string code = ss.str();
  file.close();

  if (code.empty()) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "empty file");
    return 2;
  }

  if (!g_Elytra.api.luau_compile || !g_Elytra.api.luau_load) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "compiler not available");
    return 2;
  }

  uint8_t out[8] = {};
  void *bc = g_Elytra.api.luau_compile((void *)code.c_str(), code.length(),
                                       nullptr, out);

  if (!bc) {
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "compilation failed");
    return 2;
  }

  uint32_t size = *(uint32_t *)out;

  if (size == 0) {
    free(bc);
    g_Elytra.api.lua_pushnil(S);
    g_Elytra.api.lua_pushstring(S, "empty bytecode");
    return 2;
  }

  int status = g_Elytra.api.luau_load(S, path, bc, (int)size, nullptr, nullptr,
                                      nullptr, nullptr, 0);

  free(bc);

  if (status != LUA_OK) {
    g_Elytra.api.lua_pushnil(S);
    if (g_Elytra.api.lua_insert) {
      g_Elytra.api.lua_insert(S, -2);
    }
    return 2;
  }

  return 1;
}

void register_all(lua_State *LS) {
  LOG("[REGISTER] Starting registration on state 0x%p", (void *)LS);

  if (!LS) {
    LOG("[REGISTER] NULL state!");
    return;
  }

  if (!g_Elytra.api.lua_pushcclosurek) {
    LOG("[REGISTER] API not loaded!");
    return;
  }

  lua_State *old = g_mainL;
  g_mainL = LS;

  push_func("identifyexecutor", func_identifyexecutor);
  push_func("getgenv", func_getgenv);
  push_func("getrenv", func_getrenv);
  push_func("iscclosure", func_iscclosure);
  push_func("islclosure", func_islclosure);
  push_func("clonefunction", func_clonefunction);
  push_func("getrawmetatable", func_getrawmetatable);
  push_func("loadstring", func_loadstring);
  push_func("loadfile", func_loadfile);
  push_func("http_get", func_http_get);
  push_func("http_post", func_http_post);

  g_mainL = old;
  LOG("[REGISTER] All functions registered");
}
