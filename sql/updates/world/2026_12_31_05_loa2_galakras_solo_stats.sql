-- Galakras solo wave health adjustment for the world database.
-- The target HP assumes standard creature health rates.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_galakras_stats`;
CREATE TEMPORARY TABLE `solo_galakras_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `health` INT UNSIGNED NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_galakras_stats` (`entry`, `health`) VALUES
    (72355, 5400000), -- High Enforcer Thranok
    (72942,  660000), -- Dragonmaw Flagbearer
    (72941,  600000); -- Dragonmaw Grunt

UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_galakras_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = tuning.`health` * 1.00000000 /
        ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

-- Existing difficulty overrides take precedence over the base template.
UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS npc ON npc.`entry` = mode_stats.`id`
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_galakras_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(mode_stats.`level_min`, mode_stats.`level_max`)
SET mode_stats.`health_mod` = tuning.`health` * 1.00000000 /
        ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

-- Flex loads absolute health from this table before the encounter begins.
UPDATE `creature_scaling` AS flex_stats
JOIN `solo_galakras_stats` AS tuning ON tuning.`entry` = flex_stats.`entry`
SET flex_stats.`health` = tuning.`health`;

-- The solo pulse was removed from the encounter script.
DELETE FROM `spell_script_names`
WHERE `spell_id` = 147043 AND `ScriptName` = 'spell_galakras_solo_pulsing_flames';

DROP TEMPORARY TABLE `solo_galakras_stats`;
COMMIT;
