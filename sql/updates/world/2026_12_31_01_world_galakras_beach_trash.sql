-- Reduce the health of the six Galakras beach pre-event entries by 30%.
-- Apply once to the world database.
START TRANSACTION;

UPDATE `creature_template`
SET `Health_mod` = `Health_mod` * 0.01
WHERE `entry` IN (72350, 72351, 72354, 72358, 72365, 72367);

UPDATE `creature_template_difficulty`
SET `health_mod` = `health_mod` * 0.01
WHERE `id` IN (72350, 72351, 72354, 72358, 72365, 72367);

UPDATE `creature_scaling`
SET `health` = GREATEST(1, ROUND(`health` * 0.01))
WHERE `entry` IN (72350, 72351, 72354, 72358, 72365, 72367)
  AND `health` > 0;

COMMIT;
