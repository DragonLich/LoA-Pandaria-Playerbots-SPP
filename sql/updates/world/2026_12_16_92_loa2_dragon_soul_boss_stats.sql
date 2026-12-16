-- Dragon Soul: level 93 and MoP base stats for the main encounter targets.
-- HP targets assume default creature HP rates and AutoBalance disabled.
CREATE TEMPORARY TABLE `loa2_dragon_soul_boss_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `hp_10n` INT UNSIGNED DEFAULT NULL,
    `hp_10h` INT UNSIGNED NOT NULL,
    `base_hp` INT UNSIGNED NOT NULL,
    CONSTRAINT `loa2_ds_requires_level_93_mop_hp` CHECK (`base_hp` > 1)
);

-- Check the template and its level-93 base stats before changing world data.
INSERT INTO `loa2_dragon_soul_boss_stats` (`entry`, `hp_10n`, `hp_10h`, `base_hp`)
SELECT targets.`entry`, targets.`hp_10n`, targets.`hp_10h`, COALESCE(stats.`basehp4`, 0)
FROM (
    SELECT 55265 AS `entry`, 24000000 AS `hp_10n`, 30000000 AS `hp_10h`  -- Morchok
    UNION ALL SELECT 57773,     NULL, 30000000                             -- Kohcrom (heroic)
    UNION ALL SELECT 55308,  8500000, 13000000                             -- Warlord Zon'ozz
    UNION ALL SELECT 55312,  9000000, 14000000                             -- Yor'sahj
    UNION ALL SELECT 55689,  8000000, 12500000                             -- Hagara
    UNION ALL SELECT 55294, 10000000, 15000000                             -- Ultraxion
    UNION ALL SELECT 56427,  9000000, 14000000                             -- Warmaster Blackhorn
    UNION ALL SELECT 56781,  3000000,  5000000                             -- Goriona
    UNION ALL SELECT 56341,  1400000,  2200000                             -- Burning Tendons, left
    UNION ALL SELECT 56575,  1400000,  2200000                             -- Burning Tendons, right
    UNION ALL SELECT 56173, 24000000, 36000000                             -- Madness, shared HP origin
    UNION ALL SELECT 57962, 24000000, 36000000                             -- Madness, phase two target
    UNION ALL SELECT 56167,  2400000,  3600000                             -- Madness, arm tentacle
    UNION ALL SELECT 56846,  2400000,  3600000                             -- Madness, arm tentacle
    UNION ALL SELECT 56168,  2400000,  3600000                             -- Madness, wing tentacle
) AS targets
LEFT JOIN `creature_template` AS ct ON ct.`entry` = targets.`entry`
LEFT JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = ct.`unit_class`;

START TRANSACTION;

UPDATE `creature_template` AS ct
JOIN `loa2_dragon_soul_boss_stats` AS tuning ON tuning.`entry` = ct.`entry`
SET ct.`exp` = 4
WHERE ct.`exp` <> 4;

UPDATE `creature_template_difficulty` AS diff
JOIN `loa2_dragon_soul_boss_stats` AS tuning ON tuning.`entry` = diff.`id`
SET diff.`level_min` = 93,
    diff.`level_max` = 93,
    diff.`health_mod` = CASE diff.`difficulty`
        WHEN 'RAID_10MAN_NORMAL' THEN tuning.`hp_10n`
        ELSE tuning.`hp_10h`
    END * 1e0 / tuning.`base_hp`
WHERE diff.`difficulty` = 'RAID_10MAN_HEROIC'
   OR (diff.`difficulty` = 'RAID_10MAN_NORMAL' AND tuning.`hp_10n` IS NOT NULL);

-- New heroic rows inherit damage and gold from the normal row if it exists,
-- matching the core's difficulty fallback.
INSERT INTO `creature_template_difficulty`
    (`id`, `difficulty`, `health_mod`, `DamageModifier`, `level_min`, `level_max`, `mingold`, `maxgold`)
SELECT tuning.`entry`, modes.`difficulty`,
       CASE modes.`heroic` WHEN 0 THEN tuning.`hp_10n` ELSE tuning.`hp_10h` END * 1e0 / tuning.`base_hp`,
       CASE WHEN normal_mode.`id` IS NOT NULL THEN normal_mode.`DamageModifier` ELSE ct.`DamageModifier` END,
       93, 93, normal_mode.`mingold`, normal_mode.`maxgold`
FROM `loa2_dragon_soul_boss_stats` AS tuning
JOIN `creature_template` AS ct ON ct.`entry` = tuning.`entry`
CROSS JOIN (
    SELECT 'RAID_10MAN_NORMAL' AS `difficulty`, 0 AS `heroic`
    UNION ALL SELECT 'RAID_10MAN_HEROIC', 1
) AS modes
LEFT JOIN `creature_template_difficulty` AS current_mode
    ON current_mode.`id` = tuning.`entry` AND current_mode.`difficulty` = modes.`difficulty`
LEFT JOIN `creature_template_difficulty` AS normal_mode
    ON modes.`heroic` = 1 AND normal_mode.`id` = tuning.`entry`
    AND normal_mode.`difficulty` = 'RAID_10MAN_NORMAL'
WHERE current_mode.`id` IS NULL
  AND (modes.`heroic` = 1 OR tuning.`hp_10n` IS NOT NULL);

COMMIT;
DROP TEMPORARY TABLE `loa2_dragon_soul_boss_stats`;
