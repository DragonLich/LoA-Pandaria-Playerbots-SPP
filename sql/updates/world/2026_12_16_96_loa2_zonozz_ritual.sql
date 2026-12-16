-- Zon'ozz (55308): 60M in 10N, 75M in 10H. Encounter Eye (55416): 2M in 10H.
-- Use level-93 MoP base HP. HP targets assume default creature HP rates.
CREATE TEMPORARY TABLE `loa2_zonozz_ritual_stats` (
    `entry` INT UNSIGNED NOT NULL PRIMARY KEY,
    `base_hp` INT UNSIGNED NOT NULL,
    CONSTRAINT `loa2_zonozz_ritual_requires_mop_hp` CHECK (`base_hp` > 1)
);

INSERT INTO `loa2_zonozz_ritual_stats` (`entry`, `base_hp`)
SELECT targets.`entry`, COALESCE(stats.`basehp4`, 0)
FROM (SELECT 55308 AS `entry` UNION ALL SELECT 55416) AS targets
LEFT JOIN `creature_template` AS ct ON ct.`entry` = targets.`entry`
LEFT JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = ct.`unit_class`;

START TRANSACTION;

UPDATE `creature_template` AS ct
JOIN `loa2_zonozz_ritual_stats` AS tuning ON tuning.`entry` = ct.`entry`
SET ct.`exp` = 4;

UPDATE `creature_template_difficulty` AS diff
JOIN `loa2_zonozz_ritual_stats` AS tuning ON tuning.`entry` = diff.`id`
SET diff.`level_min` = 93,
    diff.`level_max` = 93,
    diff.`health_mod` = CASE
        WHEN diff.`id` = 55416 THEN 2000000
        WHEN diff.`difficulty` = 'RAID_10MAN_NORMAL' THEN 60000000
        ELSE 75000000
    END * 1e0 / tuning.`base_hp`
WHERE diff.`difficulty` = 'RAID_10MAN_HEROIC'
   OR (diff.`id` = 55308 AND diff.`difficulty` = 'RAID_10MAN_NORMAL');

-- Update 92 already provides both boss rows. Add the Eye's heroic row if missing.
INSERT INTO `creature_template_difficulty`
    (`id`, `difficulty`, `health_mod`, `DamageModifier`, `level_min`, `level_max`, `mingold`, `maxgold`)
SELECT tuning.`entry`, 'RAID_10MAN_HEROIC', 2000000e0 / tuning.`base_hp`,
       CASE WHEN normal_mode.`id` IS NOT NULL THEN normal_mode.`DamageModifier` ELSE ct.`DamageModifier` END,
       93, 93, normal_mode.`mingold`, normal_mode.`maxgold`
FROM `loa2_zonozz_ritual_stats` AS tuning
JOIN `creature_template` AS ct ON ct.`entry` = tuning.`entry`
LEFT JOIN `creature_template_difficulty` AS normal_mode
    ON normal_mode.`id` = tuning.`entry` AND normal_mode.`difficulty` = 'RAID_10MAN_NORMAL'
LEFT JOIN `creature_template_difficulty` AS heroic_mode
    ON heroic_mode.`id` = tuning.`entry` AND heroic_mode.`difficulty` = 'RAID_10MAN_HEROIC'
WHERE tuning.`entry` = 55416 AND heroic_mode.`id` IS NULL;

COMMIT;
DROP TEMPORARY TABLE `loa2_zonozz_ritual_stats`;
