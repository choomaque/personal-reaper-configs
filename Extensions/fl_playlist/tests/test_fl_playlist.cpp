#include "../fl_playlist_engine.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

struct FakeItem {
  int id = 0;
  int track_idx = 0;
  double pos = 0.0;
  double len = 2.0;
  int y0 = 0;
  int y1 = 100;
  bool selected = false;
  bool muted = false;
  bool loopsrc = false;
  std::string guid;
  std::string chunk;
};

struct FakeTrack {
  int idx = 0;
  int y0 = 0;
  int y1 = 100;
};

struct RecordedMsg {
  unsigned int msg = 0;
  WPARAM wp = 0;
  LPARAM lp = 0;
};

namespace {

HWND kTrackviewHwnd = reinterpret_cast<HWND>(0x1001);

struct MockEnv {
  SwellApi swell{};
  ReaperApi reaper{};
  std::vector<FakeTrack> tracks;
  std::vector<FakeItem*> items;
  std::map<std::string, std::string> ext_state;
  std::vector<RecordedMsg> orig_msgs;
  HWND captured = nullptr;
  int undo_begins = 0;
  int undo_ends = 0;
  int arrange_updates = 0;
  int paint_line_draws = 0;
  int invalidates = 0;
  int guid_seq = 0;
  int item_seq = 100;
  bool snap_on = true;
  bool alt_down = false;
  bool ctrl_down = false;
  bool shift_down = false;
  double zoom = 100.0;
  double view_start = 0.0;
  double view_end = 10.0;
} g_env;

LRESULT OrigWndProc(HWND, unsigned int msg, WPARAM wp, LPARAM lp) {
  g_env.orig_msgs.push_back({msg, wp, lp});
  return 42;
}

void ResetEnv() {
  for (auto* it : g_env.items) delete it;
  g_env.items.clear();
  g_env.tracks.clear();
  g_env.ext_state.clear();
  g_env.orig_msgs.clear();
  g_env.captured = nullptr;
  g_env.undo_begins = 0;
  g_env.undo_ends = 0;
  g_env.arrange_updates = 0;
  g_env.paint_line_draws = 0;
  g_env.invalidates = 0;
  g_env.guid_seq = 0;
  g_env.item_seq = 100;
  g_env.snap_on = true;
  g_env.alt_down = false;
  g_env.ctrl_down = false;
  g_env.shift_down = false;
  g_env.tracks.push_back({0, 0, 100});
  g_env.tracks.push_back({1, 100, 200});
}

int TrackIndex(MediaTrack* tr) {
  auto* t = reinterpret_cast<FakeTrack*>(tr);
  return t->idx;
}

void SetupMockApis() {
  g_env.swell.SetCapture = [](HWND h) -> HWND {
    HWND prev = g_env.captured;
    g_env.captured = h;
    return prev;
  };
  g_env.swell.ReleaseCapture = []() { g_env.captured = nullptr; };
  g_env.swell.GetCapture = []() -> HWND { return g_env.captured; };
  g_env.swell.ClientToScreen = [](HWND, POINT* pt) -> int {
    pt->x += 1000;
    pt->y += 1000;
    return 1;
  };
  g_env.swell.ScreenToClient = [](HWND, POINT* pt) -> int {
    pt->x -= 1000;
    pt->y -= 1000;
    return 1;
  };
  g_env.swell.GetAsyncKeyState = [](int vk) -> short {
    if (vk == FL_VK_MENU && g_env.alt_down) return static_cast<short>(0x8000);
    if (vk == FL_VK_CONTROL && g_env.ctrl_down) return static_cast<short>(0x8000);
    if (vk == FL_VK_SHIFT && g_env.shift_down) return static_cast<short>(0x8000);
    return 0;
  };
  g_env.swell.InvalidateRect = [](HWND, const RECT*, int) -> int {
    g_env.invalidates += 1;
    return 1;
  };
  g_env.swell.GetDC = [](HWND) -> HDC { return reinterpret_cast<HDC>(0x2002); };
  g_env.swell.ReleaseDC = [](HWND, HDC) -> int { return 1; };
  g_env.swell.CreatePen = [](int, int, int) -> HPEN { return reinterpret_cast<HPEN>(0x3003); };
  g_env.swell.SelectObject = [](HDC, void*) -> void* { return reinterpret_cast<void*>(0x3000); };
  g_env.swell.DeleteObject = [](void*) -> int { return 1; };
  g_env.swell.MoveToEx = [](HDC, int, int, POINT*) -> int { return 1; };
  g_env.swell.LineTo = [](HDC, int, int) -> int {
    g_env.paint_line_draws += 1;
    return 1;
  };

  g_env.reaper.GetThingFromPoint = [](int sx, int sy, char* out, int sz) -> MediaTrack* {
    if (sx >= 1000 && sy >= 1000 && sy < 1200) {
      std::snprintf(out, sz, "arrange");
    } else {
      std::snprintf(out, sz, "tcp");
    }
    return nullptr;
  };
  g_env.reaper.GetTrackFromPoint = [](int, int sy, int* info) -> MediaTrack* {
    if (info) *info = 0;
    int cy = sy - 1000;
    for (auto& t : g_env.tracks) {
      if (cy >= t.y0 && cy < t.y1) return reinterpret_cast<MediaTrack*>(&t);
    }
    return nullptr;
  };
  g_env.reaper.GetItemFromPoint = [](int sx, int sy, bool, MediaItem_Take**) -> MediaItem* {
    int cx = sx - 1000;
    int cy = sy - 1000;
    double t = g_env.view_start + static_cast<double>(cx) / g_env.zoom;
    for (auto* it : g_env.items) {
      if (t >= it->pos && t <= it->pos + it->len && cy >= it->y0 && cy <= it->y1) {
        return reinterpret_cast<MediaItem*>(it);
      }
    }
    return nullptr;
  };
  g_env.reaper.GetMediaItemTrack = [](MediaItem* item) -> MediaTrack* {
    auto* it = reinterpret_cast<FakeItem*>(item);
    return reinterpret_cast<MediaTrack*>(&g_env.tracks[it->track_idx]);
  };
  g_env.reaper.DeleteTrackMediaItem = [](MediaTrack*, MediaItem* item) -> bool {
    auto* target = reinterpret_cast<FakeItem*>(item);
    for (auto i = g_env.items.begin(); i != g_env.items.end(); ++i) {
      if (*i == target) {
        g_env.items.erase(i);
        delete target;
        return true;
      }
    }
    return false;
  };
  g_env.reaper.SplitMediaItem = [](MediaItem* item, double split_t) -> MediaItem* {
    auto* left = reinterpret_cast<FakeItem*>(item);
    if (split_t <= left->pos + 1e-6 || split_t >= left->pos + left->len - 1e-6) return nullptr;
    double orig_end = left->pos + left->len;
    left->len = split_t - left->pos;
    auto* right = new FakeItem(*left);
    right->id = ++g_env.item_seq;
    right->pos = split_t;
    right->len = orig_end - split_t;
    g_env.items.push_back(right);
    return reinterpret_cast<MediaItem*>(right);
  };
  g_env.reaper.MoveMediaItemToTrack = [](MediaItem* item, MediaTrack* dest) -> bool {
    auto* it = reinterpret_cast<FakeItem*>(item);
    int ti = TrackIndex(dest);
    it->track_idx = ti;
    it->y0 = g_env.tracks[ti].y0 + 10;
    it->y1 = g_env.tracks[ti].y1 - 10;
    return true;
  };
  g_env.reaper.AddMediaItemToTrack = [](MediaTrack* tr) -> MediaItem* {
    int ti = TrackIndex(tr);
    auto* it = new FakeItem();
    it->id = ++g_env.item_seq;
    it->track_idx = ti;
    it->y0 = g_env.tracks[ti].y0 + 10;
    it->y1 = g_env.tracks[ti].y1 - 10;
    g_env.items.push_back(it);
    return reinterpret_cast<MediaItem*>(it);
  };
  g_env.reaper.SetItemStateChunk = [](MediaItem* item, const char* chunk, bool) -> bool {
    auto* it = reinterpret_cast<FakeItem*>(item);
    it->chunk = chunk ? chunk : "";
    size_t gp = it->chunk.find("GUID ");
    if (gp != std::string::npos) {
      size_t nl = it->chunk.find('\n', gp);
      it->guid = it->chunk.substr(gp + 5, nl - (gp + 5));
    }
    it->len = 2.0;
    return true;
  };
  g_env.reaper.CreateNewMIDIItemInProj = [](MediaTrack* tr, double s, double e, const bool*) -> MediaItem* {
    int ti = TrackIndex(tr);
    auto* it = new FakeItem();
    it->id = ++g_env.item_seq;
    it->track_idx = ti;
    it->pos = s;
    it->len = e - s;
    it->y0 = g_env.tracks[ti].y0 + 10;
    it->y1 = g_env.tracks[ti].y1 - 10;
    it->guid = "{NEW-MIDI-GUID-" + std::to_string(it->id) + "}";
    it->chunk = "<ITEM\nPOSITION 0\nLENGTH 2\nLOOP 0\nSEL 0\nGUID " + it->guid + "\n>";
    g_env.items.push_back(it);
    return reinterpret_cast<MediaItem*>(it);
  };
  g_env.reaper.SelectAllMediaItems = [](ReaProject*, bool sel) {
    if (!sel) {
      for (auto* it : g_env.items) it->selected = false;
    }
  };
  g_env.reaper.SetMediaItemSelected = [](MediaItem* item, bool sel) {
    reinterpret_cast<FakeItem*>(item)->selected = sel;
  };
  g_env.reaper.GetSelectedMediaItem = [](ReaProject*, int idx) -> MediaItem* {
    int found = 0;
    for (auto* it : g_env.items) {
      if (it->selected) {
        if (found == idx) return reinterpret_cast<MediaItem*>(it);
        ++found;
      }
    }
    return nullptr;
  };
  g_env.reaper.CountMediaItems = [](ReaProject*) -> int {
    return static_cast<int>(g_env.items.size());
  };
  g_env.reaper.GetMediaItem = [](ReaProject*, int idx) -> MediaItem* {
    return (idx >= 0 && idx < static_cast<int>(g_env.items.size()))
               ? reinterpret_cast<MediaItem*>(g_env.items[idx])
               : nullptr;
  };
  g_env.reaper.IsMediaItemSelected = [](MediaItem* item) -> bool {
    return reinterpret_cast<FakeItem*>(item)->selected;
  };
  g_env.reaper.GetSetMediaItemInfo_String = [](MediaItem* item, const char* key, char* buf, bool set) -> bool {
    if (!set && std::strcmp(key, "GUID") == 0) {
      std::snprintf(buf, 128, "%s", reinterpret_cast<FakeItem*>(item)->guid.c_str());
      return true;
    }
    return false;
  };
  g_env.reaper.GetItemStateChunk = [](MediaItem* item, char* buf, int sz, bool) -> bool {
    std::snprintf(buf, sz, "%s", reinterpret_cast<FakeItem*>(item)->chunk.c_str());
    return true;
  };
  g_env.reaper.GetExtState = [](const char* sec, const char* key) -> const char* {
    static std::string buf;
    auto it = g_env.ext_state.find(std::string(sec) + "::" + key);
    buf = (it == g_env.ext_state.end()) ? "" : it->second;
    return buf.c_str();
  };
  g_env.reaper.SetExtState = [](const char* sec, const char* key, const char* val, bool) {
    g_env.ext_state[std::string(sec) + "::" + key] = val ? val : "";
  };
  g_env.reaper.genGuid = [](GUID* g) {
    g_env.guid_seq += 1;
    g->Data1 = static_cast<uint32_t>(g_env.guid_seq);
  };
  g_env.reaper.guidToString = [](const GUID* g, char* buf) {
    std::snprintf(buf, 64, "{AAAAAAAA-BBBB-CCCC-DDDD-%012u}", g->Data1);
  };
  g_env.reaper.GetSet_ArrangeView2 = [](ReaProject*, bool, int, int, double* s, double* e) {
    *s = g_env.view_start;
    *e = g_env.view_end;
  };
  g_env.reaper.GetHZoomLevel = []() -> double { return g_env.zoom; };
  g_env.reaper.SnapToGrid = [](ReaProject*, double t) -> double {
    return std::round(t * 2.0) / 2.0;  // 0.5s grid
  };
  g_env.reaper.GetToggleCommandStateEx = [](int, int cmd) -> int {
    if (cmd == 1157) return g_env.snap_on ? 1 : 0;
    return 0;
  };
  g_env.reaper.TimeMap2_timeToQN = [](ReaProject*, double t) -> double { return t * 2.0; };
  g_env.reaper.TimeMap2_QNToTime = [](ReaProject*, double qn) -> double { return qn / 2.0; };
  g_env.reaper.GetMediaItemInfo_Value = [](MediaItem* item, const char* key) -> double {
    auto* it = reinterpret_cast<FakeItem*>(item);
    if (std::strcmp(key, "D_POSITION") == 0) return it->pos;
    if (std::strcmp(key, "D_LENGTH") == 0) return it->len;
    if (std::strcmp(key, "B_MUTE") == 0) return it->muted ? 1.0 : 0.0;
    if (std::strcmp(key, "B_LOOPSRC") == 0) return it->loopsrc ? 1.0 : 0.0;
    return 0.0;
  };
  g_env.reaper.SetMediaItemInfo_Value = [](MediaItem* item, const char* key, double val) -> bool {
    auto* it = reinterpret_cast<FakeItem*>(item);
    if (std::strcmp(key, "D_POSITION") == 0) it->pos = val;
    else if (std::strcmp(key, "D_LENGTH") == 0) it->len = val;
    else if (std::strcmp(key, "B_MUTE") == 0) it->muted = (val != 0.0);
    else if (std::strcmp(key, "B_LOOPSRC") == 0) it->loopsrc = (val != 0.0);
    return true;
  };
  g_env.reaper.UpdateItemInProject = [](MediaItem*) {};
  g_env.reaper.UpdateArrange = []() { g_env.arrange_updates += 1; };
  g_env.reaper.Undo_BeginBlock2 = [](ReaProject*) { g_env.undo_begins += 1; };
  g_env.reaper.Undo_EndBlock2 = [](ReaProject*, const char*, int) { g_env.undo_ends += 1; };
}

FakeItem* AddFakeItem(int id, int tr, double pos, double len, bool selected = false, bool muted = false) {
  auto* it = new FakeItem();
  it->id = id;
  it->track_idx = tr;
  it->pos = pos;
  it->len = len;
  it->y0 = g_env.tracks[tr].y0 + 10;
  it->y1 = g_env.tracks[tr].y1 - 10;
  it->selected = selected;
  it->muted = muted;
  it->guid = "{11111111-1111-1111-1111-00000000000" + std::to_string(id) + "}";
  it->chunk = "<ITEM\nPOSITION 0\nLENGTH 2\nLOOP 1\nSEL 1\nGUID " + it->guid + "\n>";
  g_env.items.push_back(it);
  return it;
}

void TestRmbMenuVsEraseSweep() {
  ResetEnv();
  fl_playlist::FlPlaylistEngine eng(g_env.swell, g_env.reaper);
  eng.Attach(kTrackviewHwnd, OrigWndProc);
  AddFakeItem(1, 0, 0.5, 0.5, true);
  AddFakeItem(2, 0, 2.2, 0.4, false);

  // Stationary RMB (<4px) replays click for context menu
  eng.HandleMessage(kTrackviewHwnd, FL_WM_RBUTTONDOWN, FL_MK_RBUTTON, MakeLParam(80, 40));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_RBUTTON, MakeLParam(82, 41));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_RBUTTONUP, 0, MakeLParam(82, 41));
  assert(g_env.items.size() == 2);
  assert(g_env.orig_msgs.size() == 2);
  assert(g_env.undo_begins == 0);

  // RMB-drag >=4px across both items deletes both in 1 undo block
  g_env.orig_msgs.clear();
  eng.HandleMessage(kTrackviewHwnd, FL_WM_RBUTTONDOWN, FL_MK_RBUTTON, MakeLParam(60, 50));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_RBUTTON, MakeLParam(68, 50));
  assert(g_env.items.size() == 1);
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_RBUTTON, MakeLParam(280, 50));
  assert(g_env.items.empty());
  eng.HandleMessage(kTrackviewHwnd, FL_WM_RBUTTONUP, 0, MakeLParam(280, 50));
  assert(g_env.orig_msgs.empty());
  assert(g_env.undo_begins == 1 && g_env.undo_ends == 1);
}

