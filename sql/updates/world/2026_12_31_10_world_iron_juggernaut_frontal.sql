-- Filled ground warning for Flame Vents. Apply after the Iron Juggernaut visual update.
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

COMMIT;
