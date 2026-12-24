//! StatManager.BaseStat, before in-memory overrides and equipment effects.
use super::character_stats::{COLUMNS, Stats};

#[derive(Clone, Copy, PartialEq, Eq)]
pub struct BaseStats {
    /// The seven of CharacterInfo (STR, DEX, INT, WILL, LUCK, HP, STAMINA), which are stored.
    columns: [i32; 7],
    /// The whole of BaseStat: a title also gives stats without a column (ATK, Balance, …), which
    /// live only here and are calculated again on every load.
    all: [i32; 25],
}
impl BaseStats {
    /// Source GetCharacterStats inserts LUCK=100; CharacterStats.Add is unchecked Int32.
    /// Title contribution must be recovered by the caller, never inferred as zero here.
    pub fn compose(class_stats: [i32; 6], titles: &Stats) -> Self {
        let [s, d, i, w, hp, stamina] = class_stats;
        let all = Stats::from_columns([s, d, i, w, 100, hp, stamina]).add(titles);
        Self {
            columns: COLUMNS.map(|field| all.get(field)),
            all: *all.values(),
        }
    }
    /// The stored columns.
    pub fn values(&self) -> &[i32; 7] {
        &self.columns
    }
    /// Every stat, for CalculateFinalStat.
    pub fn stats(&self) -> Stats {
        Stats::from_values(self.all)
    }
}
