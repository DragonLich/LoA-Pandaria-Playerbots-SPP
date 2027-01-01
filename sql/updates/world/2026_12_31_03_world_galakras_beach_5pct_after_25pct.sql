-- Use once if 2026_12_31_02_world_galakras_beach_autoattacks.sql was applied.
START TRANSACTION;

-- Recover the inverse of the elite grunt's previous swing-time increase.
SET @galakras_previous_grunt_factor := COALESCE((
    SELECT ROUND(`BaseAttackTime` * 0.75) * 1e0 / `BaseAttackTime`
    FROM `creature_template`
    WHERE `entry` = 72350 AND `BaseAttackTime` > 0
), 1e0);

UPDATE `creature_template_difficulty`
SET `DamageModifier` = `DamageModifier` * CASE
    WHEN `id` = 72350 THEN 0.05 / @galakras_previous_grunt_factor
    ELSE 0.05e0 / 0.75
END
WHERE `id` IN (72350, 72351, 72354, 72365, 72367);

UPDATE `creature_template`
SET `DamageModifier` = `DamageModifier` * (0.05e0 / 0.75)
WHERE `entry` IN (72351, 72354, 72365, 72367);

UPDATE `creature_template`
SET `DamageModifier` = `DamageModifier` * (0.05 / @galakras_previous_grunt_factor),
    `BaseAttackTime` = ROUND(`BaseAttackTime` * @galakras_previous_grunt_factor),
    `RangeAttackTime` = ROUND(`RangeAttackTime` * @galakras_previous_grunt_factor)
WHERE `entry` = 72350;

COMMIT;
