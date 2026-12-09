#ifndef FL_PLAYLIST_ENGINE_H
#define FL_PLAYLIST_ENGINE_H

#include "reaper_fl_sdk.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fl_playlist {

constexpr const char* kExtSection = "FL_Workflow";
constexpr const char* kExtToolKey = "active_tool";
constexpr const char* kExtClipGuidKey = "last_clip_guid";
constexpr const char* kExtClipChunkKey = "last_clip_chunk";
constexpr int kDragThresholdPx = 4;
constexpr int kSweepStepPx = 4;
constexpr int kSliceStepPx = 2;

enum class RmbState {
  Idle,
  Pending,
  EraseSweep,
};

enum class LmbMode {
  None,
  DrawMove,
  PaintBrush,
  Slice,
  DeleteSweep,
  MuteSweep,
};

struct ReplayGuard {
  bool& flag;
  explicit ReplayGuard(bool& f) : flag(f) { flag = true; }
  ~ReplayGuard() { flag = false; }
};

class FlPlaylistEngine {
 public:
  FlPlaylistEngine(const SwellApi& swell, const ReaperApi& reaper)
      : swell_(swell), reaper_(reaper) {}

  void Attach(HWND hwnd, WNDPROC orig) {
    trackview_hwnd_ = hwnd;
    orig_wndproc_ = orig;
  }

  void Detach() {
    FinishRmbErase();
    FinishLmbAction(false);
    if (trackview_hwnd_ && orig_wndproc_ && swell_.SetWindowLong) {
      swell_.SetWindowLong(trackview_hwnd_, FL_GWL_WNDPROC,
                           reinterpret_cast<intptr_t>(orig_wndproc_));
    }
    trackview_hwnd_ = nullptr;
    orig_wndproc_ = nullptr;
  }

  HWND trackview_hwnd() const { return trackview_hwnd_; }
  WNDPROC orig_wndproc() const { return orig_wndproc_; }
  RmbState rmb_state() const { return rmb_state_; }
  LmbMode lmb_mode() const { return lmb_mode_; }

  void SetCursors(HCURSOR del_cur, HCURSOR brush_cur) {
    del_cursor_ = del_cur;
    brush_cursor_ = brush_cur;
  }

  std::string ActiveTool() const {
    const char* raw = reaper_.GetExtState(kExtSection, kExtToolKey);
    if (!raw || raw[0] == '\0') return "draw";
    return std::string(raw);
  }

  std::string NewGuidStr() const {
    GUID g{};
    char buf[64] = {};
    reaper_.genGuid(&g);
    reaper_.guidToString(&g, buf);
    return std::string(buf);
  }

  std::string CloneChunkIndependent(const std::string& chunk, bool sanitize_for_cache) const {
    std::string out;
    out.reserve(chunk.size() + 64);
    size_t pos = 0;
    while (pos < chunk.size()) {
      size_t nl = chunk.find('\n', pos);
      std::string line = (nl == std::string::npos) ? chunk.substr(pos) : chunk.substr(pos, nl - pos);
      bool has_cr = (!line.empty() && line.back() == '\r');
      if (has_cr) line.pop_back();

      size_t lead = 0;
      while (lead < line.size() && (line[lead] == ' ' || line[lead] == '\t')) ++lead;
      std::string trimmed = line.substr(lead);

      auto starts_with_key = [&](const char* key) -> bool {
        size_t klen = std::strlen(key);
        return trimmed.size() > klen &&
               trimmed.compare(0, klen, key) == 0 &&
               (trimmed[klen] == ' ' || trimmed[klen] == '\t');
      };

      if (sanitize_for_cache && starts_with_key("SEL")) {
        line = line.substr(0, lead) + "SEL 0";
      } else if (sanitize_for_cache && starts_with_key("LOOP")) {
        line = line.substr(0, lead) + "LOOP 0";
      } else if (starts_with_key("GUID") || starts_with_key("IGUID") || starts_with_key("POOLEDEVTS")) {
        size_t brace = line.find('{', lead);
        if (brace != std::string::npos) {
          size_t close_brace = line.find('}', brace);
          if (close_brace != std::string::npos) {
            line = line.substr(0, brace) + NewGuidStr() + line.substr(close_brace + 1);
          }
        }
      }

      out += line;
      if (has_cr) out += '\r';
      if (nl != std::string::npos) out += '\n';
      pos = (nl == std::string::npos) ? chunk.size() : nl + 1;
    }
    return out;
  }

