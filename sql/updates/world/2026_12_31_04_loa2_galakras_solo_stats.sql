-- Galakras solo tuning for the world database.
-- The target HP assumes standard creature health rates.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_galakras_stats`;
CREATE TEMPORARY TABLE `solo_galakras_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `health` INT UNSIGNED NOT NULL,
    `melee_modifier` DECIMAL(6,3) NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_galakras_stats` (`entry`, `health`, `melee_modifier`) VALUES
    (72249, 32000000, 0.650), -- Galakras
    (72355,  4500000, 0.350), -- High Enforcer Thranok
    (72958,   800000, 0.180), -- Dragonmaw Tidal Shaman
    (72942,   550000, 0.200), -- Dragonmaw Flagbearer
    (72941,   500000, 0.180), -- Dragonmaw Grunt
    (73088,   150000, 0.100), -- Dragonmaw War Banner
    (73094,   150000, 0.100); -- Healing Tide Totem

UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_galakras_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = tuning.`health` * 1.00000000 /
        ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`),
    npc.`DamageModifier` = tuning.`melee_modifier`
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
        ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`),
    mode_stats.`DamageModifier` = tuning.`melee_modifier`
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

-- Flex loads absolute health from this table before the encounter begins.
UPDATE `creature_scaling` AS flex_stats
JOIN `solo_galakras_stats` AS tuning ON tuning.`entry` = flex_stats.`entry`
SET flex_stats.`health` = tuning.`health`
WHERE tuning.`entry` IN (72249, 72355, 72941, 72942, 73088);

DELETE FROM `spell_script_names` WHERE
    (`spell_id` = 147043 AND `ScriptName` = 'spell_galakras_solo_pulsing_flames')
 OR (`spell_id` IN (146848, 147820) AND `ScriptName` = 'spell_galakras_solo_wave_damage');

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (147043, 'spell_galakras_solo_pulsing_flames'),
    (146848, 'spell_galakras_solo_wave_damage'),
    (147820, 'spell_galakras_solo_wave_damage');

DROP TEMPORARY TABLE `solo_galakras_stats`;
COMMIT;
