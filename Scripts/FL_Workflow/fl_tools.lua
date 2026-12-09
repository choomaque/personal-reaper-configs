-- FL Studio modal tool switcher and mouse-modifier coordinator for REAPER 7.86.
-- Synchronizes Arrange View (section 0) and MIDI Editor (section 32060) via SetMouseModifier.

local M = {}

local EXT_SECTION = "FL_Workflow"
local EXT_TOOL_KEY = "active_tool"
local EXT_CLIP_KEY = "last_clip_guid"
local EXT_CHUNK_KEY = "last_clip_chunk"
local RES_PATH = reaper.GetResourcePath()
local SCRIPT_DIR = RES_PATH .. "/Scripts/FL_Workflow"

M.TOOL_ORDER = { "draw", "paint", "slice", "delete", "mute", "slip", "zoom", "select" }

M.TOOLS = {
  draw = {
    key = "P",
    script = "fl_tool_draw.lua",
    label = "FL Tool: Draw (P)",
  },
  paint = {
    key = "B",
    script = "fl_tool_paint.lua",
    label = "FL Tool: Paint (B)",
  },
  slice = {
    key = "C",
    script = "fl_tool_slice.lua",
    label = "FL Tool: Slice (C)",
  },
  delete = {
    key = "D",
    script = "fl_tool_delete.lua",
    label = "FL Tool: Delete (D)",
  },
  mute = {
    key = "T",
    script = "fl_tool_mute.lua",
    label = "FL Tool: Mute (T)",
  },
  slip = {
    key = "S",
    script = "fl_tool_slip.lua",
    label = "FL Tool: Slip (S)",
  },
  zoom = {
    key = "Z",
    script = "fl_tool_zoom.lua",
    label = "FL Tool: Zoom (Z)",
  },
  select = {
    key = "E",
    script = "fl_tool_select.lua",
    label = "FL Tool: Select (E)",
  },
}

local HELPER_SCRIPTS = {
  place_clip = SCRIPT_DIR .. "/fl_place_clip_at_mouse.lua",
  delete_item = SCRIPT_DIR .. "/fl_delete_item_at_mouse.lua",
  toggle_mute_item = SCRIPT_DIR .. "/fl_toggle_mute_item_at_mouse.lua",
}

local KEY_ALIAS = {}
for name, spec in pairs(M.TOOLS) do
  KEY_ALIAS[name] = name
  KEY_ALIAS[spec.key:lower()] = name
end

local function normalize_tool(name)
  if not name then return "draw" end
  return KEY_ALIAS[tostring(name):lower()] or "draw"
end

-- Resolve a ReaScript command ID without mutating reaper-kb.ini unless commit=true.
local function resolve_script_cmd(section_id, full_path, commit)
  local cmd = reaper.AddRemoveReaScript(true, section_id, full_path, commit and true or false)
  if not cmd or cmd == 0 then return nil, nil end
  local named = reaper.ReverseNamedCommandLookup(cmd)
  if named and named ~= "" then
    return cmd, "_" .. named
  end
  return cmd, tostring(cmd)
end

-- Register all FL workflow scripts in both Main (0) and MIDI Editor (32060).
function M.register_all_scripts()
  for _, name in ipairs(M.TOOL_ORDER) do
    local path = SCRIPT_DIR .. "/" .. M.TOOLS[name].script
    resolve_script_cmd(0, path, true)
    resolve_script_cmd(32060, path, true)
  end
  for _, path in pairs(HELPER_SCRIPTS) do
    resolve_script_cmd(0, path, true)
  end
end