  bool ReadItemChunk(MediaItem* item, std::string& out_chunk) const {
    if (!item) return false;
    int cap = 65536;
    for (int attempt = 0; attempt < 4; ++attempt) {
      std::vector<char> buf(static_cast<size_t>(cap), '\0');
      if (!reaper_.GetItemStateChunk(item, buf.data(), cap, false)) return false;
      size_t len = std::strlen(buf.data());
      if (len + 16 < static_cast<size_t>(cap)) {
        out_chunk.assign(buf.data(), len);
        return !out_chunk.empty();
      }
      cap *= 4;
    }
    return false;
  }

  void CacheItemChunk(MediaItem* item) const {
    if (!item) return;
    char guid_buf[128] = {};
    if (reaper_.GetSetMediaItemInfo_String(item, "GUID", guid_buf, false) && guid_buf[0] != '\0') {
      reaper_.SetExtState(kExtSection, kExtClipGuidKey, guid_buf, false);
    }
    std::string chunk;
    if (ReadItemChunk(item, chunk)) {
      reaper_.SetExtState(kExtSection, kExtClipChunkKey,
                          CloneChunkIndependent(chunk, true).c_str(), false);
    }
  }

  bool IsArrangeClipPoint(int sx, int sy, MediaTrack** out_track = nullptr) const {
    char thing[128] = {};
    reaper_.GetThingFromPoint(sx, sy, thing, sizeof(thing));
    if (std::strcmp(thing, "arrange") != 0) return false;

    int tr_info = 0;
    MediaTrack* tr = reaper_.GetTrackFromPoint(sx, sy, &tr_info);
    if (out_track) *out_track = tr;
    if (tr && (tr_info & 1) != 0) return false;
    return true;
  }

  bool IsPointOnItemEdge(MediaItem* item, int sx) const {
    if (!item || !trackview_hwnd_) return false;
    double start_t = 0.0;
    double end_t = 0.0;
    reaper_.GetSet_ArrangeView2(nullptr, false, 0, 0, &start_t, &end_t);
    double zoom = reaper_.GetHZoomLevel();
    if (zoom <= 0.0) return false;

    POINT pt{sx, 0};
    swell_.ScreenToClient(trackview_hwnd_, &pt);

    double item_pos = reaper_.GetMediaItemInfo_Value(item, "D_POSITION");
    double item_len = reaper_.GetMediaItemInfo_Value(item, "D_LENGTH");
    double left_px = (item_pos - start_t) * zoom;
    double right_px = (item_pos + item_len - start_t) * zoom;
    double width_px = std::max(0.0, right_px - left_px);
    double edge_thresh = std::min(7.0, width_px * 0.25);

    return (std::abs(pt.x - left_px) <= edge_thresh) ||
           (std::abs(pt.x - right_px) <= edge_thresh);
  }

