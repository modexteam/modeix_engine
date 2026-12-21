-- Run from the repository root: lua tests/walker_type.lua
function class(name)
    _G[name] = {}
    return function() end
end
dofile("gamedata/scripts/move_mgr.script")
local fields = {}
local storage = {}
local warnings = 0
function printf(format)
    if format:find("invalid walker_type", 1, true) then warnings = warnings + 1 end
end
function abort(format, ...) error(format:format(...)) end
utils = {
    cfg_get_string = function(_, _, key, _, _, _, default) return fields[key] or default end,
    cfg_get_bool = function(_, _, key) return fields[key] end,
}
xr_logic = {
    assign_storage_and_bind = function() return storage end,
    cfg_get_switch_conditions = function() return {} end,
}
level = {patrol_path_exists = function() return true end}
local npc = {name = function() return "test NPC" end}
local selected
state_mgr = {set_state = function(_, state) selected = state end}
dofile("gamedata/scripts/xr_walker.script")
local manager = {object = npc, cur_state_moving = "waypoint_state"}
local function check(config, expected)
    fields = config
    fields.path_walk = "test_way"
    set_scheme(npc, {}, "walker", "walker@test", "")
    manager.suggested_state = storage.suggested_state
    move_mgr.update_movement_state(manager)
    assert(selected == expected)
end
check({walker_type = "run"}, "run")
check({}, "waypoint_state") -- same NPC and path: leaving run restores existing selection
check({walker_type = "walk"}, "patrol")
check({walker_type = "unknown", def_state_moving = "raid"}, "waypoint_state")
assert(storage.suggested_state.moving == "raid" and warnings == 1)
manager.suggested_state = nil
move_mgr.update_movement_state(manager)
assert(selected == "waypoint_state")
