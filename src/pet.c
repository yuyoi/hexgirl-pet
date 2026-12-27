// Hex Girl desktop pet: she dances on the desktop, GBA style. One .exe, nothing to install.
// Drag her with the left button. Right click: size, pause, always on top, quit. Double click: pause / dance.
// Her pictures (a pixel sprite, 30 colours) are built into the .exe from sprites/.
#define UNICODE
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "sprites.h"              // SW SH NFRAMES FRAME_US FOOT_Y MID_X spritePal[] spriteAt[] (rcdata 1: run lengths)

enum { M_X1 = 101, M_TOP = 110, M_PAUSE, M_HOME, M_QUIT, WM_TRAY = WM_APP + 1 };
static HWND win; static HDC mem; static HBITMAP dib; static uint32_t *bits; static int zoom = 3, topmost = 1, paused, moved, posX, posY;
static const uint8_t *pix; static uint8_t cur[SW * SH]; static int frame = -1; static double played; static DWORD last;        // ms she has danced
static int dragging; static POINT grab; static NOTIFYICONDATAW tray; static UINT taskbarMade; static wchar_t ini[MAX_PATH];

static double now(void) { DWORD t = timeGetTime(), d = t - last; last = t; if (!paused && d < 60000) played += d; return played; }      // never runs backwards (the fast counter does, on old two-core PCs with XP)

