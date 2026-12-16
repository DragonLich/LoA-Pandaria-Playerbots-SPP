-- Yor'sahj (55312), 10-player Heroic. Update 92 provides the level and MoP expansion.
-- Target 34M HP and a 48k maximum unbuffed melee swing before mitigation.
UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = difficulty.`level_max` AND stats.`class` = creature.`unit_class`
SET difficulty.`health_mod` = 34000000.0 / stats.`basehp4`,
    difficulty.`DamageModifier` = 48000.0 / (
        (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
        * (COALESCE(NULLIF(creature.`BaseAttackTime`, 0), 2000) / 1000.0)
    )
WHERE difficulty.`id` = 55312
  AND difficulty.`difficulty` = 'RAID_10MAN_HEROIC'
  AND creature.`exp` = 4
  AND stats.`basehp4` > 1
  AND stats.`damage_exp4` > 0;
