-- Dragon Soul: Warmaster Blackhorn and Goriona, level 93 MoP stats for 10N and 10H.
-- The solo script uses Blackhorn's health for the shared pool.
-- Melee targets are unmitigated main-hand maxima before Vengeance and other modifiers.
START TRANSACTION;

UPDATE `creature_template` AS creature
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = creature.`unit_class`
SET creature.`exp` = 4
WHERE creature.`entry` IN (56427, 56781)
  AND stats.`basehp4` > 1
  AND stats.`damage_exp4` > 0;

INSERT INTO `creature_template_difficulty`
    (`id`, `difficulty`, `health_mod`, `DamageModifier`, `level_min`, `level_max`)
SELECT creature.`entry`, modes.`difficulty`,
       modes.`health` * 1e0 / stats.`basehp4`,
       CASE creature.`entry`
           WHEN 56427 THEN modes.`blackhorn_melee`
           ELSE modes.`goriona_melee`
       END / (
           (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
           * (COALESCE(NULLIF(creature.`BaseAttackTime`, 0), 2000) / 1000.0)
       ),
       93, 93
FROM `creature_template` AS creature
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = creature.`unit_class`
CROSS JOIN (
    SELECT 'RAID_10MAN_NORMAL' AS `difficulty`, 48000000 AS `health`,
           24000 AS `blackhorn_melee`, 12000 AS `goriona_melee`
    UNION ALL SELECT 'RAID_10MAN_HEROIC', 70000000, 32000, 16000
) AS modes
WHERE creature.`entry` IN (56427, 56781)
  AND creature.`exp` = 4
  AND stats.`basehp4` > 1
  AND stats.`damage_exp4` > 0
ON DUPLICATE KEY UPDATE
    `health_mod` = VALUES(`health_mod`),
    `DamageModifier` = VALUES(`DamageModifier`),
    `level_min` = VALUES(`level_min`),
    `level_max` = VALUES(`level_max`);

COMMIT;
