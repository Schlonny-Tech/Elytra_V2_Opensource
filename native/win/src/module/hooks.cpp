/*
 * Elytra Hooks System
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
#include <atomic>
#include <cstring>
#include <funchook.h>
#include <mutex>
#include <psapi.h>
#include <queue>
#include <string>
#include <vector>
#include <windows.h>

extern ElytraState g_Elytra;

std::atomic<bool> g_hooksInstalled = false;
std::atomic<int> g_hookCallCount = 0;

static std::mutex g_hookLogMutex;
static std::vector<std::string> g_hookLog;
static std::atomic<bool> g_initialized = false;
static std::mutex g_execMutex;
static std::queue<std::string> g_scriptQueue;
static bool g_resuming = false;

typedef int (*luaL_sandbox_t)(lua_State *L);

static luaL_sandbox_t orig_luaL_sandbox = nullptr;
static funchook_t *fh = nullptr;

lua_State *g_trueMainL = nullptr;

void RegisterHookCall(const char *info) {
  g_hookCallCount.fetch_add(1, std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lk(g_hookLogMutex);
    g_hookLog.push_back(info);
    if (g_hookLog.size() > 128)
      g_hookLog.erase(g_hookLog.begin());
  }
}

std::vector<std::string> GetHookLog() {
  std::lock_guard<std::mutex> lk(g_hookLogMutex);
  return g_hookLog;
}

bool IsHooksInstalled() {
  return g_hooksInstalled.load(std::memory_order_relaxed);
}

int GetHookCallCount() {
  return g_hookCallCount.load(std::memory_order_relaxed);
}

void exec_deferred(const char *code) {
  std::lock_guard<std::mutex> lk(g_execMutex);
  g_scriptQueue.push(code);
}

static bool vq(uintptr_t a, size_t s) {
  MEMORY_BASIC_INFORMATION m;
  if (!VirtualQuery((LPCVOID)a, &m, sizeof(m)))
    return false;
  if (m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
    return false;
  return (a + s) <= ((uintptr_t)m.BaseAddress + m.RegionSize);
}

static bool protect_ok(DWORD p) {
  if (p & (PAGE_GUARD | PAGE_NOACCESS))
    return false;
  p &= 0xFF;
  return p == PAGE_READONLY || p == PAGE_READWRITE || p == PAGE_WRITECOPY ||
         p == PAGE_EXECUTE_READ || p == PAGE_EXECUTE_READWRITE ||
         p == PAGE_EXECUTE_WRITECOPY;
}

static uint64_t rq(const uint8_t *b, size_t o) {
  if (!vq((uintptr_t)(b + o), 8))
    return 0;
  uint64_t v;
  memcpy(&v, b + o, 8);
  return v;
}

static bool lp(uint64_t x) { return x > 0x10000 && x < 0x0000800000000000ULL; }
static bool cp(uint64_t a, uint64_t b, uint64_t d) {
  return (a > b) ? (a - b) < d : (b - a) < d;
}

static int score_state(const uint8_t *b) {
  if (!vq((uintptr_t)b, 0x80))
    return 0;
  uint64_t q00 = rq(b, 0), q08 = rq(b, 8), q10 = rq(b, 16), q18 = rq(b, 24),
           q20 = rq(b, 32), q28 = rq(b, 40);
  uint64_t q30 = rq(b, 48), q38 = rq(b, 56), q40 = rq(b, 64), q48 = rq(b, 72),
           q50 = rq(b, 80);
  uint64_t q58 = rq(b, 88), q60 = rq(b, 96), q68 = rq(b, 104), q70 = rq(b, 112),
           q78 = rq(b, 120);
  if (q48 != 0x000000080000002DULL || (q00 & 0xFF) != 0x0A || q20 != q40 ||
      q60 != 0)
    return 0;
  if (!lp(q08) || !lp(q10) || !lp(q18) || !lp(q20) || !lp(q28) || !lp(q30) ||
      !lp(q38) || !lp(q58))
    return 0;
  if (q68 && !lp(q68))
    return 0;
  int s = 26;
  if (q00 == 0x0A || q00 == 0x10A || q00 == 0x20A || q00 == 0x40A)
    s += 12;
  else
    s += 3;
  if ((q50 >> 32) <= 0x100)
    s += 3;
  if (cp(q08, q10, 0x1000))
    s += 10;
  else if (cp(q08, q10, 0x100000))
    s += 4;
  if (cp(q20, q38, 0x100000))
    s += 6;
  if (q68 && cp(q18, q68, 0x100000))
    s += 6;
  if (q08 != q10)
    s += 2;
  if (q70 == 0 || lp(q70))
    s += 2;
  if (q78 == 0)
    s += 2;
  return s;
}

static bool is_thread_block(uintptr_t a) {
  if (!vq(a, 0x100))
    return false;
  const uint8_t *b = (const uint8_t *)a;
  return (rq(b, 0) & 0xFF) == 0x0A && rq(b, 32) == rq(b, 64) &&
         rq(b, 72) == 0x000000080000002DULL && rq(b, 96) == 0;
}

static void capture(lua_State *L) {
  if (g_initialized.load(std::memory_order_relaxed))
    return;
  g_trueMainL = L;
  g_mainL = L;
  g_Elytra.L = L;
  g_Elytra.initialized = true;
  g_initialized.store(true, std::memory_order_release);
  LOG("[INIT] Captured: 0x%p", (void *)L);
  RegisterHookCall("INIT: captured");
}

static void pattern_scan() {
  const uint64_t needle = 0x000000080000002DULL;

  struct Hit {
    uintptr_t addr;
    int score;
  };
  Hit best = {0, 0};

  SYSTEM_INFO si;
  GetSystemInfo(&si);
  uintptr_t addr = (uintptr_t)si.lpMinimumApplicationAddress;
  uintptr_t max = (uintptr_t)si.lpMaximumApplicationAddress;
  MEMORY_BASIC_INFORMATION mbi;

  while (addr < max) {
    if (g_initialized.load(std::memory_order_relaxed))
      return;
    if (!VirtualQuery((LPCVOID)addr, &mbi, sizeof(mbi)))
      break;
    uintptr_t base = (uintptr_t)mbi.BaseAddress;
    size_t sz = mbi.RegionSize;
    addr = base + sz;
    if (mbi.State != MEM_COMMIT || !protect_ok(mbi.Protect))
      continue;
    if (mbi.Type != MEM_PRIVATE || mbi.Protect != PAGE_READWRITE)
      continue;
    if (sz < 0x100 || sz > 0x4000000)
      continue;

    const uint8_t *p = (const uint8_t *)base;
    for (size_t i = 0x48; i + 0x100 < sz; i += 8) {
      if (g_initialized.load(std::memory_order_relaxed))
        return;
      if (*(const uint64_t *)(p + i) != needle)
        continue;
      uintptr_t obj = base + i - 0x48;
      if (!is_thread_block(obj))
        continue;
      int sc = score_state((const uint8_t *)obj);
      if (sc > best.score) {
        best.addr = obj;
        best.score = sc;
      }
    }
  }

  if (best.addr) {
    LOG("[SCAN] Found: 0x%p s=%d", (void *)best.addr, best.score);
    capture((lua_State *)best.addr);
  }
}

static void drain() {
  if (g_resuming || !g_trueMainL)
    return;
  g_resuming = true;
  std::queue<std::string> q;
  {
    std::lock_guard<std::mutex> lk(g_execMutex);
    std::swap(q, g_scriptQueue);
  }
  while (!q.empty()) {
    exec(g_trueMainL, q.front().c_str());
    q.pop();
  }
  resume_threads();
  g_resuming = false;
}

static int hook_lua_type(lua_State *L, int idx) {
  capture(L);
  if (g_trueMainL)
    drain();
  return g_Elytra.api.lua_type(L, idx);
}

static int hook_luaL_sandbox(lua_State *L) {
  capture(L);
  int r = orig_luaL_sandbox(L);
  if (g_trueMainL)
    drain();
  return r;
}

bool hooks_init() {
  LOG("========================================");
  LOG("Initializing hooks...");
  LOG("========================================");

  HMODULE h = GetModuleHandleA("Luau.VM.dll");
  if (!h) {
    LOG("Luau.VM.dll not found");
    return false;
  }
  LOG("Luau.VM.dll: 0x%p", (void *)h);

  fh = funchook_create();
  if (!fh) {
    LOG("funchook_create failed");
    return false;
  }

  if (funchook_prepare(fh, (void **)&g_Elytra.api.lua_type,
                       (void *)hook_lua_type) != 0) {
    LOG("lua_type hook failed");
    funchook_destroy(fh);
    fh = nullptr;
    return false;
  }
  LOG("lua_type: OK");

  orig_luaL_sandbox = (luaL_sandbox_t)GetProcAddress(h, "luaL_sandbox");
  if (!orig_luaL_sandbox)
    orig_luaL_sandbox = (luaL_sandbox_t)GetProcAddress(h, "luaL_sandboxthread");
  if (orig_luaL_sandbox) {
    funchook_prepare(fh, (void **)&orig_luaL_sandbox,
                     (void *)hook_luaL_sandbox);
    LOG("luaL_sandbox: OK");
  }

  if (funchook_install(fh, 0) != 0) {
    LOG("funchook_install failed");
    funchook_destroy(fh);
    fh = nullptr;
    return false;
  }

  g_hooksInstalled.store(true, std::memory_order_release);
  pattern_scan();

  if (!g_initialized.load(std::memory_order_relaxed))
    LOG("Scan didn't find state, hooks may catch it");
  LOG("========================================");
  return true;
}

void hooks_shutdown() {
  if (fh) {
    funchook_uninstall(fh, 0);
    funchook_destroy(fh);
    fh = nullptr;
  }
  g_hooksInstalled.store(false, std::memory_order_release);
}
