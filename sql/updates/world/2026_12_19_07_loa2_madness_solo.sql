START TRANSACTION;

UPDATE `creature_template` AS creature
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = creature.`unit_class`
SET creature.`exp` = 4
WHERE creature.`entry` IN (56173, 57962, 56167, 56846, 56168, 56471, 56262, 57479, 56263, 56724, 56710, 57798)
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
    SELECT 56173 AS `entry`, 64000000 AS `hp_10n`, 100000000 AS `hp_10h`, 0 AS `melee_10n`, 0 AS `melee_10h`
    UNION ALL SELECT 57962, 64000000, 100000000, 0, 0  -- Head inherits the remaining health from Deathwing.
    UNION ALL SELECT 56167, 5800000, 10500000, 0, 0
    UNION ALL SELECT 56846, 5800000, 10500000, 0, 0
    UNION ALL SELECT 56168, 5800000, 10500000, 0, 0
    UNION ALL SELECT 56471, 2200000, 4000000, 22000, 32000  -- Mutated Corruption
    UNION ALL SELECT 56262, 1000000, 1600000, 0, 0         -- Elementium Bolt
    UNION ALL SELECT 57479, 1300000, 1800000, 0, 0         -- Corrupting Parasite
    UNION ALL SELECT 56263, 360000, 620000, 2500, 4000     -- Regenerative Blood
    UNION ALL SELECT 56724, 950000, 1600000, 0, 0          -- Elementium Fragment
    UNION ALL SELECT 56710, 1700000, 2500000, 18000, 26000  -- Elementium Terror
    UNION ALL SELECT 57798, 350000, 450000, 0, 0           -- Congealing Blood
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

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (105723, 'spell_madness_of_deathwing_elementium_blast'),
    (106548, 'spell_madness_of_deathwing_agonizing_pain'),
    (108649, 'spell_madness_of_deathwing_corrupting_parasite_aura'),
    (108813, 'spell_madness_of_deathwing_unstable_corruption'),
    (106843, 'spell_madness_of_deathwing_corrupted_blood_stacker'),
    (106464, 'spell_madness_of_deathwing_dream'),
    (106385, 'spell_madness_of_deathwing_solo_damage'),
    (106791, 'spell_madness_of_deathwing_solo_damage'),
    (106835, 'spell_madness_of_deathwing_solo_damage');

COMMIT;
