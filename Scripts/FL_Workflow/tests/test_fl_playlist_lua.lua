-- Headless LuaJIT unit tests for FL_Workflow clip chunk caching and placement.

local script_dir = debug.getinfo(1, "S").source:match("^@(.+)/tests/[^/]+$")
  or "/home/choomaque/.config/REAPER/Scripts/FL_Workflow"
local root_dir = script_dir:gsub("/Scripts/FL_Workflow$", "")

local ext_state = {}
local items = {}
local selected_item = nil
local guid_counter = 0
local created_midi_calls = 0

local track1 = { id = 1 }

local function make_item(tr, chunk, pos, loopsrc)
  guid_counter = guid_counter + 1
  local g = string.format("{00000000-0000-0000-0000-%012d}", guid_counter)
  local it = {
    track = tr,
    guid = g,
    chunk = chunk or ("<ITEM\nPOSITION 0\nLENGTH 2\nLOOP 0\nSEL 1\nGUID " .. g .. "\n<SOURCE MIDI\nIGUID " .. g .. "\nPOOLEDEVTS " .. g .. "\n>\n>"),
    pos = pos or 0,
    loopsrc = loopsrc or 0,
    selected = false,
  }
  table.insert(items, it)
  return it
end

_G.reaper = {
  GetResourcePath = function() return root_dir end,
  AddRemoveReaScript = function() return 0 end,
  ReverseNamedCommandLookup = function() return "" end,
  SetMouseModifier = function() end,
  SetToggleCommandState = function() end,
  RefreshToolbar2 = function() end,
  SetExtState = function(sec, key, val)
    ext_state[sec .. "::" .. key] = val
  end,
  GetExtState = function(sec, key)
    return ext_state[sec .. "::" .. key] or ""
  end,
  genGuid = function()
    guid_counter = guid_counter + 1
    return string.format("{AAAAAAAA-BBBB-CCCC-DDDD-%012d}", guid_counter)
  end,
  CountMediaItems = function() return #items end,
  GetMediaItem = function(_, idx) return items[idx + 1] end,
  GetSelectedMediaItem = function(_, idx)
    if idx == 0 then return selected_item end
    return nil
  end,
  IsMediaItemSelected = function(it) return it == selected_item end,
  SelectAllMediaItems = function(_, sel)
    if not sel then
      for _, it in ipairs(items) do it.selected = false end
      selected_item = nil
    end
  end,
  SetMediaItemSelected = function(it, sel)
    it.selected = sel
    if sel then selected_item = it elseif selected_item == it then selected_item = nil end
  end,
  GetSetMediaItemInfo_String = function(it, parm)
    if parm == "GUID" then return true, it.guid end
    return false, ""
  end,
  GetItemStateChunk = function(it) return true, it.chunk end,
  AddMediaItemToTrack = function(tr) return make_item(tr, "") end,
  SetItemStateChunk = function(it, chunk)
    it.chunk = chunk
    local g = chunk:match("\nGUID (%b{})") or chunk:match("^.-GUID (%b{})")
    if g then it.guid = g end
    return true
  end,
  SetMediaItemInfo_Value = function(it, parm, val)
    if parm == "D_POSITION" then it.pos = val
    elseif parm == "B_LOOPSRC" then it.loopsrc = val
    end
    return true
  end,
  GetMediaItemTrack = function(it) return it.track end,
  DeleteTrackMediaItem = function(_, target)
    for i, it in ipairs(items) do
      if it == target then
        table.remove(items, i)
        if selected_item == target then selected_item = nil end
        return true
      end
    end
    return false
  end,
  CreateNewMIDIItemInProj = function(tr, pos)
    created_midi_calls = created_midi_calls + 1
    return make_item(tr, nil, pos, 0)
  end,
  TimeMap2_timeToQN = function(_, t) return t * 2 end,
  TimeMap2_QNToTime = function(_, qn) return qn / 2 end,
  UpdateItemInProject = function() end,
  UpdateArrange = function() end,
  Undo_BeginBlock2 = function() end,
  Undo_EndBlock2 = function() end,
}

_G.FL_WORKFLOW_TEST_EXPORT = true
local place_mod = dofile(script_dir .. "/fl_place_clip_at_mouse.lua")
local del_mod = dofile(script_dir .. "/fl_delete_item_at_mouse.lua")

-- 1. Create a source MIDI clip with custom note content and looped=1, select it
local custom_chunk = [[<ITEM
POSITION 1.0
LENGTH 2.0
LOOP 1
SEL 1
GUID {11111111-1111-1111-1111-111111111111}
<SOURCE MIDI
IGUID {22222222-2222-2222-2222-222222222222}
POOLEDEVTS {33333333-3333-3333-3333-333333333333}
E 0 90 3c 64
>
>]]
local src = make_item(track1, custom_chunk, 1.0, 1)
src.guid = "{11111111-1111-1111-1111-111111111111}"
reaper.SetMediaItemSelected(src, true)

-- 2. Delete the only copy on the timeline (via fl_delete_item_at_mouse)
assert(del_mod.delete_item(src), "delete_item should succeed")
assert(#items == 0, "all timeline clips should now be deleted")
local cached = reaper.GetExtState("FL_Workflow", "last_clip_chunk")
assert(cached ~= "", "last_clip_chunk must be cached before source deletion")
assert(cached:find("\nSEL 0"), "cached chunk should sanitize SEL to 0")
assert(cached:find("\nLOOP 0"), "cached chunk should sanitize LOOP to 0")
assert(not cached:find("11111111%-1111"), "cached chunk should have fresh item GUID")
assert(not cached:find("33333333%-3333"), "cached chunk should have fresh POOLEDEVTS GUID")

-- 3. Place at empty track space after source deletion
local placed = place_mod.place_at(track1, 4.0)
assert(placed ~= nil, "place_at should succeed from cached chunk")
assert(created_midi_calls == 0, "should restore from last_clip_chunk, not blank MIDI fallback")
assert(placed.pos == 4.0, "placed item should sit at requested timeline position")
assert(placed.loopsrc == 0, "placed item must have B_LOOPSRC=0")
assert(placed.chunk:find("E 0 90 3c 64"), "placed item must preserve source MIDI events")
assert(placed.guid ~= "{11111111-1111-1111-1111-111111111111}", "placed item must get fresh GUID")

-- 4. Place a second copy and verify independent non-pooled GUIDs
local placed2 = place_mod.place_at(track1, 8.0)
assert(placed2 ~= nil and placed2.guid ~= placed.guid, "consecutive copies must have distinct GUIDs")

print("ALL HEADLESS LUA CLIP CACHE TESTS PASSED")
