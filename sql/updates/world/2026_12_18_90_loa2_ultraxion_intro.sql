START TRANSACTION;

UPDATE `creature_template`
SET `name` = 'Ultraxion'
WHERE `entry` = 55294;

UPDATE `creature_template_locale`
SET `Name` = CASE WHEN `locale` = 'ruRU' THEN 'Ультраксион' ELSE 'Ultraxion' END
WHERE `entry` = 55294
  AND (`Name` IS NULL OR LOWER(TRIM(`Name`)) IN ('', 'unknown', 'неизвестно'));

DELETE FROM `creature_text`
WHERE `CreatureID` = 55294 AND `GroupID` = 3 AND `ID` = 0;

INSERT INTO `creature_text`
    (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
    (55294, 3, 0, 'I am the beginning of the end...the shadow which blots out the sun...the bell which tolls your doom...',
     14, 0, 100, 0, 0, 26317, 55320, 3, 'Ultraxion - opening yell');

COMMIT;
