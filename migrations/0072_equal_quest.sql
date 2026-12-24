-- Ein Lacher (docs/future/na-content/ein-lacher-desenho.md). A day starts at 7:00 UTC and is numbered from
-- the Unix epoch (domain::equal_quest::day); a battle is its EqualQuestInfo.EqualQuestID. Nothing here is
-- written while the private equal-quest profile is absent.
-- The battles drawn for each day, the same for everyone; the first request of the day draws them.
CREATE TABLE equal_quest_days(
 day INTEGER PRIMARY KEY,
 battles INTEGER[] NOT NULL CHECK(cardinality(battles) BETWEEN 1 AND 64)
);

-- One row per started battle: the plays of the day, and the result once it is completed. A run left before
-- the end keeps finished_at NULL and still counts as a play.
CREATE TABLE equal_quest_runs(
 id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
 cid BIGINT NOT NULL REFERENCES game_characters(id) ON UPDATE CASCADE ON DELETE CASCADE,
 day INTEGER NOT NULL,
 equal_id INTEGER NOT NULL,
 ticket BOOLEAN NOT NULL,
 started_at TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,
 finished_at TIMESTAMPTZ,
 -- 0 none, 1 bronze, 2 silver, 3 gold.
 medal SMALLINT CHECK(medal BETWEEN 0 AND 3),
 falls INTEGER,
 -- NULL when the host sent no combat record.
 hits INTEGER,
 no_potion BOOLEAN,
 seconds INTEGER,
 -- The stamp of a completed battle (reward type 0) was delivered.
 stamped BOOLEAN NOT NULL DEFAULT false,
 CHECK((finished_at IS NULL) = (medal IS NULL)),
 CHECK(finished_at IS NOT NULL OR NOT stamped)
);
CREATE INDEX equal_quest_runs_cid_day ON equal_quest_runs(cid, day);

-- The best results of a character in a battle. `rewarded` is the highest medal whose stamps were delivered.
CREATE TABLE equal_quest_medals(
 cid BIGINT NOT NULL REFERENCES game_characters(id) ON UPDATE CASCADE ON DELETE CASCADE,
 equal_id INTEGER NOT NULL,
 medal SMALLINT NOT NULL CHECK(medal BETWEEN 1 AND 3),
 no_potion BOOLEAN NOT NULL,
 rewarded SMALLINT NOT NULL DEFAULT 0,
 PRIMARY KEY(cid, equal_id),
 CHECK(rewarded BETWEEN 0 AND medal)
);

-- The three damage numbers of a battle, edited on the panel (Ajustes de jogo).
ALTER TABLE content_edits DROP CONSTRAINT content_edits_kind_check;
ALTER TABLE content_edits ADD CONSTRAINT content_edits_kind_check CHECK (kind IN (
    'shop_row', 'shop_row_remove', 'cash_price', 'cash_default', 'feature', 'quest_drop', 'enhance_ratio',
    'enchant_ratio', 'item', 'item_override', 'item_hide', 'item_remove', 'event', 'equal_factor'));
