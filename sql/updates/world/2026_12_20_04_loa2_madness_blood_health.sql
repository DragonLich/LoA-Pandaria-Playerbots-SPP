-- Regenerative Blood at 70% of the previous 360000 / 620000 health tuning.
UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = difficulty.`level_min` AND stats.`class` = creature.`unit_class`
SET difficulty.`health_mod` = IF(difficulty.`difficulty` = 'RAID_10MAN_HEROIC', 434000, 252000) * 1e0 / stats.`basehp4`
WHERE difficulty.`id` = 56263
  AND difficulty.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
  AND creature.`exp` = 4
  AND stats.`basehp4` > 1;
