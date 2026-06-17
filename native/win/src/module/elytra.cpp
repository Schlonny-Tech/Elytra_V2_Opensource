/*
 * Elytra Core Library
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
#include "log.h"
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>
#include <windows.h>

static bool testerMode = true;

lua_State *L = nullptr;
ElytraState g_Elytra;

static HMODULE vm_handle = nullptr;
static HMODULE compiler_handle = nullptr;
lua_State *g_mainL = nullptr;

void *get_luau_sym(const char *name) {
  if (!vm_handle)
    vm_handle = GetModuleHandleA("Luau.VM.dll");
  if (!vm_handle)
    return nullptr;
  void *sym = (void *)GetProcAddress(vm_handle, name);
  if (!sym)
    LOG("Symbol not found: %s", name);
  return sym;
}

double now() { return GetTickCount64() / 1000.0; }

int custom_wait(lua_State *LS) {
  if (!g_Elytra.api.lua_yield || !g_Elytra.api.lua_pushnumber)
    return 0;
  double t = 0.03;
  if (g_Elytra.api.lua_tonumberx) {
    int isnum = 0;
    double n = g_Elytra.api.lua_tonumberx(LS, 1, &isnum);
    if (isnum && n > 0.03)
      t = n;
  }
  g_Elytra.api.lua_pushnumber(LS, t);
  return g_Elytra.api.lua_yield(LS, 1);
}

double get_yield_delay(lua_State *T) {
  double delay = 0.03;
  if (g_Elytra.api.lua_gettop && g_Elytra.api.lua_tonumberx &&
      g_Elytra.api.lua_settop) {
    int top = g_Elytra.api.lua_gettop(T);
    if (top >= 1) {
      int isnum = 0;
      double n = g_Elytra.api.lua_tonumberx(T, -1, &isnum);
      if (isnum && n > 0.03)
        delay = n;
      g_Elytra.api.lua_settop(T, top - 1);
    }
  }
  return delay;
}

static int compile_and_load(lua_State *LS, const char *code, size_t len) {
  if (!g_Elytra.api.luau_compile) {
    LOG("Compiler not available");
    return 1;
  }
  uint8_t out[8] = {};
  void *bc = g_Elytra.api.luau_compile((void *)code, len, nullptr, out);
  if (!bc) {
    LOG("luau_compile returned null");
    return 1;
  }
  uint32_t size = *(uint32_t *)out;
  int s = g_Elytra.api.luau_load(LS, "=elytra", bc, (int)size, nullptr, nullptr,
                                 nullptr, nullptr, 0);
  free(bc);
  return s;
}

void track_thread(lua_State *T, double delay) {
  std::lock_guard<std::mutex> lock(g_Elytra.threadsMutex);
  for (auto &th : g_Elytra.threads)
    if (th.T == T)
      return;
  g_Elytra.threads.push_back({T, now() + delay});
}

static const char *api_names[] = {"luau_compile",
                                  "luau_load",
                                  "lua_pcall",
                                  "lua_gettop",
                                  "lua_settop",
                                  "lua_insert",
                                  "lua_remove",
                                  "lua_replace",
                                  "lua_pushvalue",
                                  "lua_checkstack",
                                  "lua_rawcheckstack",
                                  "lua_stackdepth",
                                  "lua_xmove",
                                  "lua_xpush",
                                  "lua_type",
                                  "lua_typename",
                                  "lua_isnumber",
                                  "lua_isstring",
                                  "lua_isuserdata",
                                  "lua_iscfunction",
                                  "lua_isLfunction",
                                  "lua_rawequal",
                                  "lua_equal",
                                  "lua_lessthan",
                                  "lua_objlen",
                                  "lua_tonumberx",
                                  "lua_tointegerx",
                                  "lua_toboolean",
                                  "lua_tolstring",
                                  "lua_touserdata",
                                  "lua_tothread",
                                  "lua_topointer",
                                  "lua_touserdatatagged",
                                  "lua_tobuffer",
                                  "lua_tovector",
                                  "lua_pushnil",
                                  "lua_pushnumber",
                                  "lua_pushinteger",
                                  "lua_pushinteger64",
                                  "lua_pushboolean",
                                  "lua_pushstring",
                                  "lua_pushlstring",
                                  "lua_pushcclosurek",
                                  "lua_pushthread",
                                  "lua_pushvector",
                                  "lua_newbuffer",
                                  "lua_createtable",
                                  "lua_settable",
                                  "lua_gettable",
                                  "lua_rawsetfield",
                                  "lua_rawgetfield",
                                  "lua_setfield",
                                  "lua_getfield",
                                  "lua_rawset",
                                  "lua_rawget",
                                  "lua_rawseti",
                                  "lua_rawgeti",
                                  "lua_next",
                                  "lua_cleartable",
                                  "lua_clonetable",
                                  "lua_rawiter",
                                  "lua_getmetatable",
                                  "lua_setmetatable",
                                  "lua_setreadonly",
                                  "lua_getreadonly",
                                  "lua_clonefunction",
                                  "lua_tocfunction",
                                  "lua_getupvalue",
                                  "lua_setupvalue",
                                  "lua_newthread",
                                  "lua_resume",
                                  "lua_status",
                                  "lua_yield",
                                  "lua_isyieldable",
                                  "lua_resetthread",
                                  "lua_isthreadreset",
                                  "lua_mainthread",
                                  "lua_costatus",
                                  "lua_ref",
                                  "lua_unref",
                                  "lua_newuserdatatagged",
                                  "lua_userdatatag",
                                  "lua_setuserdatatag",
                                  "lua_newuserdatadtor",
                                  "lua_setuserdatadtor",
                                  "lua_getuserdatadtor",
                                  "lua_newuserdatataggedwithmetatable",
                                  "lua_userdatadirectfield_setboolean",
                                  "lua_userdatadirectfield_setnumber",
                                  "lua_userdatadirectfield_setinteger64",
                                  "lua_userdatadirectfield_setvector",
                                  "lua_userdatadirectfield_setnil",
                                  "lua_singlestep",
                                  "lua_breakpoint",
                                  "lua_debugtrace",
                                  "lua_getcoverage",
                                  "lua_getinfo",
                                  "lua_totalbytes",
                                  "lua_setmemcat",
                                  "lua_clock",
                                  "lua_gc",
                                  "lua_setsafeenv",
                                  "lua_callbacks",
                                  "lua_namecallatom",
                                  "lua_getargument",
                                  "lua_encodepointer",
                                  "lua_setfenv",
                                  "lua_getfenv",
                                  "lua_error"};

static int customgetcall(lua_State *L) {
  size_t len;
  const char *func_name = g_Elytra.api.lua_tolstring(L, 1, &len);
  if (!func_name)
    return 0;

  void **api_table = (void **)(&g_Elytra.api);
  size_t api_size = sizeof(g_Elytra.api) / sizeof(void *);
  size_t name_count = sizeof(api_names) / sizeof(api_names[0]);

  for (size_t i = 0; i < name_count && i < api_size; i++) {
    if (api_table[i] && strcmp(api_names[i], func_name) == 0) {
      g_Elytra.api.lua_pushnumber(L, (double)(uintptr_t)api_table[i]);
      g_Elytra.api.lua_pushstring(L, api_names[i]);
      return 2;
    }
  }

  g_Elytra.api.lua_pushnil(L);
  return 1;
}

static int customcall(lua_State *L) {
  size_t len;
  const char *func_name = g_Elytra.api.lua_tolstring(L, 1, &len);
  if (!func_name)
    return 0;

  int nargs = g_Elytra.api.lua_gettop(L) - 1;

  void **api_table = (void **)(&g_Elytra.api);
  size_t api_size = sizeof(g_Elytra.api) / sizeof(void *);
  size_t name_count = sizeof(api_names) / sizeof(api_names[0]);

  for (size_t i = 0; i < name_count && i < api_size; i++) {
    if (api_table[i] && strcmp(api_names[i], func_name) == 0) {
      lua_CFunction func = (lua_CFunction)api_table[i];

      for (int j = 0; j < nargs; j++) {
        g_Elytra.api.lua_pushvalue(L, 2 + j);
      }

      int result = func(L);

      if (result > 0) {
        return result;
      }
      return 0;
    }
  }

  return 0;
}

void exec(lua_State *LS, const char *code) {
  if (!code || !code[0])
    return;

  extern lua_State *g_trueMainL;
  lua_State *execState = g_trueMainL;

  if (!execState) {
    exec_deferred(code);
    return;
  }

  if (!g_Elytra.api.lua_newthread || !g_Elytra.api.lua_resume)
    return;

  lua_State *T = g_Elytra.api.lua_newthread(execState);
  if (!T) {
    LOG("[EXEC] lua_newthread failed");
    return;
  }

  if (g_Elytra.api.lua_pushcclosurek && g_Elytra.api.lua_setfield) {
    g_Elytra.api.lua_pushcclosurek(T, custom_wait, "wait", 0, nullptr);
    g_Elytra.api.lua_setfield(T, LUA_GLOBALSINDEX, "wait");
  }

  g_Elytra.api.lua_createtable(T, 0, 2);
  g_Elytra.api.lua_pushcclosurek(T, customcall, "customcall", 0, nullptr);
  g_Elytra.api.lua_setfield(T, -2, "customcall");
  g_Elytra.api.lua_pushcclosurek(T, customgetcall, "customgetcall", 0, nullptr);
  g_Elytra.api.lua_setfield(T, -2, "customgetcall");
  g_Elytra.api.lua_setfield(T, LUA_GLOBALSINDEX, "elytra");

  int loadStatus = compile_and_load(T, code, strlen(code));
  if (loadStatus != LUA_OK) {
    const char *err = to_str(T, -1);
    LOG("[EXEC] Compile error: %s", err ? err : "unknown");
    if (g_Elytra.api.lua_settop)
      g_Elytra.api.lua_settop(T, 0);
    return;
  }

  int r = LUA_YIELD;
  for (int i = 0; i < 1000 && r == LUA_YIELD; i++) {
    r = g_Elytra.api.lua_resume(T, nullptr, 0);
    if (r == LUA_YIELD) {
      double delay = get_yield_delay(T);
      if (delay > 0.03) {
        track_thread(T, delay);
        return;
      }
    } else if (r != LUA_OK) {
      const char *err = to_str(T, -1);
      LOG("[EXEC] Runtime error: %s", err ? err : "unknown");
      if (g_Elytra.api.lua_settop)
        g_Elytra.api.lua_settop(T, 0);
      return;
    }
  }

  if (r == LUA_YIELD)
    track_thread(T, get_yield_delay(T));
}

void resume_threads() {
  double t = now();
  std::vector<LuaThread> current;
  {
    std::lock_guard<std::mutex> lock(g_Elytra.threadsMutex);
    if (g_Elytra.threads.empty())
      return;
    current.swap(g_Elytra.threads);
  }

  std::vector<LuaThread> keep;
  keep.reserve(current.size());

  for (auto &th : current) {
    if (!th.T)
      continue;
    if (g_Elytra.api.lua_status && g_Elytra.api.lua_status(th.T) != LUA_YIELD)
      continue;
    if (t < th.resumeAt) {
      keep.push_back(th);
      continue;
    }

    int r = g_Elytra.api.lua_resume(th.T, nullptr, 0);
    if (r == LUA_YIELD) {
      keep.push_back({th.T, now() + get_yield_delay(th.T)});
    } else if (r != LUA_OK) {
      const char *err = to_str(th.T, -1);
      LOG("Thread error: %s", err ? err : "unknown");
    }
  }

  {
    std::lock_guard<std::mutex> lock(g_Elytra.threadsMutex);
    for (auto &th : keep)
      g_Elytra.threads.push_back(th);
  }
}

void init() {
  LOG("========================================");
  LOG("Elytra initializing...");
  LOG("========================================");

  if (!load_api()) {
    LOG("API load failed!");
    return;
  }

  hooks_init();

  LOG("Waiting for main state capture...");
  extern lua_State *g_trueMainL;
  int waitCount = 0;
  while (!g_trueMainL && waitCount < 200) {
    Sleep(10);
    waitCount++;
  }

  if (g_trueMainL) {
    LOG("Main state captured: 0x%p (waited %dms)", (void *)g_trueMainL,
        waitCount * 10);

    g_mainL = g_trueMainL;
    g_Elytra.L = g_trueMainL;
    g_Elytra.initialized = true;

    // LOG("Calling register_all...");
    ////   register_all(g_trueMainL);
    LOG("register_all returned");

    lua_State *L = g_trueMainL;

    LOG("========================================");
    LOG("Elytra initialized");
    LOG("========================================");
  }
}

BOOL WINAPI DllMain(HMODULE hModule, DWORD reason, LPVOID) {
  switch (reason) {
  case DLL_PROCESS_ATTACH:
    DisableThreadLibraryCalls(hModule);
    if (!testerMode) {
      AllocConsole();
      FILE *f;
      freopen_s(&f, "CONOUT$", "w", stdout);
      freopen_s(&f, "CONIN$", "r", stdin);
      SetConsoleTitleA("Elytra Debug");
    }
    init();
    break;
  case DLL_PROCESS_DETACH:
    LOG("Elytra shutting down...");
    hooks_shutdown();

    if (!testerMode) {
      FreeConsole();
    }
    break;
  }
  return TRUE;
}
