-- Initialize FL Studio workflow tool state to Draw (P) on REAPER launch.
local path = reaper.GetResourcePath() .. "/Scripts/FL_Workflow/fl_tools.lua"
local f = io.open(path, "r")
if f then
  f:close()
  local fl = dofile(path)
  fl.init_startup()
end

-- Start REAPER MCP Bridge (file-based IPC for total-reaper-mcp).
local mcp_bridge_path = reaper.GetResourcePath() .. "/Scripts/mcp_bridge.lua"
local mf = io.open(mcp_bridge_path, "r")
if mf then
  mf:close()
  dofile(mcp_bridge_path)
end

-- Begin Reaticulate startup stanza (don't edit this line)
local sep = package.config:sub(1, 1)
local script = debug.getinfo(1, 'S').source:sub(2)
local basedir = script:gsub('(.*)' .. sep .. '.*$', '%1')
dofile(basedir .. sep .. 'Reaticulate' .. sep .. 'actions' .. sep .. 'Reaticulate_Start.lua')
-- End Reaticulate startup stanza (don't edit this line)
