-- Spine of Deathwing: raise tentacle and blood HP and reduce blood melee to 25%.
START TRANSACTION;

UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = difficulty.`level_max` AND stats.`class` = creature.`unit_class`
SET difficulty.`health_mod` = CASE difficulty.`id`
        WHEN 53891 THEN IF(difficulty.`difficulty` = 'RAID_10MAN_NORMAL', 2275000e0, 2975000e0)
        ELSE IF(difficulty.`difficulty` = 'RAID_10MAN_NORMAL', 550000e0, 800000e0)
    END / stats.`basehp4`,
    difficulty.`DamageModifier` = CASE difficulty.`id`
        WHEN 53889 THEN IF(difficulty.`difficulty` = 'RAID_10MAN_NORMAL', 1250e0, 1750e0) / (
            (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
            * (COALESCE(NULLIF(creature.`BaseAttackTime`, 0), 2000) / 1000.0)
        )
        ELSE difficulty.`DamageModifier`
    END
WHERE difficulty.`id` IN (53891, 53889)
  AND difficulty.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
  AND creature.`exp` = 4
  AND stats.`basehp4` > 1
  AND stats.`damage_exp4` > 0;

INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (105219, 'spell_spine_of_deathwing_solo_blood_burst');

COMMIT;
