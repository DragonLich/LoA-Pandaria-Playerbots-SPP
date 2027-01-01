-- Galakras beach pre-event: reduce autoattack DPS by 25%.
-- Apply once to the world database.
START TRANSACTION;

-- Throw Axe scales with weapon damage. Keep the elite grunt's weapon damage
-- by offsetting the longer attack times with the inverse damage multiplier.
SET @galakras_grunt_swing_factor := COALESCE((
    SELECT `BaseAttackTime` * 1e0 / ROUND(`BaseAttackTime` / 0.75)
    FROM `creature_template`
    WHERE `entry` = 72350 AND `BaseAttackTime` > 0
), 1e0);

UPDATE `creature_template_difficulty`
SET `DamageModifier` = `DamageModifier` * CASE
    WHEN `id` = 72350 THEN @galakras_grunt_swing_factor
    ELSE 0.75
END
WHERE `id` IN (72350, 72351, 72354, 72365, 72367);

UPDATE `creature_template`
SET `DamageModifier` = `DamageModifier` * 0.75
WHERE `entry` IN (72351, 72354, 72365, 72367);

UPDATE `creature_template`
SET `DamageModifier` = `DamageModifier` * @galakras_grunt_swing_factor,
    `BaseAttackTime` = ROUND(`BaseAttackTime` / @galakras_grunt_swing_factor),
    `RangeAttackTime` = ROUND(`RangeAttackTime` / @galakras_grunt_swing_factor)
WHERE `entry` = 72350;

COMMIT;
