/*
 * Elytra Core Library Header
 * Owned and made by Schlonny
 * License: STS 1
 * Repository: https://github.com/Schlonny-Tech/Elytra-V2
 *
 * This software is proprietary. All rights reserved.
 *
 * Note: Pipe connection and networking functionality removed for future use
 * to prevent leaking of internal systems.
 */

#ifndef ELYTRA_H
#define ELYTRA_H
#include <cstdint>
#include <mutex>
#include <queue>
#include <string>
#include <vector>
#include <windows.h>

// ---------------------------------------------------------------------------
// Luau constants
// ---------------------------------------------------------------------------

#define LUA_GLOBALSINDEX (-10002)
#define LUA_REGISTRYINDEX (-10000)

#define LUA_OK 0
#define LUA_YIELD 1
#define LUA_ERRRUN 2
#define LUA_ERRSYNTAX 3
#define LUA_ERRMEM 4
#define LUA_ERRERR 5

#define LUA_TNONE (-1)
#define LUA_TNIL 0
#define LUA_TBOOLEAN 1
#define LUA_TLIGHTUSERDATA 2
#define LUA_TNUMBER 3
#define LUA_TSTRING 4
#define LUA_TTABLE 5
#define LUA_TFUNCTION 6
#define LUA_TUSERDATA 7
#define LUA_TTHREAD 8
#define LUA_TBUFFER 9
#define LUA_TVECTOR 11

// ---------------------------------------------------------------------------
// Core types
// ---------------------------------------------------------------------------

struct lua_State;
typedef int (*lua_CFunction)(lua_State *L);

// ---------------------------------------------------------------------------
// Function pointer typedefs
// ---------------------------------------------------------------------------

// Compiler (Luau.Compiler.dll)
typedef void *(*luau_compile_t)(void *source, size_t size, void *options,
                                void *out);

// VM loader / executor
typedef int (*luau_load_t)(lua_State *L, const char *chunkname, void *bytecode,
                           int size, void *env, void *ctx1, void *ctx2,
                           void *ctx3, int flags);
typedef int (*lua_pcall_t)(lua_State *L, int nargs, int nresults, int errfunc);

// Stack
typedef int (*lua_gettop_t)(lua_State *L);
typedef void (*lua_settop_t)(lua_State *L, int idx);
typedef void (*lua_insert_t)(lua_State *L, int idx);
typedef void (*lua_remove_t)(lua_State *L, int idx);
typedef void (*lua_replace_t)(lua_State *L, int idx);
typedef void (*lua_pushvalue_t)(lua_State *L, int idx);
typedef int (*lua_checkstack_t)(lua_State *L, int extra);
typedef int (*lua_rawcheckstack_t)(lua_State *L, int n);
typedef int (*lua_stackdepth_t)(lua_State *L);
typedef void (*lua_xmove_t)(lua_State *from, lua_State *to, int n);
typedef void (*lua_xpush_t)(lua_State *L, int n);

// Type / inspection
typedef int (*lua_type_t)(lua_State *L, int idx);
typedef const char *(*lua_typename_t)(lua_State *L, int tp);
typedef int (*lua_isnumber_t)(lua_State *L, int idx);
typedef int (*lua_isstring_t)(lua_State *L, int idx);
typedef int (*lua_isuserdata_t)(lua_State *L, int idx);
typedef int (*lua_iscfunction_t)(lua_State *L, int idx);
typedef int (*lua_isLfunction_t)(lua_State *L, int idx);
typedef int (*lua_rawequal_t)(lua_State *L, int idx1, int idx2);
typedef int (*lua_equal_t)(lua_State *L, int idx1, int idx2);
typedef int (*lua_lessthan_t)(lua_State *L, int idx1, int idx2);
typedef int (*lua_objlen_t)(lua_State *L, int idx);

// Read
typedef double (*lua_tonumberx_t)(lua_State *L, int idx, int *isnum);
typedef int64_t (*lua_tointegerx_t)(lua_State *L, int idx, int *isnum);
typedef int (*lua_toboolean_t)(lua_State *L, int idx);
typedef const char *(*lua_tolstring_t)(lua_State *L, int idx, size_t *len);
typedef void *(*lua_touserdata_t)(lua_State *L, int idx);
typedef lua_State *(*lua_tothread_t)(lua_State *L, int idx);
typedef const void *(*lua_topointer_t)(lua_State *L, int idx);
typedef void *(*lua_touserdatatagged_t)(lua_State *L, int idx, int tag);
typedef void *(*lua_tobuffer_t)(lua_State *L, int idx, size_t *len);
typedef float *(*lua_tovector_t)(lua_State *L, int idx);

