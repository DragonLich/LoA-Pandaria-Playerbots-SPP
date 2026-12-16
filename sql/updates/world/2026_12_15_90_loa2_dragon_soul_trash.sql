-- Dragon Soul (map 967), pre-boss trash in 10N and 10H.
-- Derive the new levels from the base template so the update is repeatable.
INSERT INTO `creature_template_difficulty`
    (`id`, `difficulty`, `health_mod`, `DamageModifier`, `level_min`, `level_max`)
SELECT ct.`entry`, modes.`difficulty_id`, 0.10, 0.05, ct.`minlevel` + 5, ct.`maxlevel` + 5
FROM `creature_template` AS ct
CROSS JOIN (SELECT 3 AS `difficulty_id` UNION ALL SELECT 5) AS modes
WHERE ct.`entry` IN (
    57158, 57159, 57160, 57233, 57259, 57280, -- Wyrmrest siege
    57746, 57749, 57751,                     -- Temple faceless mobs and tentacles
    57875, 57877, 57890,                     -- Trash before Zon'ozz
    57333, 57382, 57384, 57386, 57387, 57388, -- Trash before Yor'sahj
    57807, 57817, 57819, 57821, 57823,        -- Waves before Hagara
    56249, 56250, 56251, 56252               -- Twilight Assaulters before Ultraxion
)
ON DUPLICATE KEY UPDATE
    `health_mod` = 0.10,
    `DamageModifier` = 0.05,
    `level_min` = ct.`minlevel` + 5,
    `level_max` = ct.`maxlevel` + 5;