void TestPenStampAndMoveAcrossTracks() {
  ResetEnv();
  fl_playlist::FlPlaylistEngine eng(g_env.swell, g_env.reaper);
  eng.Attach(kTrackviewHwnd, OrigWndProc);
  g_env.ext_state["FL_Workflow::active_tool"] = "draw";
  FakeItem* src = AddFakeItem(1, 0, 0.0, 2.0, true);
  eng.CacheItemChunk(reinterpret_cast<MediaItem*>(src));
  // Delete source so Pen must restore from cached chunk!
  g_env.reaper.DeleteTrackMediaItem(nullptr, reinterpret_cast<MediaItem*>(src));
  assert(g_env.items.empty());

  // Click empty space at x=255 (t=2.55 -> snapped 2.5s), drag across to x=410 on track 2
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON, MakeLParam(255, 40));
  assert(g_env.items.size() == 1);
  assert(std::abs(g_env.items[0]->pos - 2.5) < 1e-6);
  assert(std::abs(g_env.items[0]->len - 2.0) < 1e-6);  // Intact full length, never stretched sliver!

  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_LBUTTON, MakeLParam(410, 140));
  assert(g_env.items.size() == 1);
  assert(g_env.items[0]->track_idx == 1);
  assert(std::abs(g_env.items[0]->pos - 4.0) < 1e-6);
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONUP, 0, MakeLParam(410, 140));
  assert(g_env.undo_begins == 1 && g_env.undo_ends == 1);
}

