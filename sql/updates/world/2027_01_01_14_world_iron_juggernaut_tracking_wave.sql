-- The tracking marker uses this display while a wave travels along the warning strip.
INSERT INTO `creature_model_info`
    (`modelid`, `bounding_radius`, `combat_reach`, `gender`, `modelid_other_gender`)
SELECT 65147, 0.25, 0.25, 2, 0
WHERE NOT EXISTS (SELECT 1 FROM `creature_model_info` WHERE `modelid` = 65147);
