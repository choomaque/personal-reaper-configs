-- Toggles mute on the media item directly under the mouse cursor.

local function toggle_mute_item(item)
  if not item then return nil end
  reaper.Undo_BeginBlock2(0)
  local cur = reaper.GetMediaItemInfo_Value(item, "B_MUTE")
  local nxt = (cur == 0) and 1 or 0
  reaper.SetMediaItemInfo_Value(item, "B_MUTE", nxt)
  reaper.UpdateItemInProject(item)
  reaper.UpdateArrange()
  reaper.Undo_EndBlock2(0, "FL: Toggle mute item under mouse", -1)
  return nxt
end

if _G.FL_WORKFLOW_TEST_EXPORT then
  return { toggle_mute_item = toggle_mute_item }
end

local mx, my = reaper.GetMousePosition()
local item = reaper.GetItemFromPoint(mx, my, false)
toggle_mute_item(item)