void TestPaintBrushTiling() {
  ResetEnv();
  fl_playlist::FlPlaylistEngine eng(g_env.swell, g_env.reaper);
  eng.Attach(kTrackviewHwnd, OrigWndProc);
  g_env.ext_state["FL_Workflow::active_tool"] = "paint";
  AddFakeItem(1, 0, 0.0, 2.0, true);  // 2.0s source clip selected

  // Click empty space just after clip 1 at x=210 (t=2.1 -> snapped 2.0s), drag right to x=720 -> places at 2.0, 4.0, 6.0!
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON, MakeLParam(210, 40));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_LBUTTON, MakeLParam(720, 40));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONUP, 0, MakeLParam(720, 40));

  assert(g_env.items.size() == 4);  // 1 original + 3 tiled copies
  assert(std::abs(g_env.items[1]->pos - 2.0) < 1e-6);
  assert(std::abs(g_env.items[2]->pos - 4.0) < 1e-6);
  assert(std::abs(g_env.items[3]->pos - 6.0) < 1e-6);
  assert(g_env.items[1]->guid != g_env.items[2]->guid);
  assert(g_env.items[2]->guid != g_env.items[3]->guid);
  assert(g_env.undo_begins == 1 && g_env.undo_ends == 1);
}

void TestSliceLineAndShiftVertical() {
  ResetEnv();
  fl_playlist::FlPlaylistEngine eng(g_env.swell, g_env.reaper);
  eng.Attach(kTrackviewHwnd, OrigWndProc);
  g_env.ext_state["FL_Workflow::active_tool"] = "slice";
  AddFakeItem(1, 0, 1.0, 4.0);
  AddFakeItem(2, 1, 1.0, 4.0);

  // Drag slice line with Shift held (locks vertical to start.x=252 -> snapped 2.5s) across both tracks!
  g_env.shift_down = true;
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON | FL_MK_SHIFT, MakeLParam(252, 20));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_LBUTTON | FL_MK_SHIFT, MakeLParam(400, 180));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_PAINT, 0, 0);
  assert(g_env.paint_line_draws == 1);
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONUP, FL_MK_SHIFT, MakeLParam(400, 180));

  assert(g_env.items.size() == 4);
  assert(std::abs(g_env.items[0]->len - 1.5) < 1e-6);
  assert(std::abs(g_env.items[1]->len - 1.5) < 1e-6);
  assert(std::abs(g_env.items[2]->pos - 2.5) < 1e-6);
  assert(std::abs(g_env.items[3]->pos - 2.5) < 1e-6);
  assert(g_env.undo_begins == 1 && g_env.undo_ends == 1);
}