  LRESULT HandleMessage(HWND hwnd, unsigned int msg, WPARAM wParam, LPARAM lParam) {
    if (msg == FL_WM_DESTROY) {
      FinishRmbErase();
      FinishLmbAction(false);
      WNDPROC orig = orig_wndproc_;
      if (orig && swell_.SetWindowLong) {
        swell_.SetWindowLong(hwnd, FL_GWL_WNDPROC, reinterpret_cast<intptr_t>(orig));
      }
      trackview_hwnd_ = nullptr;
      orig_wndproc_ = nullptr;
      return orig ? orig(hwnd, msg, wParam, lParam) : 0;
    }

    if (replaying_msg_) {
      return CallOrig(hwnd, msg, wParam, lParam);
    }

    if (msg == FL_WM_SETCURSOR) {
      if ((rmb_state_ == RmbState::EraseSweep || lmb_mode_ == LmbMode::DeleteSweep) &&
          del_cursor_ && swell_.SWELL_SetCursor) {
        swell_.SWELL_SetCursor(del_cursor_);
        return 1;
      }
      if (lmb_mode_ == LmbMode::PaintBrush && brush_cursor_ && swell_.SWELL_SetCursor) {
        swell_.SWELL_SetCursor(brush_cursor_);
        return 1;
      }
      if (rmb_state_ == RmbState::Idle && lmb_mode_ == LmbMode::None &&
          ActiveTool() == "delete" && del_cursor_ && swell_.SWELL_SetCursor &&
          reaper_.GetMousePosition) {
        int mx = 0, my = 0;
        reaper_.GetMousePosition(&mx, &my);
        if (IsArrangeClipPoint(mx, my)) {
          swell_.SWELL_SetCursor(del_cursor_);
          return 1;
        }
      }
    }

    if (msg == FL_WM_PAINT && lmb_mode_ == LmbMode::Slice) {
      LRESULT res = CallOrig(hwnd, msg, wParam, lParam);
      DrawSlicePreviewLine(hwnd);
      return res;
    }

    // --- Right Mouse Button handling (consistent across all tools) ---
    if (msg == FL_WM_RBUTTONDOWN && rmb_state_ == RmbState::Idle && lmb_mode_ == LmbMode::None) {
      int cx = GetXLParam(lParam);
      int cy = GetYLParam(lParam);
      POINT sp = ClientToScreenPt(hwnd, cx, cy);
      if (!HasAnyModifier(wParam) && IsArrangeClipPoint(sp.x, sp.y)) {
        rmb_state_ = RmbState::Pending;
        rmb_start_client_ = {cx, cy};
        rmb_last_client_ = {cx, cy};
        rmb_down_wparam_ = wParam;
        rmb_down_lparam_ = lParam;
        rmb_undo_open_ = false;
        swell_.SetCapture(hwnd);
        return 0;
      }
    }

    if (msg == FL_WM_MOUSEMOVE && rmb_state_ == RmbState::Pending) {
      int cx = GetXLParam(lParam);
      int cy = GetYLParam(lParam);
      int dx = cx - rmb_start_client_.x;
      int dy = cy - rmb_start_client_.y;
      if (std::abs(dx) >= kDragThresholdPx || std::abs(dy) >= kDragThresholdPx) {
        rmb_state_ = RmbState::EraseSweep;
        if (del_cursor_ && swell_.SWELL_SetCursor) {
          swell_.SWELL_SetCursor(del_cursor_);
        }
        SweepEraseSegment(hwnd, rmb_start_client_, POINT{cx, cy}, rmb_undo_open_);
        rmb_last_client_ = {cx, cy};
      }
      return 0;
    }

    if (msg == FL_WM_MOUSEMOVE && rmb_state_ == RmbState::EraseSweep) {
      int cx = GetXLParam(lParam);
      int cy = GetYLParam(lParam);
      SweepEraseSegment(hwnd, rmb_last_client_, POINT{cx, cy}, rmb_undo_open_);
      rmb_last_client_ = {cx, cy};
      return 0;
    }

    if (msg == FL_WM_RBUTTONUP && rmb_state_ == RmbState::Pending) {
      WPARAM down_wp = rmb_down_wparam_;
      LPARAM down_lp = rmb_down_lparam_;
      rmb_state_ = RmbState::Idle;
      if (swell_.GetCapture() == hwnd) {
        swell_.ReleaseCapture();
      }
      if (orig_wndproc_) {
        ReplayGuard guard(replaying_msg_);
        orig_wndproc_(hwnd, FL_WM_RBUTTONDOWN, down_wp | FL_MK_RBUTTON, down_lp);
        return orig_wndproc_(hwnd, FL_WM_RBUTTONUP, wParam & ~FL_MK_RBUTTON, lParam);
      }
      return 0;
    }

    if (msg == FL_WM_RBUTTONUP && rmb_state_ == RmbState::EraseSweep) {
      int cx = GetXLParam(lParam);
      int cy = GetYLParam(lParam);
      SweepEraseSegment(hwnd, rmb_last_client_, POINT{cx, cy}, rmb_undo_open_);
      FinishRmbErase();
      return 0;
    }

    // --- Left Mouse Button tool handling ---
    if (msg == FL_WM_LBUTTONDOWN && rmb_state_ == RmbState::Idle && lmb_mode_ == LmbMode::None) {
      if (HandleLmbDown(hwnd, wParam, lParam)) {
        return 0;
      }
    }

    if (msg == FL_WM_MOUSEMOVE && lmb_mode_ != LmbMode::None) {
      HandleLmbMove(hwnd, wParam, lParam);
      return 0;
    }

    if (msg == FL_WM_LBUTTONUP && lmb_mode_ != LmbMode::None) {
      HandleLmbUp(hwnd, wParam, lParam);
      return 0;
    }

    if (msg == FL_WM_CAPTURECHANGED) {
      if (rmb_state_ != RmbState::Idle) {
        FinishRmbErase();
      }
      if (lmb_mode_ != LmbMode::None) {
        FinishLmbAction(false);
      }
    }

    return CallOrig(hwnd, msg, wParam, lParam);
  }

 private:
  LRESULT CallOrig(HWND hwnd, unsigned int msg, WPARAM wParam, LPARAM lParam) const {
    return orig_wndproc_ ? orig_wndproc_(hwnd, msg, wParam, lParam) : 0;
  }

  bool IsKeyDown(int vk) const {
    return swell_.GetAsyncKeyState && (swell_.GetAsyncKeyState(vk) & 0x8000) != 0;
  }

  bool IsCtrlDown(WPARAM wp) const {
    return (wp & FL_MK_CONTROL) != 0 || IsKeyDown(FL_VK_CONTROL);
  }

  bool IsShiftDown(WPARAM wp) const {
    return (wp & FL_MK_SHIFT) != 0 || IsKeyDown(FL_VK_SHIFT);
  }