// Push
typedef void (*lua_pushnil_t)(lua_State *L);
typedef void (*lua_pushnumber_t)(lua_State *L, double n);
typedef void (*lua_pushinteger_t)(lua_State *L, int n);
typedef void (*lua_pushinteger64_t)(lua_State *L, int64_t n);
typedef void (*lua_pushboolean_t)(lua_State *L, int b);
typedef void (*lua_pushstring_t)(lua_State *L, const char *s);
typedef void (*lua_pushlstring_t)(lua_State *L, const char *s, size_t len);
typedef void (*lua_pushcclosurek_t)(lua_State *L, lua_CFunction fn,
                                    const char *debugname, int nup,
                                    lua_CFunction cont);
typedef int (*lua_pushthread_t)(lua_State *L);
typedef void (*lua_pushvector_t)(lua_State *L, float x, float y, float z);
typedef void *(*lua_newbuffer_t)(lua_State *L, size_t sz);

// Tables
typedef void (*lua_createtable_t)(lua_State *L, int narr, int nrec);
typedef void (*lua_settable_t)(lua_State *L, int idx);
typedef void (*lua_gettable_t)(lua_State *L, int idx);
typedef void (*lua_rawsetfield_t)(lua_State *L, int idx, const char *k);
typedef int (*lua_rawgetfield_t)(lua_State *L, int idx, const char *k);
typedef void (*lua_setfield_t)(lua_State *L, int idx, const char *k);
typedef void (*lua_getfield_t)(lua_State *L, int idx, const char *k);
typedef void (*lua_rawset_t)(lua_State *L, int idx);
typedef void (*lua_rawget_t)(lua_State *L, int idx);
typedef void (*lua_rawseti_t)(lua_State *L, int idx, int n);
typedef void (*lua_rawgeti_t)(lua_State *L, int idx, int n);
typedef int (*lua_next_t)(lua_State *L, int idx);
typedef void (*lua_cleartable_t)(lua_State *L, int idx);
typedef void (*lua_clonetable_t)(lua_State *L, int idx);
typedef int (*lua_rawiter_t)(lua_State *L, int idx, int iter);

// Metatables
typedef int (*lua_getmetatable_t)(lua_State *L, int idx);
typedef int (*lua_setmetatable_t)(lua_State *L, int idx);
typedef void (*lua_setreadonly_t)(lua_State *L, int idx, bool enabled);
typedef int (*lua_getreadonly_t)(lua_State *L, int idx);

// Closures / functions
typedef void (*lua_clonefunction_t)(lua_State *L, int idx);
typedef lua_CFunction (*lua_tocfunction_t)(lua_State *L, int idx);
typedef const char *(*lua_getupvalue_t)(lua_State *L, int funcindex, int n);
typedef const char *(*lua_setupvalue_t)(lua_State *L, int funcindex, int n);

// Threads / coroutines
typedef lua_State *(*lua_newthread_t)(lua_State *L);
typedef int (*lua_resume_t)(lua_State *L, lua_State *from, int nargs);
typedef int (*lua_status_t)(lua_State *L);
typedef int (*lua_yield_t)(lua_State *L, int nresults);
typedef int (*lua_isyieldable_t)(lua_State *L);
typedef void (*lua_resetthread_t)(lua_State *L);
typedef int (*lua_isthreadreset_t)(lua_State *L);
typedef lua_State *(*lua_mainthread_t)(lua_State *L);
typedef int (*lua_costatus_t)(lua_State *L, lua_State *co);

// References
typedef int (*lua_ref_t)(lua_State *L, int idx);
typedef void (*lua_unref_t)(lua_State *L, int ref);

// Userdata
typedef void *(*lua_newuserdatatagged_t)(lua_State *L, size_t sz, int tag);
typedef int (*lua_userdatatag_t)(lua_State *L, int idx);
typedef void (*lua_setuserdatatag_t)(lua_State *L, int idx, int tag);
typedef void *(*lua_newuserdatadtor_t)(lua_State *L, size_t sz,
                                       void (*dtor)(void *));
typedef void (*lua_setuserdatadtor_t)(lua_State *L, int idx,
                                      void (*dtor)(void *));
typedef void *(*lua_getuserdatadtor_t)(lua_State *L, int idx);
typedef void *(*lua_newuserdatataggedwithmetatable_t)(lua_State *L, size_t sz,
                                                      int tag);

// Direct userdata field stuff
typedef int (*lua_userdatadirectfield_setboolean_t)(lua_State *L, int idx,
                                                    int field, int val);
typedef int (*lua_userdatadirectfield_setnumber_t)(lua_State *L, int idx,
                                                   int field, double val);
