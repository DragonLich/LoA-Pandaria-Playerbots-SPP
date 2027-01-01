-- Lingering Corruption (72791), Sha of Pride trash, Siege of Orgrimmar.
START TRANSACTION;

-- A positive multiplier makes the server round the mob's health up to 1.
UPDATE `creature_template`
SET `Health_mod` = 0.01, `DamageModifier` = 0.5
WHERE `entry` = 72791;

UPDATE `creature_template_difficulty`
SET `health_mod` = 0.01, `DamageModifier` = 0.5
WHERE `id` = 72791;

COMMIT;