  bool IsAltDown() const {
    return IsKeyDown(FL_VK_MENU);
  }

  bool HasAnyModifier(WPARAM wp) const {
    return IsShiftDown(wp) || IsCtrlDown(wp) || IsAltDown();
  }

  POINT ClientToScreenPt(HWND hwnd, int cx, int cy) const {
    POINT pt{cx, cy};
    swell_.ClientToScreen(hwnd, &pt);
    return pt;
  }

  double ClientXToTime(int cx, bool allow_snap) const {
    double start_t = 0.0;
    double end_t = 0.0;
    reaper_.GetSet_ArrangeView2(nullptr, false, 0, 0, &start_t, &end_t);
    double zoom = reaper_.GetHZoomLevel();
    if (zoom <= 0.0) return std::max(0.0, start_t);
    double raw_t = std::max(0.0, start_t + static_cast<double>(cx) / zoom);
    if (allow_snap && reaper_.GetToggleCommandStateEx(0, 1157) == 1) {
      return std::max(0.0, reaper_.SnapToGrid(nullptr, raw_t));
    }
    return raw_t;
  }

  MediaItem* FindItemByGuid(const char* guid) const {
    if (!guid || guid[0] == '\0') return nullptr;
    int count = reaper_.CountMediaItems(nullptr);
    char buf[128] = {};
    for (int i = 0; i < count; ++i) {
      MediaItem* it = reaper_.GetMediaItem(nullptr, i);
      if (it && reaper_.GetSetMediaItemInfo_String(it, "GUID", buf, false) &&
          std::strcmp(buf, guid) == 0) {
        return it;
      }
    }
    return nullptr;
  }

  std::string ResolveSourceChunk() const {
    MediaItem* src = reaper_.GetSelectedMediaItem(nullptr, 0);
    if (!src) {
      src = FindItemByGuid(reaper_.GetExtState(kExtSection, kExtClipGuidKey));
    }
    if (src) {
      std::string chunk;
      if (ReadItemChunk(src, chunk)) {
        CacheItemChunk(src);
        return chunk;
      }
    }
    const char* cached = reaper_.GetExtState(kExtSection, kExtClipChunkKey);
    return cached ? std::string(cached) : std::string();
  }

  MediaItem* PlaceIndependentClip(MediaTrack* tr, double pos, const std::string& source_chunk,
                                  bool select_new) const {
    if (!tr) return nullptr;
    pos = std::max(0.0, pos);
    MediaItem* item = nullptr;
    if (!source_chunk.empty()) {
      item = reaper_.AddMediaItemToTrack(tr);
      if (item) {
        reaper_.SetItemStateChunk(item, CloneChunkIndependent(source_chunk, false).c_str(), false);
        reaper_.SetMediaItemInfo_Value(item, "D_POSITION", pos);
        reaper_.SetMediaItemInfo_Value(item, "B_LOOPSRC", 0.0);
        reaper_.UpdateItemInProject(item);
      }
    } else {
      double start_qn = reaper_.TimeMap2_timeToQN(nullptr, pos);
      double end_pos = reaper_.TimeMap2_QNToTime(nullptr, start_qn + 4.0);
      item = reaper_.CreateNewMIDIItemInProj(tr, pos, end_pos, nullptr);
      if (item) {
        reaper_.SetMediaItemInfo_Value(item, "B_LOOPSRC", 0.0);
        reaper_.UpdateItemInProject(item);
      }
    }
    if (item && select_new) {
      reaper_.SelectAllMediaItems(nullptr, false);
      reaper_.SetMediaItemSelected(item, true);
      CacheItemChunk(item);
    }
    return item;
  }

  bool DeleteItemAtScreenPoint(int sx, int sy, bool& undo_open) const {
    if (!IsArrangeClipPoint(sx, sy)) return false;
    MediaItem* item = reaper_.GetItemFromPoint(sx, sy, false, nullptr);
    if (!item) return false;
    MediaTrack* tr = reaper_.GetMediaItemTrack(item);
    if (!tr) return false;

    const char* cached = reaper_.GetExtState(kExtSection, kExtClipChunkKey);
    if (reaper_.IsMediaItemSelected(item) || !cached || cached[0] == '\0') {
      CacheItemChunk(item);
    }

    if (!undo_open) {
      reaper_.Undo_BeginBlock2(nullptr);
      undo_open = true;
    }
    return reaper_.DeleteTrackMediaItem(tr, item);
  }

