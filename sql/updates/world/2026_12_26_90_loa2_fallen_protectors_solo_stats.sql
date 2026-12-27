-- Siege of Orgrimmar, solo Fallen Protectors.
-- Target HP assumes Rate.Creature.*.HP = 1. DamageModifier scales auto-attacks.
-- Spell damage is tuned separately in SpellEffect.dbc.
START TRANSACTION;

DROP TEMPORARY TABLE IF EXISTS `solo_protectors_stats`;
CREATE TEMPORARY TABLE `solo_protectors_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `target_health` INT UNSIGNED NOT NULL,
    `damage_mod` DECIMAL(6,3) NOT NULL
) ENGINE=InnoDB;

INSERT INTO `solo_protectors_stats`
    (`entry`, `target_health`, `damage_mod`)
VALUES
    -- Rook Stonetoe
    (71475, 12600000, 0.650),
    -- He Softfoot
    (71479, 11550000, 0.600),
    -- Sun Tenderheart
    (71480, 10500000, 0.250),
    -- Embodied Misery
    (71476,  1500000, 0.450),
    -- Embodied Sorrow
    (71481,  1500000, 0.350),
    -- Embodied Gloom
    (71477,  1500000, 0.350),
    -- Embodied Anguish
    (71478,  2500000, 0.500),
    -- Embodied Despair
    (71474,  1800000, 0.250),
    -- Embodied Desperation
    (71482,  1800000, 0.250),
    -- Despair Spawn
    (71712,   600000, 0.200),
    -- Desperation Spawn
    (71993,   600000, 0.200);

-- Apply to the base templates and any linked difficulty templates.
UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_protectors_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(npc.`minlevel`, npc.`maxlevel`)
SET npc.`Health_mod` = tuning.`target_health` * 1.00000000 /
    GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                    stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)),
    npc.`DamageModifier` = tuning.`damage_mod`
WHERE npc.`exp` BETWEEN 0 AND 4;

-- Existing raid-mode rows override the base stats. Keep their level ranges.
UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS npc ON npc.`entry` = mode_stats.`id`
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
JOIN `solo_protectors_stats` AS tuning ON tuning.`entry` = base_npc.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`class` = npc.`unit_class`
    AND stats.`level` = GREATEST(mode_stats.`level_min`, mode_stats.`level_max`)
SET mode_stats.`health_mod` = tuning.`target_health` * 1.00000000 /
    GREATEST(1, ELT(npc.`exp` + 1, stats.`basehp0`, stats.`basehp1`,
                    stats.`basehp2`, stats.`basehp3`, stats.`basehp4`)),
    mode_stats.`DamageModifier` = tuning.`damage_mod`
WHERE npc.`exp` BETWEEN 0 AND 4;

DROP TEMPORARY TABLE `solo_protectors_stats`;
COMMIT;
