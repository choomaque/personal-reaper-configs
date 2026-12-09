-- Initialize FL Studio workflow tool state to Draw (P) on REAPER launch.
local path = reaper.GetResourcePath() .. "/Scripts/FL_Workflow/fl_tools.lua"
local f = io.open(path, "r")
if f then
  f:close()
  local fl = dofile(path)
  fl.init_startup()
end
