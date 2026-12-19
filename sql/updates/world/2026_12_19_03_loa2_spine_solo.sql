-- Spine of Deathwing: level-93 MoP tuning for 10N and 10H.
-- Melee values are unmitigated maxima at zero stacks of Absorbed Blood.
START TRANSACTION;

UPDATE `creature_template` AS creature
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = creature.`unit_class`
SET creature.`exp` = 4
WHERE creature.`entry` IN (53891, 53889, 53890, 56341, 56575)
  AND stats.`basehp4` > 1
  AND stats.`damage_exp4` > 0;

INSERT INTO `creature_template_difficulty`
    (`id`, `difficulty`, `health_mod`, `DamageModifier`, `level_min`, `level_max`)
SELECT creature.`entry`, modes.`difficulty`,
       IF(modes.`heroic`, tuning.`hp_10h`, tuning.`hp_10n`) * 1e0 / stats.`basehp4`,
       IF(modes.`heroic`, tuning.`melee_10h`, tuning.`melee_10n`) / (
           (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
           * (COALESCE(NULLIF(creature.`BaseAttackTime`, 0), 2000) / 1000.0)
       ),
       93, 93
FROM (
    SELECT 53891 AS `entry`, 650000 AS `hp_10n`, 850000 AS `hp_10h`, 0 AS `melee_10n`, 0 AS `melee_10h`
    UNION ALL SELECT 53889, 220000, 320000, 5000, 7000
    UNION ALL SELECT 53890, 3600000, 5000000, 18000, 24000
    UNION ALL SELECT 56341, 4000000, 4000000, 0, 0
    UNION ALL SELECT 56575, 4000000, 4000000, 0, 0
) AS tuning
JOIN `creature_template` AS creature ON creature.`entry` = tuning.`entry`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = creature.`unit_class`
CROSS JOIN (
    SELECT 'RAID_10MAN_NORMAL' AS `difficulty`, 0 AS `heroic`
    UNION ALL SELECT 'RAID_10MAN_HEROIC', 1
) AS modes
WHERE creature.`exp` = 4
  AND stats.`basehp4` > 1
  AND stats.`damage_exp4` > 0
ON DUPLICATE KEY UPDATE
    `health_mod` = VALUES(`health_mod`),
    `DamageModifier` = VALUES(`DamageModifier`),
    `level_min` = VALUES(`level_min`),
    `level_max` = VALUES(`level_max`);

-- These immunities are controlled by the elemental AI during Pyroblast.
UPDATE `creature_template`
SET `mechanic_immune_mask` = `mechanic_immune_mask` & ~(
    (1 << (2 - 1)) | (1 << (5 - 1)) | (1 << (9 - 1)) | (1 << (12 - 1)) |
    (1 << (13 - 1)) | (1 << (14 - 1)) | (1 << (24 - 1)) | (1 << (30 - 1))
)
WHERE `entry` = 53890;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (105845, 'spell_spine_of_deathwing_nuclear_blast'),
    (105846, 'spell_spine_of_deathwing_nuclear_blast_script'),
    (105241, 'spell_spine_of_deathwing_absorb_blood'),
    (105777, 'spell_spine_of_deathwing_roll_control'),
    (147601, 'spell_spine_of_deathwing_solo_pyroblast');

COMMIT;
