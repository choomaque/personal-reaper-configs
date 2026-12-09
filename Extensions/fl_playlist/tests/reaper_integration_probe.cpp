#include "../reaper_fl_sdk.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <string>

namespace {

using SendMessageFn = LRESULT (*)(HWND, unsigned int, WPARAM, LPARAM);
using GetMouseModFn = void (*)(const char*, int, char*, int);

SwellApi g_swell;
ReaperApi g_reaper;
SendMessageFn g_send_message = nullptr;
GetMouseModFn g_get_mouse_mod = nullptr;
HWND g_main_hwnd = nullptr;
int g_cmd_id = 0;

struct CustomActionReg {
  int uniqueSectionId;
  const char* idStr;
  const char* name;
  void* extra;
};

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

HWND FindTrackview() {
  HWND h = nullptr;
  g_swell.EnumChildWindows(g_main_hwnd, EnumChildFindTrackview, reinterpret_cast<LPARAM>(&h));
  return h;
}

bool OnCommand(int cmd, int flag) {
  (void)flag;
  if (cmd != g_cmd_id || cmd == 0) return false;

  HWND tv = FindTrackview();
  FILE* out = std::fopen("/tmp/fl_probe_out.txt", "w");
  if (!tv || !out) {
    if (out) {
      std::fprintf(out, "ERROR: no trackview\n");
      std::fclose(out);
    }
    return true;
  }

  RECT rc{};
  g_swell.GetClientRect(tv, &rc);
  POINT origin{0, 0};
  g_swell.ClientToScreen(tv, &origin);
  double t0 = 0.0, t1 = 0.0;
  g_reaper.GetSet_ArrangeView2(nullptr, false, 0, 0, &t0, &t1);
  double zoom = g_reaper.GetHZoomLevel();

  MediaTrack* tr0 = g_reaper.GetTrack(nullptr, 0);
  MediaTrack* tr1 = g_reaper.GetTrack(nullptr, 1);

  int tr0_y = -1;
  int tr1_y = -1;
  for (int cy = 0; cy < rc.bottom; cy += 4) {
    MediaTrack* hit = g_reaper.GetTrackFromPoint(origin.x + 20, origin.y + cy, nullptr);
    if (hit == tr0 && tr0_y < 0) tr0_y = cy + 12;
    if (hit == tr1 && tr1_y < 0) tr1_y = cy + 12;
  }

  // Test RMB-drag sweep erase across ALL 8 tools
  const char* tools[] = {"draw", "paint", "slice", "delete", "mute", "slip", "zoom", "select"};
  int rmb_all_ok = 1;
  for (const char* t : tools) {
    g_reaper.SetExtState("FL_Workflow", "active_tool", t, false);
    MediaItem* it = g_reaper.CreateNewMIDIItemInProj(tr0, t0 + 0.5, t0 + 1.5, nullptr);
    g_reaper.SelectAllMediaItems(nullptr, false);
    g_reaper.SetMediaItemSelected(it, true);
    g_reaper.UpdateArrange();
    int x = static_cast<int>(1.0 * zoom);
    g_send_message(tv, FL_WM_RBUTTONDOWN, FL_MK_RBUTTON, MakeLParam(x, tr0_y));
    g_send_message(tv, FL_WM_MOUSEMOVE, FL_MK_RBUTTON, MakeLParam(x + 12, tr0_y));
    g_send_message(tv, FL_WM_RBUTTONUP, 0, MakeLParam(x + 12, tr0_y));
    if (g_reaper.CountMediaItems(nullptr) != 0) {
      rmb_all_ok = 0;
    }
  }

  // After erasing the last copy (1.0s length), Draw (P) restores 1.0s from chunk cache!
  g_reaper.SetExtState("FL_Workflow", "active_tool", "draw", false);
  int px = static_cast<int>(2.0 * zoom);
  g_send_message(tv, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON, MakeLParam(px, tr1_y));
  g_send_message(tv, FL_WM_LBUTTONUP, 0, MakeLParam(px, tr1_y));
  MediaItem* restored = g_reaper.GetSelectedMediaItem(nullptr, 0);
  double restored_len = restored ? g_reaper.GetMediaItemInfo_Value(restored, "D_LENGTH") : -1.0;

  // Verify Piano Roll & Arrange Mouse Modifiers
  char mm_midi_rmb[64] = {}, mm_edge_shift[64] = {};
  g_get_mouse_mod("MM_CTX_MIDI_RMOUSE", 0, mm_midi_rmb, sizeof(mm_midi_rmb));
  g_get_mouse_mod("MM_CTX_ITEMEDGE", 1, mm_edge_shift, sizeof(mm_edge_shift));

  std::fprintf(out, "rmb_all_tools_ok=%d restored_len=%.2f mm_midi_rmb=%s mm_edge_shift=%s\n",
               rmb_all_ok, restored_len, mm_midi_rmb, mm_edge_shift);
  std::fclose(out);
  return true;
}

}  // namespace