  bool SweepEraseSegment(HWND hwnd, POINT c0, POINT c1, bool& undo_open) const {
    double dx = static_cast<double>(c1.x - c0.x);
    double dy = static_cast<double>(c1.y - c0.y);
    double dist = std::hypot(dx, dy);
    int steps = std::max(1, static_cast<int>(std::ceil(dist / kSweepStepPx)));

    bool deleted_any = false;
    for (int i = 0; i <= steps; ++i) {
      double t = static_cast<double>(i) / static_cast<double>(steps);
      int cx = static_cast<int>(std::lround(c0.x + dx * t));
      int cy = static_cast<int>(std::lround(c0.y + dy * t));
      POINT sp = ClientToScreenPt(hwnd, cx, cy);
      if (DeleteItemAtScreenPoint(sp.x, sp.y, undo_open)) {
        deleted_any = true;
      }
    }
    if (deleted_any) {
      reaper_.UpdateArrange();
    }
    return deleted_any;
  }

  bool SweepMuteSegment(HWND hwnd, POINT c0, POINT c1) {
    double dx = static_cast<double>(c1.x - c0.x);
    double dy = static_cast<double>(c1.y - c0.y);
    double dist = std::hypot(dx, dy);
    int steps = std::max(1, static_cast<int>(std::ceil(dist / kSweepStepPx)));

    bool changed = false;
    for (int i = 0; i <= steps; ++i) {
      double t = static_cast<double>(i) / static_cast<double>(steps);
      int cx = static_cast<int>(std::lround(c0.x + dx * t));
      int cy = static_cast<int>(std::lround(c0.y + dy * t));
      POINT sp = ClientToScreenPt(hwnd, cx, cy);
      if (!IsArrangeClipPoint(sp.x, sp.y)) continue;

      MediaItem* item = reaper_.GetItemFromPoint(sp.x, sp.y, false, nullptr);
      if (!item || mute_visited_.count(item) > 0) continue;
      mute_visited_.insert(item);

      int cur_mute = static_cast<int>(reaper_.GetMediaItemInfo_Value(item, "B_MUTE") != 0.0 ? 1 : 0);
      if (mute_target_ == -1) {
        mute_target_ = (cur_mute == 0) ? 1 : 0;
      }
      if (cur_mute != mute_target_) {
        if (!lmb_undo_open_) {
          reaper_.Undo_BeginBlock2(nullptr);
          lmb_undo_open_ = true;
        }
        reaper_.SetMediaItemInfo_Value(item, "B_MUTE", static_cast<double>(mute_target_));
        reaper_.UpdateItemInProject(item);
        changed = true;
      }
    }
    if (changed) {
      reaper_.UpdateArrange();
    }
    return changed;
  }

  void PaintBrushSegment(HWND hwnd, POINT c0, POINT c1) {
    double dx = static_cast<double>(c1.x - c0.x);
    double dy = static_cast<double>(c1.y - c0.y);
    double dist = std::hypot(dx, dy);
    int steps = std::max(1, static_cast<int>(std::ceil(dist / kSweepStepPx)));

    bool placed_any = false;
    for (int i = 0; i <= steps; ++i) {
      double t = static_cast<double>(i) / static_cast<double>(steps);
      int cx = static_cast<int>(std::lround(c0.x + dx * t));
      int cy = static_cast<int>(std::lround(c0.y + dy * t));
      POINT sp = ClientToScreenPt(hwnd, cx, cy);

      MediaTrack* tr = nullptr;
      if (!IsArrangeClipPoint(sp.x, sp.y, &tr) || !tr) continue;

      double raw_t = ClientXToTime(cx, false);
      int slot = static_cast<int>(std::floor((raw_t - paint_anchor_pos_) / paint_step_len_ + 1e-6));
      double slot_pos = paint_anchor_pos_ + static_cast<double>(slot) * paint_step_len_;
      if (slot_pos < -1e-6) continue;
      if (slot_pos < 0.0) slot_pos = 0.0;

      std::pair<MediaTrack*, int> key{tr, slot};
      if (paint_placed_slots_.count(key) > 0) continue;
      paint_placed_slots_.insert(key);

      MediaItem* placed = PlaceIndependentClip(tr, slot_pos, paint_chunk_, true);
      if (placed) {
        if (paint_chunk_.empty()) {
          ReadItemChunk(placed, paint_chunk_);
        }
        placed_any = true;
      }
    }
    if (placed_any) {
      reaper_.UpdateArrange();
    }
  }

