-- Sha of Pride (71734), +50% health in every configured difficulty.
-- Apply once to the world database.
START TRANSACTION;

UPDATE `creature_template`
SET `Health_mod` = `Health_mod` * 1.5
WHERE `entry` = 71734;

UPDATE `creature_template_difficulty`
SET `health_mod` = `health_mod` * 1.5
WHERE `id` = 71734;

UPDATE `creature_scaling`
SET `health` = ROUND(`health` * 1.5)
WHERE `entry` = 71734;

COMMIT;
