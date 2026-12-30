START TRANSACTION;

DELETE FROM `spell_script_names`
WHERE `ScriptName` = 'spell_fallen_protectors_ground_damage'
  AND `spell_id` IN (143023, 143962, 144018, 144357, 144367);

INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (143023, 'spell_fallen_protectors_ground_damage'),
    (143962, 'spell_fallen_protectors_ground_damage'),
    (144018, 'spell_fallen_protectors_ground_damage'),
    (144357, 'spell_fallen_protectors_ground_damage'),
    (144367, 'spell_fallen_protectors_ground_damage');

COMMIT;
