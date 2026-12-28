-- Apply to the characters database before starting the updated worldserver.
CREATE TABLE IF NOT EXISTS `account_wardrobe` (
    `account_id` INT UNSIGNED NOT NULL,
    `item_entry` INT UNSIGNED NOT NULL,
    PRIMARY KEY (`account_id`, `item_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
