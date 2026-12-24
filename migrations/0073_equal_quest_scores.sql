-- Ein Lacher (docs/future/na-content/ein-lacher-desenho.md): what the rankings need from each run, recorded
-- from now on so that no result is lost before they exist. The columns are NULL on the runs that started
-- before this migration, and on a run whose weapon or clear moment is unknown: those are never ranked.
ALTER TABLE equal_quest_runs
 -- game_character_info.class and the weapon at StartGame: 1 the first of the class, 2 the second.
 ADD COLUMN class SMALLINT CHECK(class BETWEEN 0 AND 255),
 ADD COLUMN weapon SMALLINT CHECK(weapon BETWEEN 1 AND 2),
 -- Hundredths of a second until the goal was met; `seconds` goes on until the reward, after the last scene.
 ADD COLUMN clear_centis INTEGER CHECK(clear_centis >= 0),
 -- Hundredths of a point: domain::equal_quest::score of clear_centis.
 ADD COLUMN score INTEGER CHECK(score BETWEEN 0 AND 30000),
 ADD CHECK((clear_centis IS NULL) = (score IS NULL)),
 ADD CHECK(finished_at IS NOT NULL OR score IS NULL);
