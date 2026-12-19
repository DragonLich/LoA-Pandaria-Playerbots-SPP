-- Dragon Soul: reduce the Blackhorn and Goriona shared-health target by 20%.
UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = difficulty.`level_max` AND stats.`class` = creature.`unit_class`
SET difficulty.`health_mod` = CASE difficulty.`difficulty`
    WHEN 'RAID_10MAN_NORMAL' THEN 38400000e0
    ELSE 56000000e0
END / stats.`basehp4`
WHERE difficulty.`id` IN (56427, 56781)
  AND difficulty.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
  AND creature.`exp` = 4
  AND stats.`basehp4` > 1;