typedef int (*lua_userdatadirectfield_setinteger64_t)(lua_State *L, int idx,
                                                      int field, int64_t val);
typedef int (*lua_userdatadirectfield_setvector_t)(lua_State *L, int idx,
                                                   int field, float x, float y,
                                                   float z);
typedef int (*lua_userdatadirectfield_setnil_t)(lua_State *L, int idx,
                                                int field);

// Debug
typedef int (*lua_singlestep_t)(lua_State *L);
typedef int (*lua_breakpoint_t)(lua_State *L, void *breakh);
typedef const char *(*lua_debugtrace_t)(lua_State *L);
typedef void (*lua_getcoverage_t)(lua_State *L, int idx, void *coverage);
typedef int (*lua_getinfo_t)(lua_State *L, int idx, const char *what);

// Memory / GC
typedef size_t (*lua_totalbytes_t)(lua_State *L);
typedef void (*lua_setmemcat_t)(lua_State *L, int category);
typedef double (*lua_clock_t)(lua_State *L);
typedef int (*lua_gc_t)(lua_State *L, int what, int data);

// Misc
typedef void (*lua_setsafeenv_t)(lua_State *L, int idx, int enabled);
typedef void (*lua_callbacks_t)(lua_State *L, void *callbacks);
typedef const char *(*lua_namecallatom_t)(lua_State *L, int *atom);
typedef int (*lua_getargument_t)(lua_State *L, int idx, int arg);
typedef void (*lua_encodepointer_t)(lua_State *L, int idx);
typedef int (*lua_setfenv_t)(lua_State *L, int idx);
typedef int (*lua_getfenv_t)(lua_State *L, int idx);

// Errors
typedef int (*lua_error_t)(lua_State *L);

// ---------------------------------------------------------------------------
// LuauAPI — all function pointers in one struct
// ---------------------------------------------------------------------------

struct LuauAPI {
  // Compiler
  luau_compile_t luau_compile;

  // VM
  luau_load_t luau_load;
  lua_pcall_t lua_pcall;

  // Stack
  lua_gettop_t lua_gettop;
  lua_settop_t lua_settop;
  lua_insert_t lua_insert;
  lua_remove_t lua_remove;
  lua_replace_t lua_replace;
  lua_pushvalue_t lua_pushvalue;
  lua_checkstack_t lua_checkstack;
  lua_rawcheckstack_t lua_rawcheckstack;
  lua_stackdepth_t lua_stackdepth;
  lua_xmove_t lua_xmove;
  lua_xpush_t lua_xpush;

  // Type / inspection
  lua_type_t lua_type;
  lua_typename_t lua_typename;
  lua_isnumber_t lua_isnumber;
  lua_isstring_t lua_isstring;
  lua_isuserdata_t lua_isuserdata;
  lua_iscfunction_t lua_iscfunction;
  lua_isLfunction_t lua_isLfunction;
  lua_rawequal_t lua_rawequal;
  lua_equal_t lua_equal;
  lua_lessthan_t lua_lessthan;
  lua_objlen_t lua_objlen;

  // Read
  lua_tonumberx_t lua_tonumberx;
  lua_tointegerx_t lua_tointegerx;
  lua_toboolean_t lua_toboolean;
  lua_tolstring_t lua_tolstring;
  lua_touserdata_t lua_touserdata;
  lua_tothread_t lua_tothread;
  lua_topointer_t lua_topointer;
  lua_touserdatatagged_t lua_touserdatatagged;
  lua_tobuffer_t lua_tobuffer;
  lua_tovector_t lua_tovector;

  // Push
  lua_pushnil_t lua_pushnil;
  lua_pushnumber_t lua_pushnumber;
  lua_pushinteger_t lua_pushinteger;
  lua_pushinteger64_t lua_pushinteger64;
  lua_pushboolean_t lua_pushboolean;
  lua_pushstring_t lua_pushstring;
  lua_pushlstring_t lua_pushlstring;
  lua_pushcclosurek_t lua_pushcclosurek;
  lua_pushthread_t lua_pushthread;
  lua_pushvector_t lua_pushvector;
  lua_newbuffer_t lua_newbuffer;

  // Tables
  lua_createtable_t lua_createtable;
  lua_settable_t lua_settable;
  lua_gettable_t lua_gettable;
  lua_rawsetfield_t lua_rawsetfield;
  lua_rawgetfield_t lua_rawgetfield;
  lua_setfield_t lua_setfield;
  lua_getfield_t lua_getfield;
  lua_rawset_t lua_rawset;
  lua_rawget_t lua_rawget;
  lua_rawseti_t lua_rawseti;
  lua_rawgeti_t lua_rawgeti;
  lua_next_t lua_next;
  lua_cleartable_t lua_cleartable;
  lua_clonetable_t lua_clonetable;
  lua_rawiter_t lua_rawiter;

