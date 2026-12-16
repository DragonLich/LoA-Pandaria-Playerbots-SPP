-- Tune the maximum unbuffed main-hand swing before mitigation.
-- Core formula: (1.5 * base weapon DPS + attack power / 14) * swing time * modifier.
-- Solo Kohcrom already applies a 50% weapon damage reduction in his encounter script.
UPDATE `creature_template_difficulty` AS diff
JOIN `creature_template` AS ct ON ct.`entry` = diff.`id`
LEFT JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = diff.`level_max` AND stats.`class` = ct.`unit_class`
SET diff.`DamageModifier` = COALESCE(
    CASE diff.`difficulty`
        WHEN 'RAID_10MAN_NORMAL' THEN 35000
        ELSE 55000
    END / NULLIF(
        (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
        * (COALESCE(NULLIF(ct.`BaseAttackTime`, 0), 2000) / 1000.0),
        0
    ),
    1.0
)
WHERE (diff.`id` = 55265 AND diff.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC'))
   OR (diff.`id` = 57773 AND diff.`difficulty` = 'RAID_10MAN_HEROIC');
