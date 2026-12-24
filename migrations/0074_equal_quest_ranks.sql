-- Ein Lacher rankings (docs/future/na-content/ein-lacher-desenho.md, 10.3). The current ranking is always read
-- from equal_quest_runs; these tables keep what it was when each day started, at 7:00 UTC. Nothing here is
-- written while the ranking messages are off in the private configuration.
-- The best run of each character in a battle, one weapon at a time.
CREATE INDEX equal_quest_runs_rank ON equal_quest_runs(class, weapon, equal_id, cid, clear_centis, finished_at)
 INCLUDE(score) WHERE medal = 3 AND clear_centis IS NOT NULL;

-- The days whose ranking was taken, by the first need of the day; the row also makes a second taker wait.
CREATE TABLE equal_quest_rank_days(
 day INTEGER PRIMARY KEY
);

-- The whole ranking at the start of the day. Only the latest two days are kept: the current one, which is the
-- history, and the one before it, for the change of position.
CREATE TABLE equal_quest_ranks(
 day INTEGER NOT NULL REFERENCES equal_quest_rank_days(day) ON DELETE CASCADE,
 class SMALLINT NOT NULL,
 weapon SMALLINT NOT NULL,
 -- 0 is the total of every battle.
 equal_id INTEGER NOT NULL CHECK(equal_id >= 0),
 cid BIGINT NOT NULL REFERENCES game_characters(id) ON UPDATE CASCADE ON DELETE CASCADE,
 position INTEGER NOT NULL CHECK(position > 0),
 -- Hundredths of a point and of a second; the total has the sums.
 score INTEGER NOT NULL,
 clear_centis BIGINT NOT NULL,
 PRIMARY KEY(day, equal_id, class, weapon, cid)
);
CREATE INDEX equal_quest_ranks_cid ON equal_quest_ranks(cid);

-- "Logged in within 30 days" uses game_last_connect_info.last_connect_date_units300, which every login now
-- writes; it needs no new column.
