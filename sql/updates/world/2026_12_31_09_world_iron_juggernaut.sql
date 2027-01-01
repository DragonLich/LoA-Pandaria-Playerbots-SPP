-- Iron Juggernaut base stats and the clickable Volatile Mine.
-- HP targets assume standard creature health rates.
START TRANSACTION;

UPDATE `creature_template` AS boss
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = boss.`unit_class`
    AND stats.`level` = GREATEST(boss.`minlevel`, boss.`maxlevel`)
SET boss.`Health_mod` = 40000000 * 1.00000000 /
    ELT(boss.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`),
    boss.`DamageModifier` = 2.8,
    boss.`BaseAttackTime` = 1800
WHERE boss.`entry` = 71466
    AND ELT(boss.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

UPDATE `creature_template_difficulty` AS difficulty_stats
JOIN `creature_template` AS boss ON boss.`entry` = difficulty_stats.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = boss.`unit_class`
    AND stats.`level` = GREATEST(difficulty_stats.`level_min`, difficulty_stats.`level_max`)
SET difficulty_stats.`health_mod` = 40000000 * 1.00000000 /
    ELT(boss.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`),
    difficulty_stats.`DamageModifier` = 2.8
WHERE difficulty_stats.`id` = 71466
    AND ELT(boss.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

-- Flex uses absolute HP and retains the stock increase for groups above 10.
UPDATE `creature_scaling`
SET `health` = 4000000 * GREATEST(10, `group_size`)
WHERE `entry` = 71466;

-- The clickable mine uses the existing 5.4.8 crawler model.
INSERT INTO `creature_template`
    (`entry`, `name`, `minlevel`, `maxlevel`, `exp`, `faction`, `unit_class`, `type`, `ScriptName`)
SELECT 900714, 'Volatile Mine', 93, 93, 4, 35, 1, 10, 'npc_juggernaut_volatile_mine'
WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = 900714);

INSERT INTO `creature_template_model`
    (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
SELECT 900714, 0, 49298, 1, 1, 18414
WHERE EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = 900714 AND `ScriptName` = 'npc_juggernaut_volatile_mine')
    AND NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID` = 900714 AND `Idx` = 0);

DELETE FROM `spell_script_names`
WHERE `spell_id` = 69356 AND `ScriptName` = 'spell_juggernaut_carry_volatile_mine';

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`)
SELECT 200714, 'spell_juggernaut_drop_volatile_mine'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names`
    WHERE `spell_id` = 200714 AND `ScriptName` = 'spell_juggernaut_drop_volatile_mine');

-- A mine aura belongs to the current pull and must not survive disconnects.
INSERT INTO `spell_custom_attribute` (`spell`, `attribute`, `comment`)
SELECT 200715, 'SPELL_ATTR0_CU_DONT_SAVE_AURA_TO_DB', 'Iron Juggernaut - Volatile Mine carrier'
WHERE NOT EXISTS (SELECT 1 FROM `spell_custom_attribute`
    WHERE `spell` = 200715 AND `attribute` = 'SPELL_ATTR0_CU_DONT_SAVE_AURA_TO_DB');

COMMIT;
