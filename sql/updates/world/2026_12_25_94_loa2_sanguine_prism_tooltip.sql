-- Install only with the Sanguine Prism equip spell (175582).
START TRANSACTION;

UPDATE `item_template`
SET `description` = '',
    `spellid_1` = 175582,
    `spelltrigger_1` = 1,
    `spellcharges_1` = 0,
    `spellcooldown_1` = -1,
    `spellcategory_1` = 0,
    `spellcategorycooldown_1` = -1
WHERE `entry` = 900582 AND `name` = 'Sanguine Prism';

UPDATE `hotfix_data`
SET `hotfixDate` = CURRENT_TIMESTAMP
WHERE `entry` = 900582 AND `type` = 2442913102;

INSERT INTO `hotfix_data` (`entry`, `type`, `hotfixDate`)
SELECT item.`entry`, 2442913102, CURRENT_TIMESTAMP
FROM `item_template` AS item
WHERE item.`entry` = 900582 AND item.`name` = 'Sanguine Prism'
  AND NOT EXISTS (
      SELECT 1 FROM `hotfix_data` AS h
      WHERE h.`entry` = item.`entry` AND h.`type` = 2442913102
  );

COMMIT;
