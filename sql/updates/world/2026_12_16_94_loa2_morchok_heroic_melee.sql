-- Reduce heroic melee relative to the 55k baseline in update 93.
-- Kohcrom's solo AI halves his weapon damage, so a 22k base swing becomes 11k.
UPDATE `creature_template_difficulty` AS diff
JOIN `creature_template` AS ct ON ct.`entry` = diff.`id`
LEFT JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = diff.`level_max` AND stats.`class` = ct.`unit_class`
SET diff.`DamageModifier` = COALESCE(
    CASE diff.`id` WHEN 55265 THEN 44000 ELSE 22000 END / NULLIF(
        (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
        * (COALESCE(NULLIF(ct.`BaseAttackTime`, 0), 2000) / 1000.0),
        0
    ),
    CASE diff.`id` WHEN 55265 THEN 0.8 ELSE 0.4 END
)
WHERE diff.`difficulty` = 'RAID_10MAN_HEROIC'
  AND diff.`id` IN (55265, 57773);
