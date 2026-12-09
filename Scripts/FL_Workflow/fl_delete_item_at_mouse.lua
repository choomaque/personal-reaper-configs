-- Deletes the media item directly under the mouse cursor in one undoable step.

local function delete_item(item)
  if not item then return false end
  local tr = reaper.GetMediaItemTrack(item)
  if not tr then return false end
  reaper.Undo_BeginBlock2(0)
  local ok = reaper.DeleteTrackMediaItem(tr, item)
  reaper.UpdateArrange()
  reaper.Undo_EndBlock2(0, "FL: Delete item under mouse", -1)
  return ok
end

if _G.FL_WORKFLOW_TEST_EXPORT then
  return { delete_item = delete_item }
end

local mx, my = reaper.GetMousePosition()
local item = reaper.GetItemFromPoint(mx, my, false)
delete_item(item)
