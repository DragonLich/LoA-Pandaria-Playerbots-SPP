START TRANSACTION;

INSERT IGNORE INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
    (13294, 18799, 15595),
    (13295, 18800, 15354);

INSERT IGNORE INTO `gossip_menu_option`
    (`MenuID`, `OptionID`, `OptionIcon`, `OptionText`, `OptionBroadcastTextID`, `OptionType`, `OptionNpcflag`,
     `ActionMenuID`, `ActionPoiID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `VerifiedBuild`)
VALUES
    (13294, 0, 0, '', 55767, 1, 1, 0, 0, 0, 0, '', 0, 15595),
    (13295, 0, 0, '', 55772, 1, 1, 0, 0, 0, 0, '', 57303, 15354);

INSERT INTO `creature_text`
    (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`)
VALUES
    (56099, 6, 0, '', 14, 0, 100, 0, 0, 26501, 55769, 1, 'Alexstrasza - Madness opening'),
    (56102, 5, 0, '', 14, 0, 100, 0, 0, 25952, 55770, 1, 'Nozdormu - Madness opening')
ON DUPLICATE KEY UPDATE
    `Sound` = VALUES(`Sound`),
    `BroadcastTextId` = VALUES(`BroadcastTextId`);

COMMIT;
