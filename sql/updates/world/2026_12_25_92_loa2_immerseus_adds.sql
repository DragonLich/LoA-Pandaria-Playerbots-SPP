-- Apply once to the current solo Immerseus stats.
-- Congealed Sha (71642) loses 75% HP and 90% melee damage.
-- Split Sha Puddle (71603) gains 200% HP.
START TRANSACTION;

UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
SET npc.`Health_mod` = npc.`Health_mod` * IF(base_npc.`entry` = 71642, 0.25, 3.0),
    npc.`DamageModifier` = npc.`DamageModifier` * IF(base_npc.`entry` = 71642, 0.10, 1.0)
WHERE base_npc.`entry` IN (71603, 71642);

UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS base_npc
    ON mode_stats.`id` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                            base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                            base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
SET mode_stats.`health_mod` = mode_stats.`health_mod` * IF(base_npc.`entry` = 71642, 0.25, 3.0),
    mode_stats.`DamageModifier` = mode_stats.`DamageModifier` * IF(base_npc.`entry` = 71642, 0.10, 1.0)
WHERE base_npc.`entry` IN (71603, 71642);

COMMIT;
