-- Siege of Orgrimmar: solo Immerseus and Pools of Power trash.
-- Target HP assumes Rate.Creature.*.HP = 1. DamageModifier scales auto-attacks.
-- Change the targets below to retune. The trash rows are caps.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_immerseus_stats`;
CREATE TEMPORARY TABLE `solo_immerseus_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `target_health` INT UNSIGNED NOT NULL,
    `damage_mod` DECIMAL(6,3) NOT NULL,
    `cap_only` BOOLEAN NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_immerseus_stats`
    (`entry`, `target_health`, `damage_mod`, `cap_only`)
VALUES
    (71543, 12000000, 1.250, FALSE), -- Immerseus
    (71603,   180000, 0.250, FALSE), -- Sha Puddle (split)
    (73191,   700000, 0.600, TRUE),  -- Aqueous Defender
    (73342,   450000, 0.450, TRUE),  -- Fallen Pool Tender
    (73349,   300000, 0.400, TRUE),  -- Tormented Initiate
    -- Lesser Sha Puddle (trash)
    (73197,   100000, 0.250, TRUE);

-- Apply to the base templates and any linked difficulty templates.
UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_immerseus_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = CASE WHEN tuning.`cap_only` THEN LEAST(
        npc.`Health_mod`, tuning.`target_health` * 1.00000000 /
        GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                        stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)))
    ELSE tuning.`target_health` * 1.00000000 /
        GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                        stats.`basehp2`, stats.`basehp3`, stats.`basehp4`))
    END,
    npc.`DamageModifier` = IF(tuning.`cap_only`,
        LEAST(npc.`DamageModifier`, tuning.`damage_mod`), tuning.`damage_mod`)
WHERE npc.`exp` BETWEEN 0 AND 4;

-- Existing raid-mode rows override the base stats. Keep their level ranges.
UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS npc ON npc.`entry` = mode_stats.`id`
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_immerseus_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(mode_stats.`level_min`, mode_stats.`level_max`)
SET mode_stats.`health_mod` = CASE WHEN tuning.`cap_only` THEN LEAST(
        mode_stats.`health_mod`, tuning.`target_health` * 1.00000000 /
        GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                        stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)))
    ELSE tuning.`target_health` * 1.00000000 /
        GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                        stats.`basehp2`, stats.`basehp3`, stats.`basehp4`))
    END,
    mode_stats.`DamageModifier` = IF(tuning.`cap_only`,
        LEAST(mode_stats.`DamageModifier`, tuning.`damage_mod`), tuning.`damage_mod`)
WHERE npc.`exp` BETWEEN 0 AND 4;

DROP TEMPORARY TABLE `solo_immerseus_stats`;
COMMIT;
