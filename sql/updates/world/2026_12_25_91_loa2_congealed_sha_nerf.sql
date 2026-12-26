-- One-time tuning for Immerseus's heroic Congealed Sha (71642).
START TRANSACTION;

UPDATE `creature_template` AS npc
JOIN `creature_template` AS base_npc
    ON npc.`entry` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                        base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                        base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
SET npc.`Health_mod` = npc.`Health_mod` * 0.50,
    npc.`DamageModifier` = npc.`DamageModifier` * 0.80
WHERE base_npc.`entry` = 71642;

UPDATE `creature_template_difficulty` AS mode_stats
JOIN `creature_template` AS base_npc
    ON mode_stats.`id` IN (base_npc.`entry`, base_npc.`difficulty_entry_1`,
                            base_npc.`difficulty_entry_2`, base_npc.`difficulty_entry_3`,
                            base_npc.`difficulty_entry_4`, base_npc.`difficulty_entry_5`)
SET mode_stats.`health_mod` = mode_stats.`health_mod` * 0.50,
    mode_stats.`DamageModifier` = mode_stats.`DamageModifier` * 0.80
WHERE base_npc.`entry` = 71642;

COMMIT;