  void DrawSlicePreviewLine(HWND hwnd) const {
    int dx = slice_end_.x - slice_start_.x;
    int dy = slice_end_.y - slice_start_.y;
    if (std::abs(dx) < kDragThresholdPx && std::abs(dy) < kDragThresholdPx) return;
    if (!swell_.GetDC || !swell_.ReleaseDC || !swell_.CreatePen || !swell_.SelectObject ||
        !swell_.DeleteObject || !swell_.MoveToEx || !swell_.LineTo) {
      return;
    }
    HDC hdc = swell_.GetDC(hwnd);
    if (!hdc) return;
    HPEN pen = swell_.CreatePen(FL_PS_SOLID, 2, 0x0000A5FF);
    void* old_pen = swell_.SelectObject(hdc, pen);
    swell_.MoveToEx(hdc, slice_start_.x, slice_start_.y, nullptr);
    swell_.LineTo(hdc, slice_end_.x, slice_end_.y);
    swell_.SelectObject(hdc, old_pen);
    swell_.DeleteObject(pen);
    swell_.ReleaseDC(hwnd, hdc);
  }

  void ExecuteSlice(HWND hwnd, bool ignore_snap) {
    struct SliceTarget {
      MediaItem* item;
      int min_cx;
      int max_cx;
    };

    int dx = slice_end_.x - slice_start_.x;
    int dy = slice_end_.y - slice_start_.y;
    bool is_click = (std::abs(dx) < kDragThresholdPx && std::abs(dy) < kDragThresholdPx);

    std::vector<SliceTarget> targets;
    if (is_click) {
      POINT sp = ClientToScreenPt(hwnd, slice_start_.x, slice_start_.y);
      if (IsArrangeClipPoint(sp.x, sp.y)) {
        MediaItem* item = reaper_.GetItemFromPoint(sp.x, sp.y, false, nullptr);
        if (item) {
          targets.push_back({item, slice_start_.x, slice_start_.x});
        }
      }
    } else {
      double dist = std::hypot(static_cast<double>(dx), static_cast<double>(dy));
      int steps = std::max(1, static_cast<int>(std::ceil(dist / kSliceStepPx)));
      for (int i = 0; i <= steps; ++i) {
        double frac = static_cast<double>(i) / static_cast<double>(steps);
        int cx = static_cast<int>(std::lround(slice_start_.x + dx * frac));
        int cy = static_cast<int>(std::lround(slice_start_.y + dy * frac));
        POINT sp = ClientToScreenPt(hwnd, cx, cy);
        if (!IsArrangeClipPoint(sp.x, sp.y)) continue;

        MediaItem* item = reaper_.GetItemFromPoint(sp.x, sp.y, false, nullptr);
        if (!item) continue;

        bool found = false;
        for (auto& tgt : targets) {
          if (tgt.item == item) {
            tgt.min_cx = std::min(tgt.min_cx, cx);
            tgt.max_cx = std::max(tgt.max_cx, cx);
            found = true;
            break;
          }
        }
        if (!found) {
          targets.push_back({item, cx, cx});
        }
      }
    }

    bool undo_open = false;
    bool split_any = false;
    for (const auto& tgt : targets) {
      int mid_cx = (tgt.min_cx + tgt.max_cx) / 2;
      double split_t = ClientXToTime(mid_cx, !ignore_snap);
      double item_pos = reaper_.GetMediaItemInfo_Value(tgt.item, "D_POSITION");
      double item_len = reaper_.GetMediaItemInfo_Value(tgt.item, "D_LENGTH");
      if (split_t > item_pos + 1e-6 && split_t < item_pos + item_len - 1e-6) {
        if (!undo_open) {
          reaper_.Undo_BeginBlock2(nullptr);
          undo_open = true;
        }
        if (reaper_.SplitMediaItem(tgt.item, split_t)) {
          split_any = true;
        }
      }
    }

    if (split_any) {
      reaper_.UpdateArrange();
    }
    if (undo_open) {
      reaper_.Undo_EndBlock2(nullptr, "FL: Slice clips", -1);
    }
  }

