"""Private profile of Ein Lacher (EqualQuest) for the game server (docs/future/na-content/ein-lacher-desenho.md):
the battles with the weight of their draw, the boss at difficulty 999, the first-medal stamps, the titles and the
weapons of each class. Reads the NA EqualQuest*, QuestGoalInfo and MonsterInfo rows of the content import
(.cache/private-content/stage-imports/ein-lacher.db3), read-only.

The three damage numbers are not here: the NA keeps them on Nexon's server, so ours start from the boss values
below (src/domain/equal_quest.rs, provisional) and are edited on the panel."""
import argparse
import contextlib
import json
import pathlib
import sqlite3

ROOT = pathlib.Path(__file__).resolve().parents[2]
DATABASE = ROOT / '.cache/private-content/stage-imports/ein-lacher.db3'
FORMAT_VERSION = 1
DIFFICULTY = 999
SUFFIX = '_equal'
# The pass of a battle outside the day's list or past its free plays (client.dll 180574090).
TICKET = 'ticket_equalquest'
# EquipItemInfo.EquipClass of each class's first and second weapon (EqualQuestDifficulty.IsFirstWeapon and
# IsSecondWeapon), read from the NA EquipItemInfo by ClassRestriction. The rows with one weapon have only that one.
WEAPONS = {
    'Lethita': ('DUALSWORD', 'DUALSPEAR'),
    'Fiona': ('LONGSWORD', 'HAMMER'),
    'Evy': ('STAFF', 'SCYTHE'),
    'Kalok': ('PILLAR', 'BLASTER'),
    'Kay': ('BOW', 'CROSSGUN'),
    'Vella': ('DUALSWORD', 'DUALBLADE'),
    'Hurk': ('GREATSWORD', 'TEIDE'),
    'Lynn': ('BATTLEGLAIVE', 'BLUTE'),
    'Arisha': ('LONGBLADE', 'WHIP'),
    'Hagie': ('PHANTOMDAGGER',),
    'Delia': ('BASTARDSWORD',),
    'Miri': ('DRAKER',),
    'Grimden': ('KATAMADHAR',),
}


def integer(value, low=0, high=2**31 - 1) -> int:
    """NA integers come as INT or as text (MatchValue)."""
    if isinstance(value, bool) or not isinstance(value, (int, str)):
        raise ValueError('EqualQuest integer type')
    number = int(value)
    if not low <= number <= high:
        raise ValueError('EqualQuest integer range')
    return number


def name(value, limit=50) -> str:
    if not isinstance(value, str) or not value or len(value) > limit or not value.isascii() or '#' in value:
        raise ValueError('EqualQuest name')
    return value


def boss(db: sqlite3.Connection, quest: str) -> dict | None:
    """The monster of the quest's main goal (`kill <Class> <Variation>`), at difficulty 999. None when the quest is not
    in this database."""
    goals = db.execute('SELECT Target FROM QuestGoalInfo WHERE QuestID=? ORDER BY Weight DESC, ID', (quest,)).fetchall()
    if not goals:
        return None
    for (target,) in goals:
        words = (target or '').split()
        if len(words) < 3 or words[0] != 'kill':
            continue
        rows = db.execute('SELECT HP1, ATK, DEF, Level FROM MonsterInfo WHERE Class=? AND Variation=? AND Difficulty=?'
                          ' ORDER BY HP1 DESC, Identifier', (words[1], words[2], DIFFICULTY)).fetchall()
        if rows:
            hp, attack, defence, level = rows[0]
            return dict(hp=integer(hp, 1), attack=integer(attack, 1), defence=integer(defence), level=integer(level, 1, 1000))
    raise ValueError(f'{quest}: no boss at difficulty {DIFFICULTY}')


def read_package(database) -> dict:
    uri = pathlib.Path(database).resolve(strict=True).as_uri() + '?mode=ro'
    with contextlib.closing(sqlite3.connect(uri, uri=True)) as db:
        db.execute('PRAGMA query_only=ON')
        checks = {integer(i): sorted({integer(x) for x in (ids or '').split(';') if x})
                  for i, ids in db.execute('SELECT EqualQuestID, TitleCheckID FROM EqualQuestSettingClient')}
        phases = []
        for equal_id, quest, probability in db.execute(
                'SELECT EqualQuestID, QuestID, Probability FROM EqualQuestInfo ORDER BY EqualQuestID'):
            values = boss(db, name(quest))
            if values is None:
                continue
            if not quest.endswith(SUFFIX):
                raise ValueError(f'{quest}: not an equalized battle')
            phases.append(dict(id=integer(equal_id, 1), quest=quest, normal_quest=name(quest[:-len(SUFFIX)]),
                               probability=integer(probability), boss=values, title_checks=checks.get(equal_id, [])))
        # Type 0 has two more rows for events of the NA; `Enable` is the permanent one.
        stamps = [dict(reward_type=integer(kind, 0, 3), item=name(item.split('>')[-1]), count=integer(count, 1, 9999))
                  for kind, item, count, feature in db.execute(
                      'SELECT RewardType, ItemClass, ItemCount, Feature FROM EqualQuestItemReward ORDER BY RewardType')
                  if feature in (None, '', 'Enable')]
        titles = []
        for reward, title, condition, match, goal, bonus, grade, score in db.execute(
                'SELECT ID, TitleID, GoalCondition, MatchType, MatchValue, AccountBonusMatchValue, Grade, IsScoreCondition'
                ' FROM EqualQuestTitleReward ORDER BY TitleID'):
            if condition not in (None, '', 'no_potion') or match not in ('any', 'match'):
                raise ValueError(f'title {title}: unknown condition')
            titles.append(dict(id=integer(reward), title=integer(title, 1), no_potion=condition == 'no_potion',
                               matched=match == 'match', goal=integer(goal, 1),
                               account_goal=None if bonus in (None, '') else integer(bonus, 1),
                               grade=integer(grade, 1, 3), score=str(score).lower() in ('true', '1')))
    if not phases:
        raise ValueError('no Ein Lacher battle in the database')
    if len({s['reward_type'] for s in stamps}) != len(stamps):
        raise ValueError('two permanent stamps of one type')
    weapons = [dict(**{'class': character}, weapon=n, equip_class=equip)
               for character, kinds in WEAPONS.items() for n, equip in enumerate(kinds, 1)]
    return dict(format_version=FORMAT_VERSION, ticket=TICKET, phases=phases, stamps=stamps, titles=titles, weapons=weapons)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--database', type=pathlib.Path, default=DATABASE)
    parser.add_argument('--output', type=pathlib.Path, required=True)
    args = parser.parse_args()
    package = read_package(args.database)
    args.output.write_text(json.dumps(package, ensure_ascii=False, separators=(',', ':')), encoding='utf-8')
    print(json.dumps({key: len(package[key]) for key in ('phases', 'stamps', 'titles', 'weapons')}))


if __name__ == '__main__':
    main()
