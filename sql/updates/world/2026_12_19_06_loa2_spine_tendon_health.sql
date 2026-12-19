START TRANSACTION;

UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = difficulty.`level_max` AND stats.`class` = creature.`unit_class`
SET difficulty.`health_mod` = 4800000e0 / stats.`basehp4`
WHERE difficulty.`id` IN (56341, 56575)
  AND difficulty.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
  AND creature.`exp` = 4
  AND stats.`basehp4` > 1;

DELETE FROM `spell_script_names`
WHERE `spell_id` = 147601 AND `ScriptName` = 'spell_spine_of_deathwing_solo_pyroblast';

COMMIT;
