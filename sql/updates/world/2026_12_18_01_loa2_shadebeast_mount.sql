-- Shadebeast Mount. World database, for the matching 5.4.8 DBC files.
-- CreatureModelData ID 19000, CreatureDisplayInfo ID 60000, creature entry 900501.
START TRANSACTION;

-- Model info for the new DisplayID.
INSERT INTO `creature_model_info`
    (`modelid`, `bounding_radius`, `combat_reach`, `gender`, `modelid_other_gender`)
VALUES (60000, 0.61, 1.5, 2, 0);

-- Neutral mount template. Mount speed and flight are configured by its future spell.
INSERT INTO `creature_template`
    (`entry`, `name`, `femaleName`, `subname`, `IconName`, `minlevel`, `maxlevel`,
     `exp`, `faction`, `speed_walk`, `speed_run`, `scale`, `rank`, `unit_class`, `type`,
     `BaseAttackTime`, `RangeAttackTime`, `npcflag`, `npcflag2`, `unit_flags`, `unit_flags2`,
     `VehicleId`, `AIName`, `MovementType`, `Health_mod`, `Mana_mod`, `Armor_mod`,
     `DamageModifier`, `RegenHealth`, `ScriptName`, `VerifiedBuild`)
VALUES
    (900501, 'Shadebeast Mount', '', '', '', 1, 1,
     0, 35, 1, 1.14286, 1, 0, 1, 1,
     2000, 2000, 0, 0, 0, 0,
     0, '', 0, 1, 1, 1,
     1, 1, '', 0);

-- LoA stores a template's display separately from creature_template.
INSERT INTO `creature_template_model`
    (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES (900501, 0, 60000, 1, 1, 0);

COMMIT;
