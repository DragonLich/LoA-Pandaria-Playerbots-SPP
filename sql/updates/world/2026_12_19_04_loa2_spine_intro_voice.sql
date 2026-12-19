-- Spine of Deathwing: wire the existing broadcast text and sound IDs to the intro.
INSERT INTO `creature_text`
    (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
    (55870, 1, 0, '', 14, 0, 100, 0, 0, 26290, 56618, 3, 'Sky Captain Swayze - armor plates'),
    (55870, 2, 0, '', 14, 0, 100, 0, 0, 26291, 56619, 3, 'Sky Captain Swayze - followup'),
    (53879, 5, 0, '', 14, 0, 100, 0, 0, 26346, 56626, 3, 'Spine of Deathwing - opening yell')
ON DUPLICATE KEY UPDATE
    `Sound` = VALUES(`Sound`),
    `BroadcastTextId` = VALUES(`BroadcastTextId`);
