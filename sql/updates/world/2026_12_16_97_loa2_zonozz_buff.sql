START TRANSACTION;

-- Око Го’рата: +300% HP
UPDATE `world`.`creature_template_difficulty`
SET `health_mod` = `health_mod` * 4
WHERE `id` = 55416
  AND `difficulty` = 'RAID_10MAN_HEROIC';

-- Зон’озз: +20% HP, +15% к урону автоатак
UPDATE `world`.`creature_template_difficulty`
SET `health_mod` = `health_mod` * 1.20,
    `DamageModifier` = `DamageModifier` * 1.15
WHERE `id` = 55308
  AND `difficulty` = 'RAID_10MAN_HEROIC';

COMMIT;