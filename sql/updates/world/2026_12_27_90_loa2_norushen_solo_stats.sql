-- Siege of Orgrimmar, solo Norushen and the trash on the way from the Fallen Protectors.
-- HP targets assume standard creature HP rates and no additional instance scaling.
-- DamageModifier affects melee swings. Encounter spells are tuned in the script and DBC.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_norushen_stats`;
CREATE TEMPORARY TABLE `solo_norushen_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `health` INT UNSIGNED NOT NULL,
    `melee_modifier` DECIMAL(6,3) NOT NULL,
    `use_caps` BOOLEAN NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_norushen_stats` (`entry`, `health`, `melee_modifier`, `use_caps`) VALUES
    (72276, 24000000, 1.000, FALSE), -- Amalgam of Corruption
    (72655,   100000, 0.150, TRUE),  -- Fragment of Pride
    (72658,   280000, 0.220, TRUE),  -- Amalgamated Hubris
    (72662,   450000, 0.250, TRUE),  -- Vanity
    -- Zeal
    (72661,   700000, 0.350, TRUE);

-- Some world databases omit Arrogance. Match only a template actually spawned in this raid.
INSERT INTO `solo_norushen_stats` (`entry`, `health`, `melee_modifier`, `use_caps`)
SELECT npc.`entry`, 450000, 0.250, TRUE
FROM `creature_template` AS npc
WHERE npc.`name` = 'Arrogance'
  AND EXISTS (SELECT 1 FROM `creature` AS spawn WHERE spawn.`id` = npc.`entry` AND spawn.`map` = 1136);

-- Normalize HP against the base stats at the upper end of each creature's existing level range.
UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_norushen_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = CASE WHEN tuning.`use_caps`
        THEN LEAST(npc.`Health_mod`, tuning.`health` * 1.00000000 /
            ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`))
        ELSE tuning.`health` * 1.00000000 /
            ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)
    END,
    npc.`DamageModifier` = CASE WHEN tuning.`use_caps`
        THEN LEAST(npc.`DamageModifier`, tuning.`melee_modifier`)
        ELSE tuning.`melee_modifier`
    END
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

-- Existing difficulty overrides take precedence over the base template.
UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS npc ON npc.`entry` = mode_stats.`id`
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`, base_npc.`difficulty_entry_2`,
                       base_npc.`difficulty_entry_3`, base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_norushen_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(mode_stats.`level_min`, mode_stats.`level_max`)
SET mode_stats.`health_mod` = CASE WHEN tuning.`use_caps`
        THEN LEAST(mode_stats.`health_mod`, tuning.`health` * 1.00000000 /
            ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`))
        ELSE tuning.`health` * 1.00000000 /
            ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)
    END,
    mode_stats.`DamageModifier` = CASE WHEN tuning.`use_caps`
        THEN LEAST(mode_stats.`DamageModifier`, tuning.`melee_modifier`)
        ELSE tuning.`melee_modifier`
    END
WHERE ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`, stats.`basehp2`, stats.`basehp3`, stats.`basehp4`) > 1;

DROP TEMPORARY TABLE `solo_norushen_stats`;
COMMIT;
