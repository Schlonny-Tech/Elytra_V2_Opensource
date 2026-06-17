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

#include "http.h"
#include "log.h"
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")

static std::wstring to_wstr(const std::string &s) {
  if (s.empty())
    return std::wstring();
  int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
  std::wstring result(len, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &result[0], len);
  result.resize(len - 1);
  return result;
}

static std::string to_str(const std::wstring &ws) {
  if (ws.empty())
    return std::string();
  int len = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr,
                                nullptr);
  std::string result(len, '\0');
  WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &result[0], len, nullptr,
                      nullptr);
  result.resize(len - 1);
  return result;
}

static bool http_request(const char *url, const char *method, const char *body,
                         std::string &response) {
  response.clear();

  if (!url || !method) {
    LOG("[HTTP] Invalid arguments");
    return false;
  }

  std::string urlStr(url);

  bool isHttps = false;
  std::string host;
  std::string path = "/";
  int port = 80;

  if (urlStr.find("https://") == 0) {
    isHttps = true;
    port = 443;
    urlStr = urlStr.substr(8);
  } else if (urlStr.find("http://") == 0) {
    urlStr = urlStr.substr(7);
  } else {
    LOG("[HTTP] Invalid URL format: %s", url);
    return false;
  }

  size_t slashPos = urlStr.find('/');
  if (slashPos != std::string::npos) {
    host = urlStr.substr(0, slashPos);
    path = urlStr.substr(slashPos);
  } else {
    host = urlStr;
  }

  if (host.empty()) {
    LOG("[HTTP] Empty host");
    return false;
  }

  LOG("[HTTP] %s %s:%d%s", method, host.c_str(), port, path.c_str());

  HINTERNET hSession =
      WinHttpOpen(L"Elytra/2.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!hSession) {
    LOG("[HTTP] WinHttpOpen failed: %d", GetLastError());
    return false;
  }

  HINTERNET hConnect = WinHttpConnect(hSession, to_wstr(host).c_str(), port, 0);
  if (!hConnect) {
    LOG("[HTTP] WinHttpConnect failed: %d", GetLastError());
    WinHttpCloseHandle(hSession);
    return false;
  }

  DWORD flags = isHttps ? WINHTTP_FLAG_SECURE : 0;
  HINTERNET hRequest = WinHttpOpenRequest(
      hConnect, to_wstr(method).c_str(), to_wstr(path).c_str(), nullptr,
      WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
  if (!hRequest) {
    LOG("[HTTP] WinHttpOpenRequest failed: %d", GetLastError());
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return false;
  }

  LPCWSTR headers = WINHTTP_NO_ADDITIONAL_HEADERS;
  DWORD headersLen = 0;
  std::wstring wheaders;

  if (body) {
    wheaders = L"Content-Type: application/x-www-form-urlencoded\r\n";
    headers = wheaders.c_str();
    headersLen = -1;
  }

  DWORD bodyLen = body ? (DWORD)strlen(body) : 0;

  if (!WinHttpSendRequest(hRequest, headers, headersLen,
                          body ? (LPVOID)body : WINHTTP_NO_REQUEST_DATA,
                          bodyLen, bodyLen, 0)) {
    LOG("[HTTP] WinHttpSendRequest failed: %d", GetLastError());
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return false;
  }

  if (!WinHttpReceiveResponse(hRequest, nullptr)) {
    LOG("[HTTP] WinHttpReceiveResponse failed: %d", GetLastError());
    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return false;
  }

  DWORD bytesRead = 0;
  char buffer[4096];
  while (WinHttpReadData(hRequest, buffer, sizeof(buffer), &bytesRead) &&
         bytesRead > 0) {
    response.append(buffer, bytesRead);
  }

  WinHttpCloseHandle(hRequest);
  WinHttpCloseHandle(hConnect);
  WinHttpCloseHandle(hSession);

  LOG("[HTTP] %s %s -> %zu bytes", method, url, response.size());
  return !response.empty();
}

bool http_get(const char *url, std::string &response) {
  return http_request(url, "GET", nullptr, response);
}

bool http_post(const char *url, const char *body, std::string &response) {
  return http_request(url, "POST", body, response);
}
