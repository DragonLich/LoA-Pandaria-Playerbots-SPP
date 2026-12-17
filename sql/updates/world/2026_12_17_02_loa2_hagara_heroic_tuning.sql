-- Dragon Soul, 10-player Heroic. Run after the Hagara heroic stats update.
-- The elemental and crystal changes are relative to the live values.
-- Apply once through the database updater.
START TRANSACTION;

-- Hagara the Stormbinder: 40M -> 50M HP.
UPDATE `creature_template_difficulty` AS heroic
JOIN `creature_template` AS creature ON creature.`entry` = heroic.`id`
JOIN `creature_classlevelstats` AS stats
    ON stats.`level` = GREATEST(heroic.`level_min`, heroic.`level_max`)
    AND stats.`class` = creature.`unit_class`
SET heroic.`health_mod` = 50000000.0 / stats.`basehp4`
WHERE heroic.`id` = 55689
    AND heroic.`difficulty` = 'RAID_10MAN_HEROIC'
    AND creature.`exp` = 4
    AND stats.`basehp4` > 1;

-- Bound Lightning Elemental (56700) +200%, Frozen Binding Crystal (56136) -30%.
UPDATE `creature_template_difficulty`
SET `health_mod` = `health_mod` * CASE `id` WHEN 56700 THEN 3.0 ELSE 0.70 END
WHERE `id` IN (56136, 56700)
    AND `difficulty` = 'RAID_10MAN_HEROIC';

-- For missing heroic rows, mirror the core's 10N-then-template fallback.
INSERT INTO `creature_template_difficulty`
    (`id`, `difficulty`, `health_mod`, `DamageModifier`, `level_min`, `level_max`, `mingold`, `maxgold`)
SELECT creature.`entry`, 'RAID_10MAN_HEROIC',
    IF(normal.`id` IS NULL, creature.`Health_mod`, normal.`health_mod`)
        * CASE creature.`entry` WHEN 56700 THEN 3.0 ELSE 0.70 END,
    IF(normal.`id` IS NULL, creature.`DamageModifier`, normal.`DamageModifier`),
    IF(normal.`id` IS NULL, creature.`minlevel`, normal.`level_min`),
    IF(normal.`id` IS NULL, creature.`maxlevel`, normal.`level_max`),
    normal.`mingold`, normal.`maxgold`
FROM `creature_template` AS creature
LEFT JOIN `creature_template_difficulty` AS normal
    ON normal.`id` = creature.`entry` AND normal.`difficulty` = 'RAID_10MAN_NORMAL'
LEFT JOIN `creature_template_difficulty` AS heroic
    ON heroic.`id` = creature.`entry` AND heroic.`difficulty` = 'RAID_10MAN_HEROIC'
WHERE creature.`entry` IN (56136, 56700)
    AND heroic.`id` IS NULL;

COMMIT;
