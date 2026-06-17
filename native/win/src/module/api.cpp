/*
 * Elytra API Loader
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
#include <string>
#include <windows.h>

static HMODULE vm_handle = nullptr;
static HMODULE compiler_handle = nullptr;

bool load_api() {
  HMODULE hVM = GetModuleHandleA("Luau.VM.dll");
  if (!hVM) {
    LOG("Luau.VM.dll not loaded");
    return false;
  }
  vm_handle = hVM;
  LOG("Found Luau.VM.dll at: 0x%p", (void *)hVM);

  HMODULE hComp = GetModuleHandleA("Luau.Compiler.dll");
  if (!hComp) {
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    std::string dir(exe);
    dir = dir.substr(0, dir.find_last_of("\\/") + 1);
    hComp = LoadLibraryA((dir + "Luau.Compiler.dll").c_str());
  }
  if (!hComp) {
    char tmp[MAX_PATH];
    GetTempPathA(MAX_PATH, tmp);
    hComp = LoadLibraryA((std::string(tmp) + "Luau.Compiler.dll").c_str());
  }
  if (!hComp)
    hComp = LoadLibraryA("Luau.Compiler.dll");

  compiler_handle = hComp;
  if (hComp)
    LOG("Luau.Compiler.dll loaded at: 0x%p", (void *)hComp);
  else
    LOG("WARNING: Luau.Compiler.dll not found");

  int total = 0, vm_binds = 0, comp_binds = 0, vm_fail = 0, comp_fail = 0;

#define BIND_VM(f, s)                                                          \
  g_Elytra.api.f = (decltype(g_Elytra.api.f))GetProcAddress(hVM, s);           \
  total++;                                                                     \
  vm_binds++;                                                                  \
  if (!g_Elytra.api.f)                                                         \
    vm_fail++;

#define BIND_COMP(f, s)                                                        \
  g_Elytra.api.f = (decltype(g_Elytra.api.f))GetProcAddress(hComp, s);         \
  total++;                                                                     \
  comp_binds++;                                                                \
  if (!g_Elytra.api.f)                                                         \
    comp_fail++;

  BIND_COMP(luau_compile, "luau_compile");

  BIND_VM(luau_load, "luau_load");
  BIND_VM(lua_pcall, "lua_pcall");
  BIND_VM(lua_gettop, "lua_gettop");
  BIND_VM(lua_settop, "lua_settop");
  BIND_VM(lua_insert, "lua_insert");
  BIND_VM(lua_remove, "lua_remove");
  BIND_VM(lua_replace, "lua_replace");
  BIND_VM(lua_pushvalue, "lua_pushvalue");
  BIND_VM(lua_checkstack, "lua_checkstack");
  BIND_VM(lua_rawcheckstack, "lua_rawcheckstack");
  BIND_VM(lua_stackdepth, "lua_stackdepth");
  BIND_VM(lua_xmove, "lua_xmove");
  BIND_VM(lua_xpush, "lua_xpush");
  BIND_VM(lua_type, "lua_type");
  BIND_VM(lua_typename, "lua_typename");
  BIND_VM(lua_isnumber, "lua_isnumber");
  BIND_VM(lua_isstring, "lua_isstring");
  BIND_VM(lua_isuserdata, "lua_isuserdata");
  BIND_VM(lua_iscfunction, "lua_iscfunction");
  BIND_VM(lua_isLfunction, "lua_isLfunction");
  BIND_VM(lua_rawequal, "lua_rawequal");
  BIND_VM(lua_equal, "lua_equal");
  BIND_VM(lua_lessthan, "lua_lessthan");
  BIND_VM(lua_objlen, "lua_objlen");
  BIND_VM(lua_tonumberx, "lua_tonumberx");
  BIND_VM(lua_tointegerx, "lua_tointegerx");
  BIND_VM(lua_toboolean, "lua_toboolean");
  BIND_VM(lua_tolstring, "lua_tolstring");
  BIND_VM(lua_touserdata, "lua_touserdata");
  BIND_VM(lua_tothread, "lua_tothread");
  BIND_VM(lua_topointer, "lua_topointer");
  BIND_VM(lua_touserdatatagged, "lua_touserdatatagged");
  BIND_VM(lua_tobuffer, "lua_tobuffer");
  BIND_VM(lua_tovector, "lua_tovector");
  BIND_VM(lua_pushnil, "lua_pushnil");
  BIND_VM(lua_pushnumber, "lua_pushnumber");
  BIND_VM(lua_pushinteger, "lua_pushinteger");
  BIND_VM(lua_pushinteger64, "lua_pushinteger64");
  BIND_VM(lua_pushboolean, "lua_pushboolean");
  BIND_VM(lua_pushstring, "lua_pushstring");
  BIND_VM(lua_pushlstring, "lua_pushlstring");
  BIND_VM(lua_pushcclosurek, "lua_pushcclosurek");
  BIND_VM(lua_pushthread, "lua_pushthread");
  BIND_VM(lua_pushvector, "lua_pushvector");
  BIND_VM(lua_newbuffer, "lua_newbuffer");
  BIND_VM(lua_createtable, "lua_createtable");
  BIND_VM(lua_settable, "lua_settable");
  BIND_VM(lua_gettable, "lua_gettable");
  BIND_VM(lua_rawsetfield, "lua_rawsetfield");
  BIND_VM(lua_rawgetfield, "lua_rawgetfield");
  BIND_VM(lua_setfield, "lua_setfield");
  BIND_VM(lua_getfield, "lua_getfield");
  BIND_VM(lua_rawset, "lua_rawset");
  BIND_VM(lua_rawget, "lua_rawget");
  BIND_VM(lua_rawseti, "lua_rawseti");
  BIND_VM(lua_rawgeti, "lua_rawgeti");
  BIND_VM(lua_next, "lua_next");
  BIND_VM(lua_cleartable, "lua_cleartable");
  BIND_VM(lua_clonetable, "lua_clonetable");
  BIND_VM(lua_rawiter, "lua_rawiter");
  BIND_VM(lua_getmetatable, "lua_getmetatable");
  BIND_VM(lua_setmetatable, "lua_setmetatable");
  BIND_VM(lua_setreadonly, "lua_setreadonly");
  BIND_VM(lua_getreadonly, "lua_getreadonly");
  BIND_VM(lua_clonefunction, "lua_clonefunction");
  BIND_VM(lua_tocfunction, "lua_tocfunction");
  BIND_VM(lua_getupvalue, "lua_getupvalue");
  BIND_VM(lua_setupvalue, "lua_setupvalue");
  BIND_VM(lua_newthread, "lua_newthread");
  BIND_VM(lua_resume, "lua_resume");
  BIND_VM(lua_status, "lua_status");
  BIND_VM(lua_yield, "lua_yield");
  BIND_VM(lua_isyieldable, "lua_isyieldable");
  BIND_VM(lua_resetthread, "lua_resetthread");
  BIND_VM(lua_isthreadreset, "lua_isthreadreset");
  BIND_VM(lua_mainthread, "lua_mainthread");
  BIND_VM(lua_costatus, "lua_costatus");
  BIND_VM(lua_ref, "lua_ref");
  BIND_VM(lua_unref, "lua_unref");
  BIND_VM(lua_newuserdatatagged, "lua_newuserdatatagged");
  BIND_VM(lua_userdatatag, "lua_userdatatag");
  BIND_VM(lua_setuserdatatag, "lua_setuserdatatag");
  BIND_VM(lua_newuserdatadtor, "lua_newuserdatadtor");
  BIND_VM(lua_setuserdatadtor, "lua_setuserdatadtor");
  BIND_VM(lua_getuserdatadtor, "lua_getuserdatadtor");
  BIND_VM(lua_newuserdatataggedwithmetatable,
          "lua_newuserdatataggedwithmetatable");
  BIND_VM(lua_userdatadirectfield_setboolean,
          "lua_userdatadirectfield_setboolean");
  BIND_VM(lua_userdatadirectfield_setnumber,
          "lua_userdatadirectfield_setnumber");
  BIND_VM(lua_userdatadirectfield_setinteger64,
          "lua_userdatadirectfield_setinteger64");
  BIND_VM(lua_userdatadirectfield_setvector,
          "lua_userdatadirectfield_setvector");
  BIND_VM(lua_userdatadirectfield_setnil, "lua_userdatadirectfield_setnil");
  BIND_VM(lua_singlestep, "lua_singlestep");
  BIND_VM(lua_breakpoint, "lua_breakpoint");
  BIND_VM(lua_debugtrace, "lua_debugtrace");
  BIND_VM(lua_getcoverage, "lua_getcoverage");
  BIND_VM(lua_getinfo, "lua_getinfo");
  BIND_VM(lua_totalbytes, "lua_totalbytes");
  BIND_VM(lua_setmemcat, "lua_setmemcat");
  BIND_VM(lua_clock, "lua_clock");
  BIND_VM(lua_gc, "lua_gc");
  BIND_VM(lua_setsafeenv, "lua_setsafeenv");
  BIND_VM(lua_callbacks, "lua_callbacks");
  BIND_VM(lua_namecallatom, "lua_namecallatom");
  BIND_VM(lua_getargument, "lua_getargument");
  BIND_VM(lua_encodepointer, "lua_encodepointer");
  BIND_VM(lua_setfenv, "lua_setfenv");
  BIND_VM(lua_getfenv, "lua_getfenv");
  BIND_VM(lua_error, "lua_error");

#undef BIND_VM
#undef BIND_COMP

  int vm_ok = vm_binds - vm_fail;
  int comp_ok = comp_binds - comp_fail;
  float vm_pct = vm_binds > 0 ? vm_ok * 100.0f / vm_binds : 0;
  float comp_pct = comp_binds > 0 ? comp_ok * 100.0f / comp_binds : 0;
  float total_pct = total > 0 ? (vm_ok + comp_ok) * 100.0f / total : 0;

  LOG("========================================");
  LOG("VM API:    %d/%d bound (%.1f%%)", vm_ok, vm_binds, vm_pct);
  LOG("Compiler:  %d/%d bound (%.1f%%)", comp_ok, comp_binds, comp_pct);
  LOG("Total:     %d/%d bound (%.1f%%)", vm_ok + comp_ok, total, total_pct);

  if (!g_Elytra.api.luau_load || !g_Elytra.api.lua_settop ||
      !g_Elytra.api.lua_tolstring || !g_Elytra.api.lua_newthread ||
      !g_Elytra.api.lua_resume) {
    LOG("CRITICAL: Missing essential Lua VM functions");
    return false;
  }

  LOG("Luau API ready");
  return true;
}
