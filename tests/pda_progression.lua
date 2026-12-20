-- Run from the repository root: lua tests/pda_progression.lua
local state, actor = {}, {id = function() return 1 end, alive = function() return true end,
    character_name = function() return "Test actor" end, power = 0.5, health = 0.5, radiation = 0}
db = {actor = actor, storage = {[1] = {}}}
game = {translate_string = function(id) return id end}
xr_logic = {
    pstor_retrieve = function(_, key, fallback) return state[key] or fallback end,
    pstor_store = function(_, key, val) state[key] = val end
}
dofile("gamedata/scripts/pda_progression.script")
local function read(key) return state["pda_progression_" .. key] end
local rewards = {}
local ini = {
    line_exist = function(_, _, key) return rewards[key] ~= nil end,
    r_string = function(_, _, key) return rewards[key] end
}
reward(actor, ini, "test")
assert(read("total") == nil)
rewards = {reward_points_skill = "10", reward_points_class = "5", reward_points_ability = "3"}
reward(actor, ini, "test")
assert(read("total") == 18 and read("contracts") == 1)
assert(screen(5, 3, 0):find("st_pr_echo_locked", 1, true))
screen(3, 0, 1)
assert(read("class") == 5) -- Can't specialize without choosing a class.
screen(1, 2, 1)
screen(1, 0, 1)
assert(read("class_id") == 3) -- Class cannot be overwritten.
screen(3, 0, 1)
assert(read("class") == 4 and read("node_3_1") == 1)
screen(2, 0, 1)
screen(2, 0, 1)
screen(2, 0, 1)
assert(read("skill") == 8 and read("node_2_1") == 2) -- Branch requirement.
screen(2, 1, 1)
screen(2, 0, 1)
assert(read("skill") == 5 and read("node_2_1") == 3 and read("total") == 18)
screen(4, 0, 1)
screen(4, 0, 2)
assert(read("ability") == 2 and read("cooldown") == 60)
local power = actor.power
screen(4, 0, 2)
assert(actor.power == power)
tick(actor)
assert(read("cooldown") == 59)
reward(actor, ini, "another")
reward(actor, ini, "third")
assert(screen(5, 3, 0):find("st_pr_article_echo_body", 1, true))
assert(screen(0, 0, 0):find("st_pr_rank_4", 1, true))
print("PDA progression: rewards, class lock, independent balances, branch gates, cooldown, archive unlock OK")
assert(research_count(1) == 4 and research_count(2) == 6 and research_count(3) == 3 and research_count(4) == 3)
assert(research_card(1, 3):find("st_pr_selected_class", 1, true))
assert(research_card(2, 1):find("3/6", 1, true))
assert(research_card(4, 6) == "")
assert(not read_page(0, 0):find("st_pr_help", 1, true))
assert(read_page(5, 3):find("st_pr_article_echo_body", 1, true))
print("Research cards and read-only PDA pages OK")
assert(article_title(0) == "st_pr_article_intro" and article_title(3) == "st_pr_article_echo")
assert(article_title(4) == "")