extern "C" int ReaperPluginEntry(REAPER_PLUGIN_HINSTANCE, reaper_plugin_info_t* rec) {
  if (!rec) return 0;
  g_main_hwnd = rec->hwnd_main;
  g_reaper.GetTrackFromPoint = reinterpret_cast<decltype(g_reaper.GetTrackFromPoint)>(rec->GetFunc("GetTrackFromPoint"));
  g_reaper.GetSet_ArrangeView2 = reinterpret_cast<decltype(g_reaper.GetSet_ArrangeView2)>(rec->GetFunc("GetSet_ArrangeView2"));
  g_reaper.GetHZoomLevel = reinterpret_cast<decltype(g_reaper.GetHZoomLevel)>(rec->GetFunc("GetHZoomLevel"));
  g_reaper.GetTrack = reinterpret_cast<decltype(g_reaper.GetTrack)>(rec->GetFunc("GetTrack"));
  g_reaper.CreateNewMIDIItemInProj = reinterpret_cast<decltype(g_reaper.CreateNewMIDIItemInProj)>(rec->GetFunc("CreateNewMIDIItemInProj"));
  g_reaper.SelectAllMediaItems = reinterpret_cast<decltype(g_reaper.SelectAllMediaItems)>(rec->GetFunc("SelectAllMediaItems"));
  g_reaper.SetMediaItemSelected = reinterpret_cast<decltype(g_reaper.SetMediaItemSelected)>(rec->GetFunc("SetMediaItemSelected"));
  g_reaper.GetSelectedMediaItem = reinterpret_cast<decltype(g_reaper.GetSelectedMediaItem)>(rec->GetFunc("GetSelectedMediaItem"));
  g_reaper.GetMediaItemInfo_Value = reinterpret_cast<decltype(g_reaper.GetMediaItemInfo_Value)>(rec->GetFunc("GetMediaItemInfo_Value"));
  g_reaper.UpdateArrange = reinterpret_cast<decltype(g_reaper.UpdateArrange)>(rec->GetFunc("UpdateArrange"));
  g_reaper.CountMediaItems = reinterpret_cast<decltype(g_reaper.CountMediaItems)>(rec->GetFunc("CountMediaItems"));
  g_reaper.SetExtState = reinterpret_cast<decltype(g_reaper.SetExtState)>(rec->GetFunc("SetExtState"));
  g_get_mouse_mod = reinterpret_cast<GetMouseModFn>(rec->GetFunc("GetMouseModifier"));

  using SwellGetFuncFn = void* (*)(const char*);
  auto swell_get = reinterpret_cast<SwellGetFuncFn>(dlsym(RTLD_DEFAULT, "SWELLAPI_GetFunc"));
  if (!swell_get) return 0;
  g_swell.EnumChildWindows = reinterpret_cast<decltype(g_swell.EnumChildWindows)>(swell_get("EnumChildWindows"));
  g_swell.GetClassName = reinterpret_cast<decltype(g_swell.GetClassName)>(swell_get("GetClassName"));
  g_swell.GetWindowLong = reinterpret_cast<decltype(g_swell.GetWindowLong)>(swell_get("GetWindowLong"));
  g_swell.GetClientRect = reinterpret_cast<decltype(g_swell.GetClientRect)>(swell_get("GetClientRect"));
  g_swell.ClientToScreen = reinterpret_cast<decltype(g_swell.ClientToScreen)>(swell_get("ClientToScreen"));
  g_send_message = reinterpret_cast<SendMessageFn>(swell_get("SendMessage"));

  static CustomActionReg reg{0, "FL_TEST_PROBE", "FL Playlist Integration Probe", nullptr};
  g_cmd_id = rec->Register("custom_action", &reg);
  rec->Register("hookcommand", reinterpret_cast<void*>(OnCommand));
  return 1;
}
