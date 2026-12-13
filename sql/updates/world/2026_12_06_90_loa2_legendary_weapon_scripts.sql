START TRANSACTION;

DELETE FROM `spell_script_names`
WHERE (`spell_id`, `ScriptName`) IN (
    (52586,  'spell_item_tentacle_mind_flay'),
    (101056, 'spell_item_wrath_of_tarecgosa'),
    (107810, 'spell_item_gurthalak'),
    (109839, 'spell_item_gurthalak'),
    (109841, 'spell_item_gurthalak')
);

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (52586,  'spell_item_tentacle_mind_flay'),
    (101056, 'spell_item_wrath_of_tarecgosa'),
    (107810, 'spell_item_gurthalak'),
    (109839, 'spell_item_gurthalak'),
    (109841, 'spell_item_gurthalak');

UPDATE `creature_template`
SET `minlevel` = 90,
    `maxlevel` = 90,
    `ScriptName` = 'npc_tentacle_of_the_old_ones'
WHERE `entry` IN (57220, 58077, 58078);

-- Dragonwrath, Tarecgosa's Rest
UPDATE `item_template`
SET `ItemLevel` = 600, `RequiredLevel` = 90,
    `delay` = 3300, `StatScalingFactor` = 0.4,
    `stat_type1` = 5,  `stat_value1` = 2980,
    `stat_type2` = 7,  `stat_value2` = 4750,
    `stat_type3` = 31, `stat_value3` = 2560,
    `stat_type4` = 36, `stat_value4` = 2320,
    `stat_type5` = 45, `stat_value5` = 18130,
    `socketColor_1` = 2, `socketColor_2` = 2, `socketColor_3` = 2,
    `socketBonus` = 4848
WHERE `entry` = 71086;

-- Golad, Twilight of Aspects
UPDATE `item_template`
SET `ItemLevel` = 600, `RequiredLevel` = 90,
    `delay` = 1800, `StatScalingFactor` = 0.6,
    `stat_type1` = 3,  `stat_value1` = 1068,
    `stat_type2` = 32, `stat_value2` = 449,
    `stat_type3` = 36, `stat_value3` = 471,
    `stat_type4` = 31, `stat_value4` = 520,
    `stat_type5` = 7,  `stat_value5` = 1857,
    `socketColor_1` = 2, `socketColor_2` = 2, `socketColor_3` = 0,
    `socketBonus` = 4828
WHERE `entry` = 77949;

-- Tiriosh, Nightmare of Ages
UPDATE `item_template`
SET `ItemLevel` = 600, `RequiredLevel` = 90,
    `delay` = 1800, `StatScalingFactor` = 0.6,
    `stat_type1` = 3,  `stat_value1` = 1068,
    `stat_type2` = 36, `stat_value2` = 449,
    `stat_type3` = 49, `stat_value3` = 471,
    `stat_type4` = 37, `stat_value4` = 520,
    `stat_type5` = 7,  `stat_value5` = 1857,
    `socketColor_1` = 2, `socketColor_2` = 2, `socketColor_3` = 0,
    `socketBonus` = 4828
WHERE `entry` = 77950;

-- Gurthalak, Voice of the Deeps
UPDATE `item_template`
SET `ItemLevel` = 569, `RequiredLevel` = 85,
    `delay` = 3600, `StatScalingFactor` = 0.4,
    `stat_type1` = 4, `stat_value1` = 2335,
    `stat_type2` = 7, `stat_value2` = 3623,
    `socketColor_1` = 2, `socketColor_2` = 0, `socketColor_3` = 0,
    `socketBonus` = 4830
WHERE `entry` = 77191;

UPDATE `item_template`
SET `ItemLevel` = 582, `RequiredLevel` = 85,
    `delay` = 3600, `StatScalingFactor` = 0.4,
    `stat_type1` = 4, `stat_value1` = 2646,
    `stat_type2` = 7, `stat_value2` = 4089,
    `socketColor_1` = 2, `socketColor_2` = 0, `socketColor_3` = 0,
    `socketBonus` = 4830
WHERE `entry` = 78478;

UPDATE `item_template`
SET `ItemLevel` = 390, `RequiredLevel` = 85,
    `delay` = 3600, `StatScalingFactor` = 0.4,
    `stat_type1` = 4, `stat_value1` = 455,
    `stat_type2` = 7, `stat_value2` = 683,
    `socketColor_1` = 0, `socketColor_2` = 0, `socketColor_3` = 0,
    `socketBonus` = 0
WHERE `entry` = 78487;

DELETE FROM `spell_script_names`
WHERE (`spell_id`, `ScriptName`) IN (
    (109941, 'spell_rog_shadows_of_destroyer'),
    (109949, 'spell_rog_fury_of_destroyer_buff')
);

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (109941, 'spell_rog_shadows_of_destroyer'),
    (109949, 'spell_rog_fury_of_destroyer_buff');

UPDATE creature_template_addon
SET emote = 468
WHERE entry = 45042;


COMMIT;
