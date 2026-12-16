-- Use the Mists of Pandaria base-stat columns for Dragon Soul trash templates.
UPDATE `creature_template`
SET `exp` = 4
WHERE `entry` IN (
    57158, 57159, 57160, 57233, 57259, 57280,
    57746, 57749, 57751,
    57875, 57877, 57890,
    57333, 57382, 57384, 57386, 57387, 57388,
    57807, 57817, 57819, 57821, 57823,
    56249, 56250, 56251, 56252
)
AND `exp` <> 4;
