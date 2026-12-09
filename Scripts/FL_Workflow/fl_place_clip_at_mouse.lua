-- Places an independent copy of the selected/last-remembered item at the
-- grid-snapped mouse cursor position, or creates a new MIDI item if none exists.

local EXT_SECTION = "FL_Workflow"
local EXT_CLIP_KEY = "last_clip_guid"
local EXT_CHUNK_KEY = "last_clip_chunk"

local fl = dofile(reaper.GetResourcePath() .. "/Scripts/FL_Workflow/fl_tools.lua")

local function find_item_by_guid(guid)
  if not guid or guid == "" then return nil end
  local count = reaper.CountMediaItems(0)
  for i = 0, count - 1 do
    local item = reaper.GetMediaItem(0, i)
    local ok, item_guid = reaper.GetSetMediaItemInfo_String(item, "GUID", "", false)
    if ok and item_guid == guid then
      return item
    end
  end
  return nil
end

local function get_mouse_timeline_pos()
  local saved_cur = reaper.GetCursorPosition()
  reaper.Main_OnCommand(40514, 0) -- View: Move edit cursor to mouse cursor (no snapping)
  local raw_pos = reaper.GetCursorPosition()
  reaper.SetEditCurPos(saved_cur, false, false)
  if reaper.GetToggleCommandStateEx(0, 1157) == 1 then -- Options: Toggle snapping
    return reaper.SnapToGrid(0, raw_pos)
  end
  return raw_pos
end

local function place_from_chunk(tr, pos, chunk)
  if not tr or not chunk or chunk == "" then return nil end
  local new_item = reaper.AddMediaItemToTrack(tr)
  if not new_item then return nil end
  reaper.SetItemStateChunk(new_item, fl.clone_chunk_independent(chunk), false)
  reaper.SetMediaItemInfo_Value(new_item, "D_POSITION", pos)
  reaper.SetMediaItemInfo_Value(new_item, "B_LOOPSRC", 0)
  reaper.UpdateItemInProject(new_item)
  return new_item
end

local function place_at(tr, pos)
  if not tr then return nil end
  local src = reaper.GetSelectedMediaItem(0, 0)
  if not src then
    src = find_item_by_guid(reaper.GetExtState(EXT_SECTION, EXT_CLIP_KEY))
  end

  local cached_chunk = ""
  if src then
    local ok, chunk = reaper.GetItemStateChunk(src, "", false)
    if ok and chunk and chunk ~= "" then
      cached_chunk = chunk
    end
  else
    cached_chunk = reaper.GetExtState(EXT_SECTION, EXT_CHUNK_KEY)
  end

  reaper.Undo_BeginBlock2(0)
  local new_item = nil
  if cached_chunk ~= "" then
    if src then
      fl.remember_item(src)
    end
    new_item = place_from_chunk(tr, pos, cached_chunk)
  else
    -- Default to a 4-quarter-note (1 bar in 4/4) MIDI item when no clip is remembered yet.
    local start_qn = reaper.TimeMap2_timeToQN(0, pos)
    local end_pos = reaper.TimeMap2_QNToTime(0, start_qn + 4.0)
    new_item = reaper.CreateNewMIDIItemInProj(tr, pos, end_pos, false)
    if new_item then
      reaper.SetMediaItemInfo_Value(new_item, "B_LOOPSRC", 0)
      reaper.UpdateItemInProject(new_item)
    end
  end

  if new_item then
    reaper.SelectAllMediaItems(0, false)
    reaper.SetMediaItemSelected(new_item, true)
    fl.remember_item(new_item)
  end

  reaper.UpdateArrange()
  reaper.Undo_EndBlock2(0, "FL: Place clip at mouse", -1)
  return new_item
end

local function main()
  local mx, my = reaper.GetMousePosition()
  local tr = reaper.GetTrackFromPoint(mx, my)
  if not tr then return end
  local pos = get_mouse_timeline_pos()
  place_at(tr, pos)
end

-- Allow headless unit testing via optional FL_WORKFLOW_TEST_EXPORT global.
if _G.FL_WORKFLOW_TEST_EXPORT then
  return {
    place_at = place_at,
    remember_item = fl.remember_item,
    cache_selected_item = fl.cache_active_clip,
    sanitize_chunk_for_cache = fl.sanitize_chunk_for_cache,
    clone_chunk_independent = fl.clone_chunk_independent,
  }
end

main()