void TestDeleteAndMuteSweeps() {
  ResetEnv();
  fl_playlist::FlPlaylistEngine eng(g_env.swell, g_env.reaper);
  eng.Attach(kTrackviewHwnd, OrigWndProc);

  // Mute sweep: clip 1 unmuted -> clip 2 already muted -> clip 3 unmuted => ALL set to muted=true!
  g_env.ext_state["FL_Workflow::active_tool"] = "mute";
  FakeItem* m1 = AddFakeItem(1, 0, 0.5, 1.0, false, false);
  FakeItem* m2 = AddFakeItem(2, 0, 2.0, 1.0, false, true);
  FakeItem* m3 = AddFakeItem(3, 0, 3.5, 1.0, false, false);

  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON, MakeLParam(100, 50));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_LBUTTON, MakeLParam(400, 50));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONUP, 0, MakeLParam(400, 50));
  assert(m1->muted && m2->muted && m3->muted);
  assert(g_env.undo_begins == 1 && g_env.undo_ends == 1);

  // Delete sweep: start on empty space (x=10) and drag across all 3 clips -> all deleted in 1 undo!
  g_env.undo_begins = 0;
  g_env.undo_ends = 0;
  g_env.ext_state["FL_Workflow::active_tool"] = "delete";
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON, MakeLParam(10, 50));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_MOUSEMOVE, FL_MK_LBUTTON, MakeLParam(460, 50));
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONUP, 0, MakeLParam(460, 50));
  assert(g_env.items.empty());
  assert(g_env.undo_begins == 1 && g_env.undo_ends == 1);
}