-- Apply FL-aligned static modifiers shared across all tool modes.
function M.apply_static_baseline()
  local _, del_named = resolve_script_cmd(0, HELPER_SCRIPTS.delete_item, false)

  local baseline = {
    -- Piano Roll static modifiers
    { "MM_CTX_MIDI_PIANOROLL", 2, "Marquee select notes" },
    { "MM_CTX_MIDI_PIANOROLL", 3, "Marquee add to note selection" },
    { "MM_CTX_MIDI_PIANOROLL", 5, "Insert note ignoring snap, drag to move" },
    { "MM_CTX_MIDI_PIANOROLL_CLK", 2, "Deselect all notes" },
    { "MM_CTX_MIDI_NOTE", 0, "Move note" },
    { "MM_CTX_MIDI_NOTE", 1, "Copy note" },
    { "MM_CTX_MIDI_NOTE", 4, "Move note ignoring snap" },
    { "MM_CTX_MIDI_NOTE", 5, "Copy note ignoring snap" },
    { "MM_CTX_MIDI_NOTE_CLK", 4, "Select note" },
    { "MM_CTX_MIDI_NOTEEDGE", 0, "Move note edge" },
    { "MM_CTX_MIDI_NOTEEDGE", 4, "Move note edge ignoring snap" },
    { "MM_CTX_MIDI_RMOUSE", 0, "Delete notes/CC immediately (suppress right-click context menu)" },
    { "MM_CTX_MIDI_RMOUSE", 4, "Hand scroll" },

    -- Arrange View static modifiers
    { "MM_CTX_TRACK", 2, "Marquee select items" },
    { "MM_CTX_TRACK", 3, "Marquee add to item selection" },
    { "MM_CTX_TRACK_CLK", 2, "Deselect all items" },
    { "MM_CTX_ITEM", 1, "Copy item" },
    { "MM_CTX_ITEM", 2, "Marquee select items" },
    { "MM_CTX_ITEM", 4, "Move item ignoring snap" },
    { "MM_CTX_ITEM", 5, "Copy item ignoring snap" },
    { "MM_CTX_ITEMEDGE", 0, "Move edge" },
    { "MM_CTX_ITEMEDGE", 1, "Stretch item" },
    { "MM_CTX_ITEMEDGE", 4, "Move edge ignoring snap" },
    { "MM_CTX_ITEMEDGE", 5, "Stretch item ignoring snap" },
    { "MM_CTX_ARRANGE_MMOUSE", 0, "Hand scroll" },
    { "MM_CTX_ARRANGE_RMOUSE", 0, "Marquee select items" },
  }

  for _, entry in ipairs(baseline) do
    reaper.SetMouseModifier(entry[1], entry[2], entry[3])
  end

  if del_named then
    -- Ctrl+Alt+Left-click provides instant clip delete from any mode
    reaper.SetMouseModifier("MM_CTX_ITEM_CLK", 6, del_named)
  end
end