static void unpack(int f) {                                  // (how many, colour) pairs, row after row
  const uint8_t *p = pix + spriteAt[f], *e = pix + spriteAt[f + 1]; int o = 0;
  while (p < e) { int n = *p++, c = *p++; while (n-- && o < SW * SH) cur[o++] = c; }
}
static void show(void) {
  int w = SW * zoom, h = SH * zoom; uint32_t *row = bits;
  for (int y = 0; y < SH; y++) {
    for (int x = 0; x < SW; x++) { uint32_t c = spritePal[cur[y * SW + x]]; for (int k = 0; k < zoom; k++) row[x * zoom + k] = c; }
    for (int k = 1; k < zoom; k++) memcpy(row + k * w, row, w * 4);
    row += w * zoom;
  }
  POINT at = {posX, posY}, zero = {0, 0}; SIZE sz = {w, h}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  HDC s = GetDC(NULL); UpdateLayeredWindow(win, s, &at, &sz, mem, &zero, 0, &bf, ULW_ALPHA); ReleaseDC(NULL, s);
}
static void canvas(void) {
  BITMAPINFO bi = {0}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = SW * zoom; bi.bmiHeader.biHeight = -SH * zoom; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
  void *p = NULL; HBITMAP n = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &p, NULL, 0); if (!n) return;
  if (!mem) mem = CreateCompatibleDC(NULL);
  SelectObject(mem, n); if (dib) DeleteObject(dib);
  dib = n; bits = p;
}
static RECT work(void) { MONITORINFO mi = {0}; mi.cbSize = sizeof mi; POINT p = {posX + SW * zoom / 2, posY + SH * zoom / 2}; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY), &mi); return mi.rcWork; }
static void home(void) { RECT r; SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0); posX = r.right - (r.right - r.left) / 4 - SW * zoom; posY = r.bottom - FOOT_Y * zoom; moved = 0; }      // her feet on the taskbar, right side but clear of the notifications
static void onscreen(void) {                                 // never lost outside the screens
  RECT me = {posX + (MID_X - 20) * zoom, posY + 10 * zoom, posX + (MID_X + 20) * zoom, posY + FOOT_Y * zoom}, r = work(), x;
  if (!IntersectRect(&x, &me, &r) || x.right - x.left < 24 || x.bottom - x.top < 24) home();
}
static void put(const wchar_t *k, int v) { wchar_t s[16]; wsprintfW(s, L"%d", v); WritePrivateProfileStringW(L"pet", k, s, ini); }
static void save(void) { put(L"zoom", zoom); put(L"top", topmost); put(L"moved", moved); put(L"x", posX); put(L"y", posY); }
static void size(int z) {                                    // her feet stay where they are
  int fx = posX + MID_X * zoom, fy = posY + FOOT_Y * zoom; zoom = z; canvas(); posX = fx - MID_X * z; posY = fy - FOOT_Y * z; if (moved) onscreen(); else home(); show(); save();
}
static void pause(int p) { now(); paused = p; }
static void tick(void) {
  if (paused) return;
  int f = (int)((int64_t)(now() * 1e3) / FRAME_US % NFRAMES);
  if (f != frame) { frame = f; unpack(f); show(); }
}
static void menu(void) {
  HMENU m = CreatePopupMenu(), s = CreatePopupMenu(); wchar_t t[24]; POINT p; GetCursorPos(&p);
  for (int z = 1; z <= 6; z++) { wsprintfW(t, L"%dx", z); AppendMenuW(s, MF_STRING | (z == zoom ? MF_CHECKED : 0), M_X1 + z - 1, t); }
  AppendMenuW(m, MF_STRING, M_PAUSE, paused ? L"Dance" : L"Pause"); AppendMenuW(m, MF_POPUP, (UINT_PTR)s, L"Size");
  AppendMenuW(m, MF_STRING | (topmost ? MF_CHECKED : 0), M_TOP, L"Always on top"); AppendMenuW(m, MF_STRING, M_HOME, L"Back to the taskbar");
  AppendMenuW(m, MF_SEPARATOR, 0, NULL); AppendMenuW(m, MF_STRING, M_QUIT, L"Quit");
  SetForegroundWindow(win); TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, win, NULL); PostMessageW(win, WM_NULL, 0, 0); DestroyMenu(m);
}
static LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM a, LPARAM b) {
  if (taskbarMade && msg == taskbarMade) { Shell_NotifyIconW(NIM_ADD, &tray); return 0; }
  switch (msg) {
  case WM_TIMER: tick(); return 0;
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;               // clicking her never takes the keyboard from your program
  case WM_LBUTTONDOWN: { POINT p; GetCursorPos(&p); grab.x = p.x - posX; grab.y = p.y - posY; dragging = 1; SetCapture(w); return 0; }
  case WM_MOUSEMOVE: if (dragging) { POINT p; GetCursorPos(&p); int x = p.x - grab.x, y = p.y - grab.y; if (x != posX || y != posY) { posX = x; posY = y; moved = 1; dragging = 2; SetWindowPos(w, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); } } return 0;
  case WM_LBUTTONUP: if (dragging) { int d = dragging; ReleaseCapture(); if (d == 2) { RECT r = work(); int feet = posY + FOOT_Y * zoom; if (abs(feet - r.bottom) < 26) posY = r.bottom - FOOT_Y * zoom; onscreen(); show(); save(); } } return 0;       // let go near the taskbar: she lands on it
  case WM_CAPTURECHANGED: dragging = 0; return 0;
  case WM_LBUTTONDBLCLK: pause(!paused); return 0;
  case WM_RBUTTONUP: menu(); return 0;
  case WM_TRAY: if (LOWORD(b) == WM_RBUTTONUP || LOWORD(b) == WM_LBUTTONUP) menu(); return 0;
  case WM_SETCURSOR: SetCursor(LoadCursorW(NULL, IDC_HAND)); return TRUE;
  case WM_DISPLAYCHANGE: case WM_SETTINGCHANGE: if (bits && (msg == WM_DISPLAYCHANGE || a == SPI_SETWORKAREA)) { if (moved) onscreen(); else home(); show(); } return 0;
  case WM_COMMAND:
    if (LOWORD(a) >= M_X1 && LOWORD(a) < M_X1 + 6) size(LOWORD(a) - M_X1 + 1);
    else if (LOWORD(a) == M_PAUSE) pause(!paused);
    else if (LOWORD(a) == M_HOME) { home(); show(); save(); }
    else if (LOWORD(a) == M_TOP) { topmost = !topmost; SetWindowPos(w, topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); save(); }
    else if (LOWORD(a) == M_QUIT) DestroyWindow(w);
    return 0;
  case WM_ENDSESSION: if (a) save(); return 0;
  case WM_DESTROY: save(); Shell_NotifyIconW(NIM_DELETE, &tray); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(w, msg, a, b);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR line, int nshow) {
  (void)prev; (void)line; (void)nshow;
  HWND old = FindWindowW(L"HexGirlPet", NULL); if (old) { PostMessageW(old, WM_COMMAND, M_HOME, 0); return 0; }          // started twice: the one that runs comes back to the taskbar
  HMODULE u = GetModuleHandleW(L"user32"); BOOL (WINAPI *aware)(void) = (void *)GetProcAddress(u, "SetProcessDPIAware"); if (aware) aware();       // sharp dots on any screen
  GetModuleFileNameW(NULL, ini, MAX_PATH - 8); wchar_t *dot = wcsrchr(ini, L'.'); if (dot) wcscpy(dot, L".ini");
  pix = LockResource(LoadResource(NULL, FindResourceW(NULL, MAKEINTRESOURCEW(1), MAKEINTRESOURCEW(10)))); if (!pix) return 1;
  int fit = GetSystemMetrics(SM_CYSCREEN) / 540; if (fit < 2) fit = 2; if (fit > 6) fit = 6;                                  // 4x on a 4K screen, 2x on full HD
  zoom = GetPrivateProfileIntW(L"pet", L"zoom", fit, ini); if (zoom < 1 || zoom > 6) zoom = fit;
  topmost = GetPrivateProfileIntW(L"pet", L"top", 1, ini) != 0; moved = GetPrivateProfileIntW(L"pet", L"moved", 0, ini) != 0;
  if (moved) { posX = (int)GetPrivateProfileIntW(L"pet", L"x", 0, ini); posY = (int)GetPrivateProfileIntW(L"pet", L"y", 0, ini); onscreen(); } else home();
  WNDCLASSW c = {0}; c.style = CS_DBLCLKS; c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = L"HexGirlPet"; RegisterClassW(&c);
  win = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | (topmost ? WS_EX_TOPMOST : 0), c.lpszClassName, L"Hex Girl", WS_POPUP, posX, posY, SW * zoom, SH * zoom, NULL, NULL, inst, NULL); if (!win) return 1;
  last = timeGetTime(); canvas(); if (!bits) return 1;
  tick(); ShowWindow(win, SW_SHOWNOACTIVATE);
  tray.cbSize = NOTIFYICONDATAW_V2_SIZE; tray.hWnd = win; tray.uID = 1; tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; tray.uCallbackMessage = WM_TRAY; tray.hIcon = LoadImageW(inst, MAKEINTRESOURCEW(2), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0); wcscpy(tray.szTip, L"Hex Girl"); taskbarMade = RegisterWindowMessageW(L"TaskbarCreated"); Shell_NotifyIconW(NIM_ADD, &tray);
  SetTimer(win, 1, 15, NULL); MSG m; while (GetMessageW(&m, NULL, 0, 0) > 0) DispatchMessageW(&m);
  return 0;
}