void TestExistingItemAndCtrlPassThrough() {
  ResetEnv();
  fl_playlist::FlPlaylistEngine eng(g_env.swell, g_env.reaper);
  eng.Attach(kTrackviewHwnd, OrigWndProc);
  g_env.ext_state["FL_Workflow::active_tool"] = "draw";
  FakeItem* it = AddFakeItem(1, 0, 1.0, 2.0, false);

  // Clicking on item edge/body in draw passes straight through to REAPER (for Move / Resize)
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON, MakeLParam(298, 50));
  assert(g_env.orig_msgs.size() == 1);
  assert(eng.IsPointOnItemEdge(reinterpret_cast<MediaItem*>(it), 1298));

  // Ctrl+Left-drag on empty space passes through for Marquee Select
  g_env.orig_msgs.clear();
  g_env.ctrl_down = true;
  eng.HandleMessage(kTrackviewHwnd, FL_WM_LBUTTONDOWN, FL_MK_LBUTTON | FL_MK_CONTROL, MakeLParam(500, 50));
  assert(g_env.orig_msgs.size() == 1);
  assert(g_env.items.size() == 1);
}

}  // namespace

int main() {
  SetupMockApis();
  TestRmbMenuVsEraseSweep();
  TestPenStampAndMoveAcrossTracks();
  TestPaintBrushTiling();
  TestSliceLineAndShiftVertical();
  TestDeleteAndMuteSweeps();
  TestExistingItemAndCtrlPassThrough();
  std::printf("ALL FL_PLAYLIST C++ TESTS PASSED\n");
  return 0;
}
