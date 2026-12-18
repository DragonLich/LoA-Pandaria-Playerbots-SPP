-- Targets are maximum unmitigated auto-attack swings, in effective MoP scaling.
START TRANSACTION;

UPDATE `creature_template_difficulty` AS difficulty
JOIN `creature_template` AS creature ON creature.`entry` = difficulty.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = 93 AND stats.`class` = creature.`unit_class`
SET difficulty.`level_min` = 93,
    difficulty.`level_max` = 93,
    difficulty.`DamageModifier` = CASE difficulty.`difficulty`
        WHEN 'RAID_10MAN_NORMAL' THEN 36000.0
        ELSE 48000.0
    END / (
        (1.5 * stats.`damage_exp4` + stats.`attackpower` / 14.0)
        * (COALESCE(NULLIF(creature.`BaseAttackTime`, 0), 2000) / 1000.0)
    )
WHERE difficulty.`id` = 55294
  AND difficulty.`difficulty` IN ('RAID_10MAN_NORMAL', 'RAID_10MAN_HEROIC')
  AND creature.`exp` = 4
  AND stats.`damage_exp4` > 0;

-- Register the button handler if the prior solo update has not done so.
INSERT IGNORE INTO `spell_script_names` (`spell_id`, `ScriptName`)
VALUES (106108, 'spell_ultraxion_heroic_will');

COMMIT;
