-- Warlord Zon'ozz (55308), 10-player modes. Update 92 supplies level 93 and exp 4.
-- The heroic opening swing has room for Focused Anger to increase it.
UPDATE `creature_template_difficulty` AS diff
JOIN `creature_template` AS ct ON ct.`entry` = diff.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = diff.`level_max` AND stats.`class` = ct.`unit_class`
SET diff.`health_mod` = CASE diff.`difficulty`
        WHEN 'RAID_10MAN_NORMAL' THEN 24000000
        ELSE 30000000
    END * 1e0 / stats.`basehp4`,
    diff.`DamageModifier` = COALESCE(
        CASE diff.`difficulty`
            WHEN 'RAID_10MAN_NORMAL' THEN 28000
            ELSE 26000
        END / NULLIF(
            (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
            * (COALESCE(NULLIF(ct.`BaseAttackTime`, 0), 2000) / 1000.0),
            0
        ),
        1.0
    )
WHERE diff.`id` = 55308
  AND diff.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
  AND stats.`basehp4` > 1;
