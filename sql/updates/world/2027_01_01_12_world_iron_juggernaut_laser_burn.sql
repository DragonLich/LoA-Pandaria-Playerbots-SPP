-- The tail gun is summoned on reset. Its addon aura casts Laser Burn even out of combat.
UPDATE `creature_template_addon`
SET `auras` = TRIM(REPLACE(CONCAT(' ', TRIM(`auras`), ' '), ' 144456 ', ' '))
WHERE `entry` = 71914
  AND CONCAT(' ', TRIM(`auras`), ' ') LIKE '% 144456 %';