  bool HandleLmbDown(HWND hwnd, WPARAM wp, LPARAM lp) {
    if (IsCtrlDown(wp)) return false;

    int cx = GetXLParam(lp);
    int cy = GetYLParam(lp);
    POINT sp = ClientToScreenPt(hwnd, cx, cy);
    MediaTrack* tr = nullptr;
    if (!IsArrangeClipPoint(sp.x, sp.y, &tr)) return false;

    std::string tool = ActiveTool();
    MediaItem* hit_item = reaper_.GetItemFromPoint(sp.x, sp.y, false, nullptr);

    if (tool == "draw" || tool == "paint") {
      if (hit_item) {
        CacheItemChunk(hit_item);
        return false;  // Let REAPER move/copy/resize existing clip
      }
      if (!tr || IsShiftDown(wp)) return false;

      double pos = ClientXToTime(cx, !IsAltDown());
      std::string src_chunk = ResolveSourceChunk();

      if (tool == "draw") {
        reaper_.Undo_BeginBlock2(nullptr);
        lmb_undo_open_ = true;
        draw_item_ = PlaceIndependentClip(tr, pos, src_chunk, true);
        if (!draw_item_) {
          reaper_.Undo_EndBlock2(nullptr, "FL: Draw clip", -1);
          lmb_undo_open_ = false;
          return false;
        }
        draw_track_ = tr;
        draw_grab_offset_t_ = ClientXToTime(cx, false) - pos;
        lmb_mode_ = LmbMode::DrawMove;
        reaper_.UpdateArrange();
        swell_.SetCapture(hwnd);
        return true;
      }

      // Paint (Brush)
      reaper_.Undo_BeginBlock2(nullptr);
      lmb_undo_open_ = true;
      paint_chunk_ = src_chunk;
      paint_anchor_pos_ = pos;
      paint_placed_slots_.clear();
      MediaItem* first = PlaceIndependentClip(tr, pos, paint_chunk_, true);
      if (!first) {
        reaper_.Undo_EndBlock2(nullptr, "FL: Paint clips", -1);
        lmb_undo_open_ = false;
        return false;
      }
      if (paint_chunk_.empty()) {
        ReadItemChunk(first, paint_chunk_);
      }
      paint_step_len_ = std::max(0.05, reaper_.GetMediaItemInfo_Value(first, "D_LENGTH"));
      paint_placed_slots_.insert({tr, 0});
      paint_last_client_ = {cx, cy};
      lmb_mode_ = LmbMode::PaintBrush;
      reaper_.UpdateArrange();
      swell_.SetCapture(hwnd);
      return true;
    }

    if (tool == "slice") {
      lmb_mode_ = LmbMode::Slice;
      slice_start_ = {cx, cy};
      slice_end_ = {cx, cy};
      if (IsShiftDown(wp)) {
        slice_end_.x = slice_start_.x;
      }
      swell_.SetCapture(hwnd);
      return true;
    }

    if (tool == "delete") {
      lmb_mode_ = LmbMode::DeleteSweep;
      lmb_last_client_ = {cx, cy};
      lmb_undo_open_ = false;
      SweepEraseSegment(hwnd, lmb_last_client_, lmb_last_client_, lmb_undo_open_);
      swell_.SetCapture(hwnd);
      return true;
    }

    if (tool == "mute") {
      lmb_mode_ = LmbMode::MuteSweep;
      lmb_last_client_ = {cx, cy};
      lmb_undo_open_ = false;
      mute_target_ = -1;
      mute_visited_.clear();
      SweepMuteSegment(hwnd, lmb_last_client_, lmb_last_client_);
      swell_.SetCapture(hwnd);
      return true;
    }

    // In slip, select, zoom: cache item if clicked and let REAPER handle drag.
    if (hit_item) {
      CacheItemChunk(hit_item);
    }
    return false;
  }

  void HandleLmbMove(HWND hwnd, WPARAM wp, LPARAM lp) {
    int cx = GetXLParam(lp);
    int cy = GetYLParam(lp);

    if (lmb_mode_ == LmbMode::DrawMove && draw_item_) {
      POINT sp = ClientToScreenPt(hwnd, cx, cy);
      MediaTrack* dest_tr = nullptr;
      if (IsArrangeClipPoint(sp.x, sp.y, &dest_tr) && dest_tr && dest_tr != draw_track_) {
        reaper_.MoveMediaItemToTrack(draw_item_, dest_tr);
        draw_track_ = dest_tr;
      }
      double raw_target = ClientXToTime(cx, false) - draw_grab_offset_t_;
      raw_target = std::max(0.0, raw_target);
      double pos = (!IsAltDown() && reaper_.GetToggleCommandStateEx(0, 1157) == 1)
                       ? std::max(0.0, reaper_.SnapToGrid(nullptr, raw_target))
                       : raw_target;
      reaper_.SetMediaItemInfo_Value(draw_item_, "D_POSITION", pos);
      reaper_.UpdateItemInProject(draw_item_);
      reaper_.UpdateArrange();
      return;
    }

    if (lmb_mode_ == LmbMode::PaintBrush) {
      PaintBrushSegment(hwnd, paint_last_client_, POINT{cx, cy});
      paint_last_client_ = {cx, cy};
      return;
    }

    if (lmb_mode_ == LmbMode::Slice) {
      slice_end_ = {IsShiftDown(wp) ? slice_start_.x : cx, cy};
      if (swell_.InvalidateRect) {
        swell_.InvalidateRect(hwnd, nullptr, 0);
      }
      return;
    }

    if (lmb_mode_ == LmbMode::DeleteSweep) {
      SweepEraseSegment(hwnd, lmb_last_client_, POINT{cx, cy}, lmb_undo_open_);
      lmb_last_client_ = {cx, cy};
      return;
    }

    if (lmb_mode_ == LmbMode::MuteSweep) {
      SweepMuteSegment(hwnd, lmb_last_client_, POINT{cx, cy});
      lmb_last_client_ = {cx, cy};
    }
  }

