-- Dragon Soul: Ultraxion for 10N and 10H. Apply after the level-93 MoP boss stats update.
-- Melee caps are unbuffed maximum swings before target mitigation.
START TRANSACTION;

UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = difficulty.`level_max` AND stats.`class` = creature.`unit_class`
SET difficulty.`health_mod` = CASE difficulty.`difficulty`
        WHEN 'RAID_10MAN_NORMAL' THEN 40000000.0
        ELSE 60000000.0
    END / stats.`basehp4`,
    difficulty.`DamageModifier` = CASE difficulty.`difficulty`
        WHEN 'RAID_10MAN_NORMAL' THEN 24000.0
        ELSE 32000.0
    END / (
        (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
        * (COALESCE(NULLIF(creature.`BaseAttackTime`, 0), 2000) / 1000.0)
    )
WHERE difficulty.`id` = 55294
    AND difficulty.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
    AND difficulty.`level_min` = 93 AND difficulty.`level_max` = 93
    AND creature.`exp` = 4
    AND stats.`basehp4` > 1
    AND stats.`damage_exp4` > 0;

-- Keep the existing bindings. The new Hour script loads only in the solo encounter.
INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (106371, 'spell_ultraxion_solo_hour'),
    (106108, 'spell_ultraxion_heroic_will');

COMMIT;
