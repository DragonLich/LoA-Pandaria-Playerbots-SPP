-- Register the Tracking Laser's ground marker and display.
START TRANSACTION;

INSERT INTO `creature_template`
    (`entry`, `name`, `minlevel`, `maxlevel`, `exp`, `faction`, `unit_class`, `type`, `flags_extra`)
SELECT 900716, 'Iron Juggernaut Tracking Laser Marker', 93, 93, 4, 35, 1, 10, 0
WHERE NOT EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = 900716);

INSERT INTO `creature_template_model`
    (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
SELECT 900716, 0, 65146, 1, 1, 18414
WHERE EXISTS (SELECT 1 FROM `creature_template` WHERE `entry` = 900716 AND `name` = 'Iron Juggernaut Tracking Laser Marker')
    AND NOT EXISTS (SELECT 1 FROM `creature_template_model` WHERE `CreatureID` = 900716 AND `Idx` = 0);

INSERT INTO `creature_model_info`
    (`modelid`, `bounding_radius`, `combat_reach`, `gender`, `modelid_other_gender`)
SELECT 65146, 0.25, 0.25, 2, 0
WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `modelid` = 65146);

COMMIT;
