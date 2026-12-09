#ifndef REAPER_FL_SDK_H
#define REAPER_FL_SDK_H

#include <cstdint>
#include <cstddef>

#define REAPER_PLUGIN_VERSION 0x20E

struct HWND__;
struct HDC__;
struct HPEN__;
struct HCURSOR__;
struct HINSTANCE__;
typedef struct HWND__* HWND;
typedef struct HDC__* HDC;
typedef struct HPEN__* HPEN;
typedef struct HCURSOR__* HCURSOR;
typedef struct HINSTANCE__* REAPER_PLUGIN_HINSTANCE;

class ReaProject;
class MediaTrack;
class MediaItem;
class MediaItem_Take;

struct GUID {
  uint32_t Data1;
  uint16_t Data2;
  uint16_t Data3;
  uint8_t Data4[8];
};

struct POINT {
  int x;
  int y;
};

struct RECT {
  int left;
  int top;
  int right;
  int bottom;
};

typedef intptr_t LRESULT;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef LRESULT (*WNDPROC)(HWND, unsigned int, WPARAM, LPARAM);
typedef int (*ENUMWINDOWSPROC)(HWND, LPARAM);

struct reaper_plugin_info_t {
  int caller_version;
  HWND hwnd_main;
  int (*Register)(const char* name, void* infostruct);
  void* (*GetFunc)(const char* name);
};

// SWELL constants verified against REAPER 7.86 libSwell.so
constexpr int FL_GWL_WNDPROC = -4;
constexpr int FL_GWL_ID = -12;

constexpr unsigned int FL_WM_DESTROY = 0x0002;
constexpr unsigned int FL_WM_PAINT = 0x000F;
constexpr unsigned int FL_WM_SETCURSOR = 0x0020;
constexpr unsigned int FL_WM_MOUSEMOVE = 0x0200;
constexpr unsigned int FL_WM_LBUTTONDOWN = 0x0201;
constexpr unsigned int FL_WM_LBUTTONUP = 0x0202;
constexpr unsigned int FL_WM_RBUTTONDOWN = 0x0204;
constexpr unsigned int FL_WM_RBUTTONUP = 0x0205;
constexpr unsigned int FL_WM_CAPTURECHANGED = 0x0215;

constexpr uintptr_t FL_MK_LBUTTON = 0x0001;
constexpr uintptr_t FL_MK_RBUTTON = 0x0002;
constexpr uintptr_t FL_MK_SHIFT = 0x0004;
constexpr uintptr_t FL_MK_CONTROL = 0x0008;

constexpr int FL_VK_SHIFT = 0x10;
constexpr int FL_VK_CONTROL = 0x11;
constexpr int FL_VK_MENU = 0x12;

constexpr int FL_PS_SOLID = 0;

inline int GetXLParam(LPARAM lp) {
  return static_cast<int>(static_cast<int16_t>(lp & 0xFFFF));
}

inline int GetYLParam(LPARAM lp) {
  return static_cast<int>(static_cast<int16_t>((lp >> 16) & 0xFFFF));
}

inline LPARAM MakeLParam(int x, int y) {
  const uint32_t lo = static_cast<uint16_t>(static_cast<int16_t>(x));
  const uint32_t hi = static_cast<uint16_t>(static_cast<int16_t>(y));
  return static_cast<LPARAM>((static_cast<uintptr_t>(hi) << 16) | lo);
}

struct SwellApi {
  intptr_t (*SetWindowLong)(HWND, int, intptr_t) = nullptr;
  intptr_t (*GetWindowLong)(HWND, int) = nullptr;
  int (*EnumChildWindows)(HWND, ENUMWINDOWSPROC, LPARAM) = nullptr;
  int (*GetClassName)(HWND, char*, int) = nullptr;
  HWND (*SetCapture)(HWND) = nullptr;
  void (*ReleaseCapture)() = nullptr;
  HWND (*GetCapture)() = nullptr;
  int (*ScreenToClient)(HWND, POINT*) = nullptr;
  int (*ClientToScreen)(HWND, POINT*) = nullptr;
  int (*GetClientRect)(HWND, RECT*) = nullptr;
  int (*InvalidateRect)(HWND, const RECT*, int) = nullptr;
  short (*GetAsyncKeyState)(int) = nullptr;
  HDC (*GetDC)(HWND) = nullptr;
  int (*ReleaseDC)(HWND, HDC) = nullptr;
  HPEN (*CreatePen)(int, int, int) = nullptr;
  void* (*SelectObject)(HDC, void*) = nullptr;
  int (*DeleteObject)(void*) = nullptr;
  int (*MoveToEx)(HDC, int, int, POINT*) = nullptr;
  int (*LineTo)(HDC, int, int) = nullptr;
  void (*SWELL_SetCursor)(HCURSOR) = nullptr;
  HCURSOR (*SWELL_LoadCursorFromFile)(const char*) = nullptr;
};

