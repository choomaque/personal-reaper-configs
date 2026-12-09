-- Places an independent copy of the selected/last-remembered item at the
-- grid-snapped mouse cursor position, or creates a new MIDI item if none exists.

local EXT_SECTION = "FL_Workflow"
local EXT_CLIP_KEY = "last_clip_guid"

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

local function remember_item_guid(item)
  if not item then return end
  local ok, guid = reaper.GetSetMediaItemInfo_String(item, "GUID", "", false)
  if ok and guid ~= "" then
    reaper.SetExtState(EXT_SECTION, EXT_CLIP_KEY, guid, false)
  end
end

local function clone_chunk_independent(chunk)
  -- Regenerate item, take, source, and pooled-MIDI GUIDs so copies never share pools.
  local wrapped = "\n" .. chunk
  wrapped = wrapped:gsub("([\r\n%s])(I?GUID%s+)%b{}", function(ws, key)
    return ws .. key .. reaper.genGuid("")
  end)
  wrapped = wrapped:gsub("([\r\n%s])(POOLEDEVTS%s+)%b{}", function(ws, key)
    return ws .. key .. reaper.genGuid("")
  end)
  return wrapped:sub(2)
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

local function place_at(tr, pos)
  if not tr then return nil end
  local src = reaper.GetSelectedMediaItem(0, 0)
  if not src then
    src = find_item_by_guid(reaper.GetExtState(EXT_SECTION, EXT_CLIP_KEY))
  end

  reaper.Undo_BeginBlock2(0)
  local new_item = nil
  if src then
    remember_item_guid(src)
    local ok, chunk = reaper.GetItemStateChunk(src, "", false)
    if ok and chunk and chunk ~= "" then
      new_item = reaper.AddMediaItemToTrack(tr)
      if new_item then
        reaper.SetItemStateChunk(new_item, clone_chunk_independent(chunk), false)
        reaper.SetMediaItemInfo_Value(new_item, "D_POSITION", pos)
        reaper.SetMediaItemInfo_Value(new_item, "B_LOOPSRC", 0)
        reaper.UpdateItemInProject(new_item)
      end
    end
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
    remember_item_guid(new_item)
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
    clone_chunk_independent = clone_chunk_independent,
  }
end

main()
