-- Siege of Orgrimmar solo tuning. HP targets assume the standard creature HP rate.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_sha_of_pride_stats`;
CREATE TEMPORARY TABLE `solo_sha_of_pride_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `health` INT UNSIGNED NOT NULL,
    `melee_modifier` DECIMAL(6,3) NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_sha_of_pride_stats` (`entry`, `health`, `melee_modifier`) VALUES
    (71734, 28000000, 0.650), -- Sha of Pride
    (71946,  1600000, 0.250), -- Manifestation of Pride
    (72172,   400000, 0.180); -- Self-Reflection

UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_sha_of_pride_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = tuning.`health` * 1.00000000 /
        ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`),
    npc.`DamageModifier` = tuning.`melee_modifier`
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS npc ON npc.`entry` = mode_stats.`id`
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_sha_of_pride_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(mode_stats.`level_min`, mode_stats.`level_max`)
SET mode_stats.`health_mod` = tuning.`health` * 1.00000000 /
        ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`),
    mode_stats.`DamageModifier` = tuning.`melee_modifier`
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

-- The script leaves group-difficulty Bursting Pride damage unchanged.
DELETE FROM `spell_script_names` WHERE `spell_id` = 144911 AND `ScriptName` = 'spell_sha_of_pride_solo_bursting_pride';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (144911, 'spell_sha_of_pride_solo_bursting_pride');

DROP TEMPORARY TABLE `solo_sha_of_pride_stats`;
COMMIT;
