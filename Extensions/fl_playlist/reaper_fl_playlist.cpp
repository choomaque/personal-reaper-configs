#include "fl_playlist_engine.h"

#include <cstring>
#include <dlfcn.h>
#include <memory>
#include <string>

namespace {

SwellApi g_swell;
ReaperApi g_reaper;
std::unique_ptr<fl_playlist::FlPlaylistEngine> g_engine;
HWND g_main_hwnd = nullptr;
bool g_timer_registered = false;

template <typename T>
bool LoadReaperFn(reaper_plugin_info_t* rec, const char* name, T& out) {
  out = reinterpret_cast<T>(rec->GetFunc(name));
  return out != nullptr;
}

template <typename T>
bool LoadSwellFn(void* (*get_fn)(const char*), const char* name, T& out) {
  out = reinterpret_cast<T>(get_fn(name));
  return out != nullptr;
}

bool LoadAllApis(reaper_plugin_info_t* rec) {
  bool ok = true;
  ok &= LoadReaperFn(rec, "GetExePath", g_reaper.GetExePath);
  ok &= LoadReaperFn(rec, "GetMousePosition", g_reaper.GetMousePosition);
  ok &= LoadReaperFn(rec, "GetThingFromPoint", g_reaper.GetThingFromPoint);
  ok &= LoadReaperFn(rec, "GetTrackFromPoint", g_reaper.GetTrackFromPoint);
  ok &= LoadReaperFn(rec, "GetItemFromPoint", g_reaper.GetItemFromPoint);
  ok &= LoadReaperFn(rec, "GetItemStateChunk", g_reaper.GetItemStateChunk);
  ok &= LoadReaperFn(rec, "SetItemStateChunk", g_reaper.SetItemStateChunk);
  ok &= LoadReaperFn(rec, "GetSet_ArrangeView2", g_reaper.GetSet_ArrangeView2);
  ok &= LoadReaperFn(rec, "GetSetMediaItemInfo_String", g_reaper.GetSetMediaItemInfo_String);
  ok &= LoadReaperFn(rec, "GetExtState", g_reaper.GetExtState);
  ok &= LoadReaperFn(rec, "SetExtState", g_reaper.SetExtState);
  ok &= LoadReaperFn(rec, "genGuid", g_reaper.genGuid);
  ok &= LoadReaperFn(rec, "guidToString", g_reaper.guidToString);
  ok &= LoadReaperFn(rec, "SnapToGrid", g_reaper.SnapToGrid);
  ok &= LoadReaperFn(rec, "GetHZoomLevel", g_reaper.GetHZoomLevel);
  ok &= LoadReaperFn(rec, "CreateNewMIDIItemInProj", g_reaper.CreateNewMIDIItemInProj);
  ok &= LoadReaperFn(rec, "AddMediaItemToTrack", g_reaper.AddMediaItemToTrack);
  ok &= LoadReaperFn(rec, "DeleteTrackMediaItem", g_reaper.DeleteTrackMediaItem);
  ok &= LoadReaperFn(rec, "SplitMediaItem", g_reaper.SplitMediaItem);
  ok &= LoadReaperFn(rec, "MoveMediaItemToTrack", g_reaper.MoveMediaItemToTrack);
  ok &= LoadReaperFn(rec, "GetMediaItemInfo_Value", g_reaper.GetMediaItemInfo_Value);
  ok &= LoadReaperFn(rec, "SetMediaItemInfo_Value", g_reaper.SetMediaItemInfo_Value);
  ok &= LoadReaperFn(rec, "CountTracks", g_reaper.CountTracks);
  ok &= LoadReaperFn(rec, "GetTrack", g_reaper.GetTrack);
  ok &= LoadReaperFn(rec, "CountTrackMediaItems", g_reaper.CountTrackMediaItems);
  ok &= LoadReaperFn(rec, "GetTrackMediaItem", g_reaper.GetTrackMediaItem);
  ok &= LoadReaperFn(rec, "GetMediaItemTrack", g_reaper.GetMediaItemTrack);
  ok &= LoadReaperFn(rec, "SelectAllMediaItems", g_reaper.SelectAllMediaItems);
  ok &= LoadReaperFn(rec, "SetMediaItemSelected", g_reaper.SetMediaItemSelected);
  ok &= LoadReaperFn(rec, "GetSelectedMediaItem", g_reaper.GetSelectedMediaItem);
  ok &= LoadReaperFn(rec, "IsMediaItemSelected", g_reaper.IsMediaItemSelected);
  ok &= LoadReaperFn(rec, "CountMediaItems", g_reaper.CountMediaItems);
  ok &= LoadReaperFn(rec, "GetMediaItem", g_reaper.GetMediaItem);
  ok &= LoadReaperFn(rec, "TimeMap2_timeToQN", g_reaper.TimeMap2_timeToQN);
  ok &= LoadReaperFn(rec, "TimeMap2_QNToTime", g_reaper.TimeMap2_QNToTime);
  ok &= LoadReaperFn(rec, "UpdateItemInProject", g_reaper.UpdateItemInProject);
  ok &= LoadReaperFn(rec, "UpdateArrange", g_reaper.UpdateArrange);
  ok &= LoadReaperFn(rec, "Undo_BeginBlock2", g_reaper.Undo_BeginBlock2);
  ok &= LoadReaperFn(rec, "Undo_EndBlock2", g_reaper.Undo_EndBlock2);
  ok &= LoadReaperFn(rec, "GetToggleCommandStateEx", g_reaper.GetToggleCommandStateEx);
  ok &= LoadReaperFn(rec, "Main_OnCommand", g_reaper.Main_OnCommand);
  if (!ok) return false;

  using SwellGetFuncFn = void* (*)(const char*);
  auto swell_get = reinterpret_cast<SwellGetFuncFn>(dlsym(RTLD_DEFAULT, "SWELLAPI_GetFunc"));
  if (!swell_get && g_reaper.GetExePath) {
    std::string lib_path = std::string(g_reaper.GetExePath()) + "/libSwell.so";
    void* handle = dlopen(lib_path.c_str(), RTLD_LAZY | RTLD_NOLOAD);
    if (handle) {
      swell_get = reinterpret_cast<SwellGetFuncFn>(dlsym(handle, "SWELLAPI_GetFunc"));
    }
  }
  if (!swell_get) return false;

  ok &= LoadSwellFn(swell_get, "SetWindowLong", g_swell.SetWindowLong);
  ok &= LoadSwellFn(swell_get, "GetWindowLong", g_swell.GetWindowLong);
  ok &= LoadSwellFn(swell_get, "EnumChildWindows", g_swell.EnumChildWindows);
  ok &= LoadSwellFn(swell_get, "GetClassName", g_swell.GetClassName);
  ok &= LoadSwellFn(swell_get, "SetCapture", g_swell.SetCapture);
  ok &= LoadSwellFn(swell_get, "ReleaseCapture", g_swell.ReleaseCapture);
  ok &= LoadSwellFn(swell_get, "GetCapture", g_swell.GetCapture);
  ok &= LoadSwellFn(swell_get, "ScreenToClient", g_swell.ScreenToClient);
  ok &= LoadSwellFn(swell_get, "ClientToScreen", g_swell.ClientToScreen);
  ok &= LoadSwellFn(swell_get, "GetClientRect", g_swell.GetClientRect);
  ok &= LoadSwellFn(swell_get, "InvalidateRect", g_swell.InvalidateRect);
  ok &= LoadSwellFn(swell_get, "GetAsyncKeyState", g_swell.GetAsyncKeyState);
  ok &= LoadSwellFn(swell_get, "GetDC", g_swell.GetDC);
  ok &= LoadSwellFn(swell_get, "ReleaseDC", g_swell.ReleaseDC);
  ok &= LoadSwellFn(swell_get, "CreatePen", g_swell.CreatePen);
  ok &= LoadSwellFn(swell_get, "SelectObject", g_swell.SelectObject);
  ok &= LoadSwellFn(swell_get, "DeleteObject", g_swell.DeleteObject);
  ok &= LoadSwellFn(swell_get, "MoveToEx", g_swell.MoveToEx);
  ok &= LoadSwellFn(swell_get, "LineTo", g_swell.LineTo);
  LoadSwellFn(swell_get, "SWELL_SetCursor", g_swell.SWELL_SetCursor);
  LoadSwellFn(swell_get, "SWELL_LoadCursorFromFile", g_swell.SWELL_LoadCursorFromFile);
  return ok;
}

LRESULT TrackviewWndProc(HWND hwnd, unsigned int msg, WPARAM wParam, LPARAM lParam) {
  if (!g_engine) return 0;
  return g_engine->HandleMessage(hwnd, msg, wParam, lParam);
}

int EnumChildFindTrackview(HWND child, LPARAM lParam) {
  char cls[128] = {};
  g_swell.GetClassName(child, cls, sizeof(cls));
  if (std::strcmp(cls, "REAPERTrackListWindow") == 0) {
    intptr_t id = g_swell.GetWindowLong(child, FL_GWL_ID);
    HWND* best = reinterpret_cast<HWND*>(lParam);
    if (!*best || id == 1000) {
      *best = child;
      if (id == 1000) return 0;
    }
  }
  return 1;
}

void TryAttachTrackview() {
  if (!g_engine || g_engine->trackview_hwnd() || !g_main_hwnd) return;
  HWND found = nullptr;
  g_swell.EnumChildWindows(g_main_hwnd, EnumChildFindTrackview, reinterpret_cast<LPARAM>(&found));
  if (!found) return;

  auto prev = reinterpret_cast<WNDPROC>(
      g_swell.SetWindowLong(found, FL_GWL_WNDPROC, reinterpret_cast<intptr_t>(TrackviewWndProc)));
  if (prev && prev != TrackviewWndProc) {
    g_engine->Attach(found, prev);
    if (g_swell.SWELL_LoadCursorFromFile && g_reaper.GetExePath) {
      std::string base = std::string(g_reaper.GetExePath()) + "/Resources/";
      g_engine->SetCursors(
          g_swell.SWELL_LoadCursorFromFile((base + "arrowdel.cur").c_str()),
          g_swell.SWELL_LoadCursorFromFile((base + "brush.cur").c_str()));
    }
    g_reaper.SetExtState(fl_playlist::kExtSection, "plugin_status", "attached", false);
  }
}

void OnTimer() {
  if (g_engine && !g_engine->trackview_hwnd()) {
    TryAttachTrackview();
  }
}

}  // namespace

extern "C" int ReaperPluginEntry(REAPER_PLUGIN_HINSTANCE hInstance, reaper_plugin_info_t* rec) {
  (void)hInstance;
  if (!rec) {
    if (g_engine) {
      g_engine->Detach();
      g_engine.reset();
    }
    return 0;
  }

  if (rec->caller_version != REAPER_PLUGIN_VERSION || !rec->GetFunc || !rec->Register) {
    return 0;
  }
  if (!LoadAllApis(rec)) {
    return 0;
  }

  g_engine = std::make_unique<fl_playlist::FlPlaylistEngine>(g_swell, g_reaper);
  g_main_hwnd = rec->hwnd_main;
  TryAttachTrackview();
  if (!g_timer_registered) {
    rec->Register("timer", reinterpret_cast<void*>(OnTimer));
    g_timer_registered = true;
  }
  return 1;
}
