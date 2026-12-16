START TRANSACTION;

-- Fill missing templates from the other appearances of the same NPCs.
CREATE TEMPORARY TABLE `loa2_opening_template` LIKE `creature_template`;
INSERT INTO `loa2_opening_template`
SELECT original.*
FROM `creature_template` AS original
LEFT JOIN `creature_template` AS raid ON raid.`entry` = IF(original.`entry` = 27575, 55476, 57684)
WHERE original.`entry` IN (27575, 57682) AND raid.`entry` IS NULL;

UPDATE `loa2_opening_template`
SET `name` = IF(`entry` = 27575, 'Lord Afrasastrasz', 'Image of Tyrygosa'),
    `entry` = IF(`entry` = 27575, 55476, 57684),
    `minlevel` = 85, `maxlevel` = 85, `exp` = 3,
    `npcflag` = 0, `npcflag2` = 0, `gossip_menu_id` = 0, `MovementType` = 0,
    `lootid` = 0, `pickpocketloot` = 0, `skinloot` = 0, `mingold` = 0, `maxgold` = 0,
    `AIName` = '', `ScriptName` = '';

INSERT INTO `creature_template` SELECT * FROM `loa2_opening_template`;
DROP TEMPORARY TABLE `loa2_opening_template`;

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
SELECT raid.`entry`, model.`Idx`, model.`CreatureDisplayID`, model.`DisplayScale`, model.`Probability`, 0
FROM `creature_template` AS raid
JOIN `creature_template_model` AS model ON model.`CreatureID` = IF(raid.`entry` = 55476, 27575, 57682)
WHERE raid.`entry` IN (55476, 57684)
  AND NOT EXISTS (SELECT 1 FROM `creature_template_model` AS existing WHERE existing.`CreatureID` = raid.`entry`);

-- Dragon Soul opening dialogue; use the existing localized broadcast_text.
DELETE FROM `creature_text`
WHERE (`CreatureID`, `GroupID`, `ID`) IN (
    (55265, 70, 0), (55476, 70, 0), (55476, 71, 0), (55476, 72, 0), (57684, 70, 0), (57684, 71, 0)
);

INSERT INTO `creature_text`
    (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
    (55265, 70, 0, '', 14, 0, 100, 0, 0, 26282, 56455, 3, 'Morchok - opening threat'),
    (55476, 70, 0, '', 14, 0, 100, 0, 0, 26531, 56269, 3, 'Lord Afrasastrasz - opening order'),
    (55476, 71, 0, '', 14, 0, 100, 0, 0, 26532, 56270, 3, 'Lord Afrasastrasz - push to the temple'),
    (55476, 72, 0, '', 14, 0, 100, 0, 0, 26535, 56312, 3, 'Lord Afrasastrasz - Morchok defeated'),
    (57684, 70, 0, '', 14, 0, 100, 0, 0, 26305, 56366, 3, 'Image of Tyrygosa - defenses breached'),
    (57684, 71, 0, '', 14, 0, 100, 0, 0, 26306, 56740, 3, 'Image of Tyrygosa - warning');

-- Proving Your Worth starts and ends with the Dragon Soul commander.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` = 55476;

INSERT INTO `creature_queststarter` (`id`, `quest`)
SELECT giver.`entry`, q.`ID`
FROM `creature_template` AS giver
JOIN `quest_template` AS q ON q.`ID` IN (29801, 29802)
WHERE giver.`entry` = 55476
  AND NOT EXISTS (SELECT 1 FROM `creature_queststarter` AS link WHERE link.`id` = giver.`entry` AND link.`quest` = q.`ID`);

INSERT INTO `creature_questender` (`id`, `quest`)
SELECT giver.`entry`, q.`ID`
FROM `creature_template` AS giver
JOIN `quest_template` AS q ON q.`ID` = 29801
WHERE giver.`entry` = 55476
  AND NOT EXISTS (SELECT 1 FROM `creature_questender` AS link WHERE link.`id` = giver.`entry` AND link.`quest` = q.`ID`);

UPDATE `quest_objective`
SET `Type` = 1, `ObjectID` = 74246, `Amount` = 1
WHERE `QuestID` = 29801 AND `ID` = 264644;

INSERT INTO `quest_objective` (`QuestID`, `ID`, `Type`, `Index`, `ObjectID`, `Amount`, `Flags`, `Description`)
SELECT q.`ID`, 264644, 1, 0, 74246, 1, 0, ''
FROM `quest_template` AS q
WHERE q.`ID` = 29801
  AND NOT EXISTS (SELECT 1 FROM `quest_objective` AS obj WHERE obj.`QuestID` = q.`ID` OR obj.`ID` = 264644);

UPDATE `quest_template_addon` SET `AllowableClasses` = 8 WHERE `ID` = 29801;
UPDATE `quest_template_addon` SET `PrevQuestID` = 29801 WHERE `ID` = 29802 AND `PrevQuestID` = 0;

INSERT INTO `quest_template_addon`
    (`ID`, `MaxLevel`, `AllowableClasses`, `SourceSpellID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`, `RewardMailTemplateID`, `RewardMailDelay`,
     `RequiredSkillID`, `RequiredSkillPoints`, `RequiredMinRepFaction`, `RequiredMaxRepFaction`, `RequiredMinRepValue`, `RequiredMaxRepValue`,
     `ProvidedItemCount`, `SpecialFlags`, `ScriptName`)
SELECT q.`ID`, 0, 8, 0, IF(q.`ID` = 29802, 29801, 0), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ''
FROM `quest_template` AS q
WHERE q.`ID` IN (29801, 29802)
  AND NOT EXISTS (SELECT 1 FROM `quest_template_addon` AS addon WHERE addon.`ID` = q.`ID`);

-- Keep the existing pocket loot ID if it is specific to Hagara.
-- Never add a quest item to a table shared by another creature template.
SET @hagara_pocket = (
    SELECT IF(`pickpocketloot` = 0, `entry`, `pickpocketloot`)
    FROM `creature_template` WHERE `entry` = 55689
);
SET @hagara_pocket = IF(EXISTS (
    SELECT 1 FROM `creature_template` WHERE `pickpocketloot` = @hagara_pocket AND `entry` <> 55689
), NULL, @hagara_pocket);

UPDATE `creature_template` SET `pickpocketloot` = @hagara_pocket
WHERE `entry` = 55689 AND `pickpocketloot` = 0 AND @hagara_pocket IS NOT NULL;

DELETE FROM `pickpocketing_loot_template` WHERE `entry` = @hagara_pocket AND `item` = 74246;
INSERT INTO `pickpocketing_loot_template` (`entry`, `item`, `ChanceOrQuestChance`, `lootmode`, `groupid`, `mincountOrRef`, `maxcount`)
SELECT @hagara_pocket, 74246, -100, '', 0, 1, 1
WHERE @hagara_pocket IS NOT NULL;

-- Pick Pocket uses the default loot mode in this core, so check the player's map difficulty here.
DELETE FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 8 AND `SourceGroup` = @hagara_pocket AND `SourceEntry` = 74246;
INSERT INTO `conditions`
    (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`,
     `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`)
SELECT 8, @hagara_pocket, 74246, 0, 0, 22, 0, 967, 0, 0, 0, 'Decoder Ring - Dragon Soul only'
WHERE @hagara_pocket IS NOT NULL
UNION ALL
SELECT 8, @hagara_pocket, 74246, 0, 0, 49, 0, 7, 0, 0, 1, 'Decoder Ring - exclude Raid Finder'
WHERE @hagara_pocket IS NOT NULL;

COMMIT;
