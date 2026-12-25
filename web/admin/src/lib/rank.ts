/** EnchantLevel → the rank the client shows (GAMEUI_HEROES_SKILL_RANK_1…15). */
const RANK = ['', 'F', 'E', 'D', 'C', 'B', 'A', '9', '8', '7', '6', '5', '4', '3', '2', '1'];

export function rankLabel(level: number) {
  return RANK[level] ?? String(level);
}
