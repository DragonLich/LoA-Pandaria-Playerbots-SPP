-- World DB for MoP 5.4.8. Item 150003 uses display 150003 in the client tables.
-- Copy the existing heroic bow (Hisek's Reserve Longbow) and its stats.
DROP TEMPORARY TABLE IF EXISTS `loa2_sylvanas_bow_template`;
CREATE TEMPORARY TABLE `loa2_sylvanas_bow_template` LIKE `item_template`;

INSERT INTO `loa2_sylvanas_bow_template`
SELECT *
FROM `item_template`
WHERE `entry` = 105623 AND `class` = 2 AND `subclass` = 2 AND `InventoryType` = 15;

UPDATE `loa2_sylvanas_bow_template`
SET `entry` = 150003, `name` = 'Sylvanas'' Bow', `displayid` = 150003;

INSERT INTO `item_template`
SELECT * FROM `loa2_sylvanas_bow_template`
ON DUPLICATE KEY UPDATE `entry` = `item_template`.`entry`;

DROP TEMPORARY TABLE `loa2_sylvanas_bow_template`;

SELECT `entry`, `name`, `displayid`, `ItemLevel`
FROM `item_template`
WHERE `entry` = 150003;
