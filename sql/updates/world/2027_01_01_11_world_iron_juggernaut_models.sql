-- Register the Flame Vents marker and its six display models.
START TRANSACTION;

INSERT INTO `creature_template`
    (`entry`, `name`, `minlevel`, `maxlevel`, `exp`, `faction`, `unit_class`, `type`, `flags_extra`)
SELECT 900715, 'Iron Juggernaut Frontal Marker', 93, 93, 4, 35, 1, 10, 0
WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = 900715);

INSERT INTO `creature_template_model`
    (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
SELECT 900715, 0, 65140, 1, 1, 18414
WHERE EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = 900715 AND `name` = 'Iron Juggernaut Frontal Marker')
    AND NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID` = 900715 AND `Idx` = 0);

-- Creature::InitEntry rejects a display without a creature_model_info row.
INSERT INTO `creature_model_info`
    (`modelid`, `bounding_radius`, `combat_reach`, `gender`, `modelid_other_gender`)
SELECT model.`id`, 0.25, 0.25, 2, 0
FROM (
    SELECT 65140 AS `id` UNION ALL SELECT 65141 UNION ALL SELECT 65142
    UNION ALL SELECT 65143 UNION ALL SELECT 65144 UNION ALL SELECT 65145
) AS model
WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `modelid` = model.`id`);

COMMIT;