local function build_tool_modifiers(tool)
  local _, place_named = resolve_script_cmd(0, HELPER_SCRIPTS.place_clip, false)
  local _, del_named = resolve_script_cmd(0, HELPER_SCRIPTS.delete_item, false)
  local _, mute_named = resolve_script_cmd(0, HELPER_SCRIPTS.toggle_mute_item, false)

  local track_clk_draw = place_named or "Deselect all items"
  local item_clk_del = del_named or "Select item"
  local item_clk_mute = mute_named or "40175"

  if tool == "draw" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Insert note" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Insert note ignoring snap" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Insert note, drag to move" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Insert note ignoring snap, drag to move" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Select note" },
      { "MM_CTX_TRACK_CLK", 0, track_clk_draw },
      { "MM_CTX_TRACK", 0, "Draw a copy of the selected media item" },
      { "MM_CTX_TRACK", 4, "Draw a copy of the selected media item ignoring snap" },
      { "MM_CTX_ITEM_CLK", 0, "Select item" },
      { "MM_CTX_ITEM", 0, "Move item" },
      { "MM_CTX_ITEM", 4, "Move item ignoring snap" },
    }
  elseif tool == "paint" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Insert note" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Insert note ignoring snap" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Paint notes" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Paint notes ignoring snap" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Select note" },
      { "MM_CTX_TRACK_CLK", 0, track_clk_draw },
      { "MM_CTX_TRACK", 0, "Draw a copy of the selected media item" },
      { "MM_CTX_TRACK", 4, "Draw a copy of the selected media item ignoring snap" },
      { "MM_CTX_ITEM_CLK", 0, "Select item" },
      { "MM_CTX_ITEM", 0, "Move item" },
      { "MM_CTX_ITEM", 4, "Move item ignoring snap" },
    }
  elseif tool == "slice" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Marquee select notes" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Marquee select notes" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "40052" }, -- Edit: Split notes at mouse cursor
      { "MM_CTX_TRACK_CLK", 0, "Deselect all items" },
      { "MM_CTX_TRACK", 0, "Marquee select items" },
      { "MM_CTX_TRACK", 4, "Marquee select items" },
      { "MM_CTX_ITEM_CLK", 0, "Split item" },
      { "MM_CTX_ITEM_CLK", 4, "Split item ignoring snap" },
      { "MM_CTX_ITEM", 0, "0" }, -- Guard against accidental drags when slicing
      { "MM_CTX_ITEM", 4, "0" },
    }
  elseif tool == "delete" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Erase notes" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Erase notes" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Erase note" },
      { "MM_CTX_TRACK_CLK", 0, "Deselect all items" },
      { "MM_CTX_TRACK", 0, "Marquee select items" },
      { "MM_CTX_TRACK", 4, "Marquee select items" },
      { "MM_CTX_ITEM_CLK", 0, item_clk_del },
      { "MM_CTX_ITEM", 0, "0" }, -- Guard against accidental drags when deleting
      { "MM_CTX_ITEM", 4, "0" },
    }
  elseif tool == "mute" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Marquee select notes" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Marquee select notes" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Toggle note mute" },
      { "MM_CTX_TRACK_CLK", 0, "Deselect all items" },
      { "MM_CTX_TRACK", 0, "Marquee select items" },
      { "MM_CTX_TRACK", 4, "Marquee select items" },
      { "MM_CTX_ITEM_CLK", 0, item_clk_mute },
      { "MM_CTX_ITEM", 0, "0" },
      { "MM_CTX_ITEM", 4, "0" },
    }
  elseif tool == "slip" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Insert note" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Insert note ignoring snap" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Insert note, drag to move" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Insert note ignoring snap, drag to move" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Select note" },
      { "MM_CTX_TRACK_CLK", 0, "Deselect all items" },
      { "MM_CTX_TRACK", 0, "Marquee select items" },
      { "MM_CTX_TRACK", 4, "Marquee select items" },
      { "MM_CTX_ITEM_CLK", 0, "Select item" },
      { "MM_CTX_ITEM", 0, "Move item contents" },
      { "MM_CTX_ITEM", 4, "Move item contents ignoring snap" },
    }
  elseif tool == "zoom" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Marquee select notes" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Marquee select notes" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Select note" },
      { "MM_CTX_TRACK_CLK", 0, "0" },
      { "MM_CTX_TRACK", 0, "Marquee zoom" },
      { "MM_CTX_TRACK", 4, "Marquee zoom" },
      { "MM_CTX_ITEM_CLK", 0, "Select item" },
      { "MM_CTX_ITEM", 0, "Marquee zoom" },
      { "MM_CTX_ITEM", 4, "Marquee zoom" },
    }
  elseif tool == "select" then
    return {
      { "MM_CTX_MIDI_PIANOROLL_CLK", 0, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL_CLK", 4, "Deselect all notes" },
      { "MM_CTX_MIDI_PIANOROLL", 0, "Marquee select notes" },
      { "MM_CTX_MIDI_PIANOROLL", 4, "Marquee select notes" },
      { "MM_CTX_MIDI_NOTE_CLK", 0, "Select note" },
      { "MM_CTX_TRACK_CLK", 0, "Deselect all items" },
      { "MM_CTX_TRACK", 0, "Marquee select items" },
      { "MM_CTX_TRACK", 4, "Marquee select items" },
      { "MM_CTX_ITEM_CLK", 0, "Select item" },
      { "MM_CTX_ITEM", 0, "Marquee select items" },
      { "MM_CTX_ITEM", 4, "Marquee select items" },
    }
  end
  return {}
end

function M.sync_toggles(active_tool)
  local tool = normalize_tool(active_tool or M.get_active_tool())
  for _, name in ipairs(M.TOOL_ORDER) do
    local state = (name == tool) and 1 or 0
    local path = SCRIPT_DIR .. "/" .. M.TOOLS[name].script
    for _, sec in ipairs({ 0, 32060 }) do
      local cmd = resolve_script_cmd(sec, path, false)
      if cmd then
        reaper.SetToggleCommandState(sec, cmd, state)
        reaper.RefreshToolbar2(sec, cmd)
      end
    end
  end
end

function M.clone_chunk_independent(chunk)
  -- Regenerate item, take, source, and pooled-MIDI GUIDs so copies never share pools.
  if not chunk or chunk == "" then return "" end
  local wrapped = "\n" .. chunk
  wrapped = wrapped:gsub("([\r\n%s])(I?GUID%s+)%b{}", function(ws, key)
    return ws .. key .. reaper.genGuid("")
  end)
  wrapped = wrapped:gsub("([\r\n%s])(POOLEDEVTS%s+)%b{}", function(ws, key)
    return ws .. key .. reaper.genGuid("")
  end)
  return wrapped:sub(2)
end

function M.sanitize_chunk_for_cache(chunk)
  if not chunk or chunk == "" then return "" end
  local wrapped = "\n" .. chunk
  wrapped = wrapped:gsub("(\nSEL%s+)%d+", "%10")
  wrapped = wrapped:gsub("(\nLOOP%s+)%d+", "%10")
  return M.clone_chunk_independent(wrapped:sub(2))
end

function M.remember_item(item)
  if not item then return false end
  local ok, guid = reaper.GetSetMediaItemInfo_String(item, "GUID", "", false)
  if ok and guid ~= "" then
    reaper.SetExtState(EXT_SECTION, EXT_CLIP_KEY, guid, false)
  end
  local ok_chunk, chunk = reaper.GetItemStateChunk(item, "", false)
  if ok_chunk and chunk and chunk ~= "" then
    reaper.SetExtState(EXT_SECTION, EXT_CHUNK_KEY, M.sanitize_chunk_for_cache(chunk), false)
    return true
  end
  return false
end

function M.cache_active_clip()
  local sel = reaper.GetSelectedMediaItem(0, 0)
  if sel then
    return M.remember_item(sel)
  end
  return false
end

function M.get_active_tool()
  return normalize_tool(reaper.GetExtState(EXT_SECTION, EXT_TOOL_KEY))
end

function M.set_tool(tool_name)
  local tool = normalize_tool(tool_name)
  M.apply_static_baseline()
  for _, entry in ipairs(build_tool_modifiers(tool)) do
    reaper.SetMouseModifier(entry[1], entry[2], entry[3])
  end
  reaper.SetExtState(EXT_SECTION, EXT_TOOL_KEY, tool, false)
  M.cache_active_clip()
  M.sync_toggles(tool)
  return tool
end

function M.start_clip_cache_watcher()
  if not reaper.defer or _G._FL_WORKFLOW_WATCHER_RUNNING then return end
  _G._FL_WORKFLOW_WATCHER_RUNNING = true
  local last_state_cnt = -1
  local last_sel_guid = ""
  local function tick()
    local cnt = reaper.GetProjectStateChangeCount(0)
    if cnt ~= last_state_cnt then
      last_state_cnt = cnt
      local sel = reaper.GetSelectedMediaItem(0, 0)
      if sel then
        local ok, guid = reaper.GetSetMediaItemInfo_String(sel, "GUID", "", false)
        if ok and guid ~= "" and guid ~= last_sel_guid then
          last_sel_guid = guid
          M.remember_item(sel)
        end
      end
    end
    reaper.defer(tick)
  end
  reaper.defer(tick)
end

function M.init_startup()
  M.register_all_scripts()
  reaper.Main_OnCommand(41119, 0) -- Options: Disable auto-crossfades
  reaper.Main_OnCommand(41121, 0) -- Options: Disable trim content behind media items when editing
  reaper.Main_OnCommand(40928, 0) -- Options: Disable crossfade on split
  local tool = M.set_tool("draw")
  M.start_clip_cache_watcher()
  return tool
end

return M