  // Metatables
  lua_getmetatable_t lua_getmetatable;
  lua_setmetatable_t lua_setmetatable;
  lua_setreadonly_t lua_setreadonly;
  lua_getreadonly_t lua_getreadonly;

  // Closures
  lua_clonefunction_t lua_clonefunction;
  lua_tocfunction_t lua_tocfunction;
  lua_getupvalue_t lua_getupvalue;
  lua_setupvalue_t lua_setupvalue;

  // Threads
  lua_newthread_t lua_newthread;
  lua_resume_t lua_resume;
  lua_status_t lua_status;
  lua_yield_t lua_yield;
  lua_isyieldable_t lua_isyieldable;
  lua_resetthread_t lua_resetthread;
  lua_isthreadreset_t lua_isthreadreset;
  lua_mainthread_t lua_mainthread;
  lua_costatus_t lua_costatus;

  // References
  lua_ref_t lua_ref;
  lua_unref_t lua_unref;

  // Userdata
  lua_newuserdatatagged_t lua_newuserdatatagged;
  lua_userdatatag_t lua_userdatatag;
  lua_setuserdatatag_t lua_setuserdatatag;
  lua_newuserdatadtor_t lua_newuserdatadtor;
  lua_setuserdatadtor_t lua_setuserdatadtor;
  lua_getuserdatadtor_t lua_getuserdatadtor;
  lua_newuserdatataggedwithmetatable_t lua_newuserdatataggedwithmetatable;

  // Direct userdata field access
  lua_userdatadirectfield_setboolean_t lua_userdatadirectfield_setboolean;
  lua_userdatadirectfield_setnumber_t lua_userdatadirectfield_setnumber;
  lua_userdatadirectfield_setinteger64_t lua_userdatadirectfield_setinteger64;
  lua_userdatadirectfield_setvector_t lua_userdatadirectfield_setvector;
  lua_userdatadirectfield_setnil_t lua_userdatadirectfield_setnil;

  // Debug
  lua_singlestep_t lua_singlestep;
  lua_breakpoint_t lua_breakpoint;
  lua_debugtrace_t lua_debugtrace;
  lua_getcoverage_t lua_getcoverage;
  lua_getinfo_t lua_getinfo;

  // Memory / GC
  lua_totalbytes_t lua_totalbytes;
  lua_setmemcat_t lua_setmemcat;
  lua_clock_t lua_clock;
  lua_gc_t lua_gc;

  // Misc
  lua_setsafeenv_t lua_setsafeenv;
  lua_callbacks_t lua_callbacks;
  lua_namecallatom_t lua_namecallatom;
  lua_getargument_t lua_getargument;
  lua_encodepointer_t lua_encodepointer;
  lua_setfenv_t lua_setfenv;
  lua_getfenv_t lua_getfenv;

  // Errors
  lua_error_t lua_error;
};

#define lua_isnil(L, idx) (g_Elytra.api.lua_type(L, idx) == LUA_TNIL)

// ---------------------------------------------------------------------------
// LuaThread / ElytraState
// ---------------------------------------------------------------------------

struct LuaThread {
  lua_State *T;
  double resumeAt;
};

struct ElytraState {
  lua_State *L = nullptr;
  LuauAPI api = {};
  std::queue<std::string> scriptQueue;
  std::mutex queueMutex;
  std::vector<LuaThread> threads;
  std::mutex threadsMutex;
  bool isResuming = false;
  bool initialized = false;
};

extern ElytraState g_Elytra;

#define lua_pop(L, n) g_Elytra.api.lua_settop(L, -(n) - 1)
extern lua_State *g_mainL;
extern lua_State *g_trueMainL;

// ---------------------------------------------------------------------------
// Function declarations
// ---------------------------------------------------------------------------

void init();
bool load_api();
void exec(lua_State *LS, const char *code);
void exec_deferred(const char *code);
void queue_script(const char *code);
void process_queue();
void resume_threads();
void track_thread(lua_State *T, double delay);
void push_func(const char *name, lua_CFunction fn);
const char *to_str(lua_State *S, int idx);
double get_yield_delay(lua_State *T);
double now();

bool hooks_init();
void hooks_shutdown();

extern void register_all(lua_State *LS);

int wait(lua_State *L);
int func_print(lua_State *S);
int custom_wait(lua_State *LS);

#endif // ELYTRA_H