struct ReaperApi {
  const char* (*GetExePath)() = nullptr;
  void (*GetMousePosition)(int*, int*) = nullptr;
  MediaTrack* (*GetThingFromPoint)(int, int, char*, int) = nullptr;
  MediaTrack* (*GetTrackFromPoint)(int, int, int*) = nullptr;
  MediaItem* (*GetItemFromPoint)(int, int, bool, MediaItem_Take**) = nullptr;
  bool (*GetItemStateChunk)(MediaItem*, char*, int, bool) = nullptr;
  bool (*SetItemStateChunk)(MediaItem*, const char*, bool) = nullptr;
  void (*GetSet_ArrangeView2)(ReaProject*, bool, int, int, double*, double*) = nullptr;
  bool (*GetSetMediaItemInfo_String)(MediaItem*, const char*, char*, bool) = nullptr;
  const char* (*GetExtState)(const char*, const char*) = nullptr;
  void (*SetExtState)(const char*, const char*, const char*, bool) = nullptr;
  void (*genGuid)(GUID*) = nullptr;
  void (*guidToString)(const GUID*, char*) = nullptr;
  double (*SnapToGrid)(ReaProject*, double) = nullptr;
  double (*GetHZoomLevel)() = nullptr;
  MediaItem* (*CreateNewMIDIItemInProj)(MediaTrack*, double, double, const bool*) = nullptr;
  MediaItem* (*AddMediaItemToTrack)(MediaTrack*) = nullptr;
  bool (*DeleteTrackMediaItem)(MediaTrack*, MediaItem*) = nullptr;
  MediaItem* (*SplitMediaItem)(MediaItem*, double) = nullptr;
  bool (*MoveMediaItemToTrack)(MediaItem*, MediaTrack*) = nullptr;
  double (*GetMediaItemInfo_Value)(MediaItem*, const char*) = nullptr;
  bool (*SetMediaItemInfo_Value)(MediaItem*, const char*, double) = nullptr;
  int (*CountTracks)(ReaProject*) = nullptr;
  MediaTrack* (*GetTrack)(ReaProject*, int) = nullptr;
  int (*CountTrackMediaItems)(MediaTrack*) = nullptr;
  MediaItem* (*GetTrackMediaItem)(MediaTrack*, int) = nullptr;
  MediaTrack* (*GetMediaItemTrack)(MediaItem*) = nullptr;
  void (*SelectAllMediaItems)(ReaProject*, bool) = nullptr;
  void (*SetMediaItemSelected)(MediaItem*, bool) = nullptr;
  MediaItem* (*GetSelectedMediaItem)(ReaProject*, int) = nullptr;
  bool (*IsMediaItemSelected)(MediaItem*) = nullptr;
  int (*CountMediaItems)(ReaProject*) = nullptr;
  MediaItem* (*GetMediaItem)(ReaProject*, int) = nullptr;
  double (*TimeMap2_timeToQN)(ReaProject*, double) = nullptr;
  double (*TimeMap2_QNToTime)(ReaProject*, double) = nullptr;
  void (*UpdateItemInProject)(MediaItem*) = nullptr;
  void (*UpdateArrange)() = nullptr;
  void (*Undo_BeginBlock2)(ReaProject*) = nullptr;
  void (*Undo_EndBlock2)(ReaProject*, const char*, int) = nullptr;
  int (*GetToggleCommandStateEx)(int, int) = nullptr;
  void (*Main_OnCommand)(int, int) = nullptr;
};

#endif
