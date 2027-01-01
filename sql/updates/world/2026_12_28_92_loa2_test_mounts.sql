-- Mount holders for the two custom 5.4.8 spells. Run this in the world database.
-- Client and server need the matching CreatureDisplayInfo and CreatureModelData DBCs.
START TRANSACTION;

INSERT INTO `creature_template` (`entry`, `name`, `minlevel`, `maxlevel`, `exp`, `faction`,
    `speed_walk`, `speed_run`, `scale`, `unit_class`, `VehicleId`, `type`, `VerifiedBuild`)
VALUES
    (990610, 'Crimson Gladiator Drake', 1, 1, 4, 35, 1.0, 1.14286, 1.0, 1, 0, 2, 18414),
    (990611, 'Fire Dreamowl', 1, 1, 4, 35, 1.0, 1.14286, 1.0, 1, 0, 1, 18414)
ON DUPLICATE KEY UPDATE `name` = IF(`name` = VALUES(`name`), `name`, NULL);

INSERT INTO `creature_model_info` (`modelid`, `bounding_radius`, `combat_reach`, `gender`, `modelid_other_gender`)
VALUES
    (65070, 0.62, 1.5, 2, 0),
    (65071, 0.62, 1.5, 2, 0)
ON DUPLICATE KEY UPDATE `modelid` = VALUES(`modelid`);

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES
    (990610, 0, 65070, 1.0, 1.0, 18414),
    (990611, 0, 65071, 1.0, 1.0, 18414)
ON DUPLICATE KEY UPDATE `CreatureID` = VALUES(`CreatureID`);

COMMIT;
