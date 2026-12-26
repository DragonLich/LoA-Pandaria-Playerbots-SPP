-- Use the standard one-hand weapon DPS table for Rik'kal's Bloody Scalpel.
UPDATE `item_template`
SET `FlagsExtra` = `FlagsExtra` & ~512
WHERE `entry` = 105627;
