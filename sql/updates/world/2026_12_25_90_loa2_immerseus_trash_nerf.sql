-- Solo Pools of Power trash. HP caps assume Rate.Creature.*.HP = 1.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_pools_of_power_trash`;
CREATE TEMPORARY TABLE `solo_pools_of_power_trash` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `health_cap` INT UNSIGNED NOT NULL,
    `melee_modifier_cap` DECIMAL(6,3) NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_pools_of_power_trash` (`entry`, `health_cap`, `melee_modifier_cap`)
VALUES
    (73191, 250000, 0.300), -- Aqueous Defender
    (73342, 120000, 0.200), -- Fallen Pool Tender
    (73349,  90000, 0.200), -- Tormented Initiate
    -- Lesser Sha Puddle
    (73197,  35000, 0.100);

-- Apply the caps to base and linked difficulty templates.
UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_pools_of_power_trash` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = LEAST(npc.`Health_mod`, tuning.`health_cap` * 1.00000000 /
        GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                        stats.`basehp2`, stats.`basehp3`, stats.`basehp4`))),
    npc.`DamageModifier` = LEAST(npc.`DamageModifier`, tuning.`melee_modifier_cap`)
WHERE npc.`exp` BETWEEN 0 AND 4;

-- Existing difficulty overrides take precedence over the base stats.
UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS npc ON npc.`entry` = mode_stats.`id`
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_pools_of_power_trash` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(mode_stats.`level_min`, mode_stats.`level_max`)
SET mode_stats.`health_mod` = LEAST(mode_stats.`health_mod`, tuning.`health_cap` * 1.00000000 /
        GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                        stats.`basehp2`, stats.`basehp3`, stats.`basehp4`))),
    mode_stats.`DamageModifier` = LEAST(mode_stats.`DamageModifier`, tuning.`melee_modifier_cap`)
WHERE npc.`exp` BETWEEN 0 AND 4;

DROP TEMPORARY TABLE `solo_pools_of_power_trash`;
COMMIT;