  void HandleLmbUp(HWND hwnd, WPARAM wp, LPARAM lp) {
    int cx = GetXLParam(lp);
    int cy = GetYLParam(lp);

    if (lmb_mode_ == LmbMode::PaintBrush) {
      PaintBrushSegment(hwnd, paint_last_client_, POINT{cx, cy});
    } else if (lmb_mode_ == LmbMode::Slice) {
      slice_end_ = {IsShiftDown(wp) ? slice_start_.x : cx, cy};
    } else if (lmb_mode_ == LmbMode::DeleteSweep) {
      SweepEraseSegment(hwnd, lmb_last_client_, POINT{cx, cy}, lmb_undo_open_);
    } else if (lmb_mode_ == LmbMode::MuteSweep) {
      SweepMuteSegment(hwnd, lmb_last_client_, POINT{cx, cy});
    }

    FinishLmbAction(true);
  }

  void FinishRmbErase() {
    if (rmb_state_ == RmbState::Pending || rmb_state_ == RmbState::EraseSweep) {
      rmb_state_ = RmbState::Idle;
      if (swell_.GetCapture && swell_.GetCapture() == trackview_hwnd_) {
        swell_.ReleaseCapture();
      }
    }
    if (rmb_undo_open_) {
      reaper_.Undo_EndBlock2(nullptr, "FL: Erase clips", -1);
      rmb_undo_open_ = false;
    }
  }

  void FinishLmbAction(bool commit_slice) {
    LmbMode mode = lmb_mode_;
    if (mode == LmbMode::None) return;

    lmb_mode_ = LmbMode::None;
    if (swell_.GetCapture && swell_.GetCapture() == trackview_hwnd_) {
      swell_.ReleaseCapture();
    }

    if (mode == LmbMode::DrawMove) {
      draw_item_ = nullptr;
      draw_track_ = nullptr;
      if (lmb_undo_open_) {
        reaper_.Undo_EndBlock2(nullptr, "FL: Draw clip", -1);
        lmb_undo_open_ = false;
      }
    } else if (mode == LmbMode::PaintBrush) {
      paint_placed_slots_.clear();
      paint_chunk_.clear();
      if (lmb_undo_open_) {
        reaper_.Undo_EndBlock2(nullptr, "FL: Paint clips", -1);
        lmb_undo_open_ = false;
      }
    } else if (mode == LmbMode::Slice) {
      if (commit_slice && trackview_hwnd_) {
        ExecuteSlice(trackview_hwnd_, IsAltDown());
      }
      if (trackview_hwnd_ && swell_.InvalidateRect) {
        swell_.InvalidateRect(trackview_hwnd_, nullptr, 0);
      }
    } else if (mode == LmbMode::DeleteSweep) {
      if (lmb_undo_open_) {
        reaper_.Undo_EndBlock2(nullptr, "FL: Delete clips", -1);
        lmb_undo_open_ = false;
      }
    } else if (mode == LmbMode::MuteSweep) {
      mute_visited_.clear();
      mute_target_ = -1;
      if (lmb_undo_open_) {
        reaper_.Undo_EndBlock2(nullptr, "FL: Mute clips", -1);
        lmb_undo_open_ = false;
      }
    }
  }

  const SwellApi& swell_;
  const ReaperApi& reaper_;
  HWND trackview_hwnd_ = nullptr;
  WNDPROC orig_wndproc_ = nullptr;
  bool replaying_msg_ = false;
  HCURSOR del_cursor_ = nullptr;
  HCURSOR brush_cursor_ = nullptr;

  RmbState rmb_state_ = RmbState::Idle;
  POINT rmb_start_client_{0, 0};
  POINT rmb_last_client_{0, 0};
  WPARAM rmb_down_wparam_ = 0;
  LPARAM rmb_down_lparam_ = 0;
  bool rmb_undo_open_ = false;

  LmbMode lmb_mode_ = LmbMode::None;
  bool lmb_undo_open_ = false;
  POINT lmb_last_client_{0, 0};

  MediaItem* draw_item_ = nullptr;
  MediaTrack* draw_track_ = nullptr;
  double draw_grab_offset_t_ = 0.0;

  std::string paint_chunk_;
  double paint_anchor_pos_ = 0.0;
  double paint_step_len_ = 2.0;
  POINT paint_last_client_{0, 0};
  std::set<std::pair<MediaTrack*, int>> paint_placed_slots_;

  POINT slice_start_{0, 0};
  POINT slice_end_{0, 0};

  int mute_target_ = -1;
  std::set<MediaItem*> mute_visited_;
};

}  // namespace fl_playlist

#endif
