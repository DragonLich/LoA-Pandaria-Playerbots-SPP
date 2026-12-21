-- Spell bindings for the manually learned Frost Battlemage test.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN
    ('spell_mage_battlemage', 'spell_mage_battlemage_stance', 'spell_mage_battlemage_frostbolt',
     'spell_mage_battlemage_strike', 'spell_mage_battlemage_rupture', 'spell_mage_battlemage_offhand')
    OR (`spell_id` = 170122 AND `ScriptName` = 'spell_mage_fingers_of_frost_proc');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
    (116, 'spell_mage_battlemage_frostbolt'),
    (170120, 'spell_mage_battlemage'),
    (170121, 'spell_mage_battlemage_stance'),
    (170122, 'spell_mage_battlemage_strike'),
    (170122, 'spell_mage_fingers_of_frost_proc'),
    (170123, 'spell_mage_battlemage_rupture'),
    (170126, 'spell_mage_battlemage_offhand');

-- Older proc dispatcher handles weapon swings on this core.
DELETE FROM `spell_proc_event` WHERE `entry` = 170121;
INSERT INTO `spell_proc_event`
    (`entry`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
     `procFlags`, `procEx`, `ppmRate`, `CustomChance`, `Cooldown`, `phase`)
VALUES (170121, 0, 0, 0, 0, 0, 0, 8388608, 0, 0, 100, 0, 'PROC_PHASE_HIT');
