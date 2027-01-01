INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 200716, 'spell_juggernaut_pick_up_volatile_mine'
WHERE NOT EXISTS (
    SELECT 1 FROM `spell_script_names`
    WHERE `spell_id` = 200716 AND `ScriptName` = 'spell_juggernaut_pick_up_volatile_mine'
);
