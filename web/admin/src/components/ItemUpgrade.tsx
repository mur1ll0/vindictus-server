import { keepPreviousData, useQuery } from '@tanstack/react-query';
import { ArrowRight } from 'lucide-react';
import { useEffect, useState } from 'react';
import type { CharacterItem } from '@/api/characters';
import { api, type components, fail } from '@/api/client';
import { ActionForm, errorText } from '@/components/forms';
import { ItemTooltipBox, RARITY_COLOR } from '@/components/ItemTooltip';
import { Input } from '@/components/ui/input';
import { Label } from '@/components/ui/label';

type Options = components['schemas']['UpgradeOptions'];
type EnchantOption = components['schemas']['EnchantOption'];
type Values = components['schemas']['UpgradeValues'];

/** EnchantLevel → the rank the client shows (GAMEUI_HEROES_SKILL_RANK_1…9). */
const RANK = ['', 'F', 'E', 'D', 'C', 'B', 'A', '9', '8', '7'];

export function rankLabel(level: number) {
  return RANK[level] ?? String(level);
}

async function upgradeOptions(cid: string, item: string): Promise<Options> {
  const { data, error, response } = await api.GET('/api/characters/{cid}/items/{item}/upgrade', { params: { path: { cid, item } } });
  if (!data) fail(response, error);
  return data;
}

async function preview(cid: string, item: string, body: Values) {
  const { data, error, response } = await api.POST('/api/characters/{cid}/items/{item}/upgrade/preview', {
    params: { path: { cid, item } },
    body,
  });
  if (!data) fail(response, error);
  return data;
}

async function upgrade(cid: string, item: string, body: components['schemas']['UpgradeChange']) {
  const { data, error, response } = await api.POST('/api/characters/{cid}/items/{item}/upgrade', {
    params: { path: { cid, item } },
    body,
  });
  if (!data) fail(response, error);
  return data;
}

type Choice = { cls: string; arg: string };

function EnchantField({
  id,
  label,
  options,
  value,
  onChange,
}: {
  id: string;
  label: string;
  options: EnchantOption[];
  value: Choice;
  onChange: (v: Choice) => void;
}) {
  const [filter, setFilter] = useState('');
  const term = filter.trim().toLowerCase();
  const shown = options.filter(
    (o) => o.class === value.cls || !term || o.name.toLowerCase().includes(term) || o.class.includes(term) || rankLabel(o.rank).toLowerCase() === term,
  );
  const picked = options.find((o) => o.class === value.cls);
  const ranks = [...new Set(shown.map((o) => o.rank))];
  return (
    <div className="space-y-1.5">
      <Label htmlFor={id}>{label}</Label>
      <div className="grid grid-cols-[1fr_8rem] gap-2">
        <select
          id={id}
          className="h-9 w-full rounded-md border border-border bg-surface px-2 text-sm"
          value={value.cls}
          onChange={(e) => {
            const next = options.find((o) => o.class === e.target.value);
            onChange({ cls: e.target.value, arg: String(next?.max_arg ?? 0) });
          }}
        >
          <option value="">Nenhum</option>
          {ranks.map((rank) => (
            <optgroup key={rank} label={`Rank ${rankLabel(rank)}`}>
              {shown
                .filter((o) => o.rank === rank)
                .map((o) => (
                  <option key={o.class} value={o.class}>
                    {o.name} — {o.lines.join('; ') || o.class}
                  </option>
                ))}
            </optgroup>
          ))}
        </select>
        <Input aria-label={`Filtrar ${label.toLowerCase()}`} placeholder="Filtrar ou rank" value={filter} onChange={(e) => setFilter(e.target.value)} />
      </div>
      {picked && picked.max_arg > picked.min_arg && (
        <div className="flex items-center gap-2 text-sm">
          <Label htmlFor={`${id}-arg`}>
            Valor ({picked.min_arg}–{picked.max_arg})
          </Label>
          <Input
            id={`${id}-arg`}
            className="w-24"
            inputMode="numeric"
            value={value.arg}
            onChange={(e) => onChange({ ...value, arg: e.target.value.replace(/[^0-9-]/g, '') })}
          />
        </div>
      )}
      {picked && <p className="text-xs text-muted">{picked.lines.join(' · ')}</p>}
    </div>
  );
}

type CombineOptions = components['schemas']['CombineOptions'];
type PartOption = components['schemas']['PartOption'];
type PartChoice = components['schemas']['PartChoice'];

/** The tiers the operator picks (part item Rarity): blue, purple, orange. */
const TIERS = [
  { rarity: 3, label: 'Azul' },
  { rarity: 4, label: 'Roxo' },
  { rarity: 5, label: 'Laranja' },
];

/** A part with its bonus at the top of each range and its first ability. */
function bestChoice(part: PartOption): PartChoice {
  return { part: part.id, deltas: part.ranges.map((r) => r.max_delta), ability: part.abilities[0]?.id ?? 0 };
}

/** The strongest part of a tier in a group: highest refining, then enchant limit, then ID. */
function bestOfTier(parts: PartOption[], rarity: number): PartOption | undefined {
  return parts
    .filter((p) => p.rarity === rarity && p.ranges.length > 0)
    .sort((a, b) => b.enhance_max - a.enhance_max || (b.enchant_max ?? 99) - (a.enchant_max ?? 99) || a.id - b.id)[0];
}

function partLabel(p: PartOption) {
  const limits = [p.enhance_max > 0 ? `refino até +${p.enhance_max}` : null, p.enchant_max != null ? `scroll até rank ${rankLabel(p.enchant_max)}` : null];
  return [p.name ?? p.item_class, p.rarity_name, ...limits, p.stats.join(', ')].filter(Boolean).join(' — ');
}

function PartsField({ combine, value, onChange }: { combine: CombineOptions; value: (PartChoice | null)[]; onChange: (v: (PartChoice | null)[]) => void }) {
  const set = (i: number, choice: PartChoice | null) => onChange(value.map((c, k) => (k === i ? choice : c)));
  return (
    <fieldset className="space-y-3 rounded-md border border-border p-3">
      <legend className="px-1 text-sm font-medium">Partes (Combine Craft)</legend>
      <p className="text-xs text-muted">
        O tier da peça vem das partes: a primeira parte define o tipo de refino e o rank máximo de scroll; cada parte soma seus stats e o bônus sorteado
        (aqui no máximo por padrão, ajustável dentro do intervalo do jogo).
        {!combine.craft_enabled && ' A combinação no NPC desta peça está desligada no 1.69 (Feature=Disable); o painel grava as partes mesmo assim.'}
      </p>
      <div className="flex flex-wrap items-center gap-2 text-sm">
        <span className="text-muted">Tier em todas as partes:</span>
        {TIERS.map((t) => (
          <button
            key={t.rarity}
            type="button"
            className="rounded-md border border-border px-2 py-1 font-medium"
            style={{ color: RARITY_COLOR[t.rarity] }}
            onClick={() =>
              onChange(
                combine.groups.map((g, i) => {
                  const part = bestOfTier(g.parts, t.rarity) ?? bestOfTier(g.parts, 5) ?? bestOfTier(g.parts, 4) ?? bestOfTier(g.parts, 3);
                  return part ? bestChoice(part) : (value[i] ?? null);
                }),
              )
            }
          >
            {t.label}
          </button>
        ))}
      </div>
      {combine.groups.map((g, i) => {
        const choice = value[i];
        const part = g.parts.find((p) => p.id === choice?.part);
        return (
          <div key={g.group} className="space-y-1.5">
            <Label htmlFor={`part-${i}`}>
              {i === 0 ? 'Parte principal' : `Parte ${i + 1}`} <span className="text-xs text-muted">({g.group})</span>
            </Label>
            <select
              id={`part-${i}`}
              className="h-9 w-full rounded-md border border-border bg-surface px-2 text-sm"
              value={choice?.part ?? ''}
              style={{ color: part?.rarity ? RARITY_COLOR[part.rarity] : undefined }}
              onChange={(e) => {
                const next = g.parts.find((p) => p.id === Number(e.target.value));
                set(i, next ? bestChoice(next) : null);
              }}
            >
              <option value="">Escolha uma parte</option>
              {g.parts
                .filter((p) => p.ranges.length > 0)
                .map((p) => (
                  <option key={p.id} value={p.id} style={{ color: p.rarity ? RARITY_COLOR[p.rarity] : undefined }}>
                    {partLabel(p)}
                  </option>
                ))}
            </select>
            {part && choice && (
              <div className="flex flex-wrap items-center gap-3 text-sm">
                {part.ranges.map((r, k) => (
                  <label key={r.index} className="flex items-center gap-1.5">
                    <span className="text-muted">
                      {r.label} +({r.min_delta}–{r.max_delta})
                    </span>
                    <Input
                      className="w-20"
                      inputMode="numeric"
                      aria-label={`Bônus de ${r.label} da parte ${i + 1}`}
                      value={String(choice.deltas[k] ?? 0)}
                      onChange={(e) =>
                        set(i, { ...choice, deltas: choice.deltas.map((d, j) => (j === k ? Number(e.target.value.replace(/[^0-9-]/g, '')) || 0 : d)) })
                      }
                    />
                  </label>
                ))}
                {part.abilities.length > 0 && (
                  <label className="flex items-center gap-1.5">
                    <span className="text-muted">Habilidade</span>
                    <select
                      className="h-9 rounded-md border border-border bg-surface px-2 text-sm"
                      value={choice.ability ?? 0}
                      onChange={(e) => set(i, { ...choice, ability: Number(e.target.value) })}
                    >
                      {part.abilities.map((a) => (
                        <option key={a.id} value={a.id}>
                          {a.class.replace(/^ability_/, '').replaceAll('_', ' ')}
                        </option>
                      ))}
                    </select>
                  </label>
                )}
              </div>
            )}
          </div>
        );
      })}
      <p className="text-xs text-muted">As habilidades ficam gravadas na peça; o efeito delas em combate ainda não foi migrado.</p>
    </fieldset>
  );
}

function values(enhance: string, prefix: Choice, suffix: Choice, parts?: PartChoice[]): Values {
  const choice = (c: Choice) => (c.cls ? { class: c.cls, arg: Number(c.arg) || 0 } : null);
  return { enhance: Number(enhance) || 0, prefix: choice(prefix), suffix: choice(suffix), ...(parts ? { parts } : {}) };
}

/**
 * Enhance level and prefix/suffix enchants of one equipment item, limited to what the game
 * could produce for it, with the tooltip before → after. The character must be offline.
 */
export function ItemUpgradeForm({ cid, item, onCancel, onDone }: { cid: string; item: CharacterItem; onCancel: () => void; onDone: () => void }) {
  const options = useQuery({ queryKey: ['item-upgrade', cid, item.id], queryFn: () => upgradeOptions(cid, item.id) });
  const [enhance, setEnhance] = useState('0');
  const [prefix, setPrefix] = useState<Choice>({ cls: '', arg: '0' });
  const [suffix, setSuffix] = useState<Choice>({ cls: '', arg: '0' });
  const [parts, setParts] = useState<(PartChoice | null)[]>([]);
  const data = options.data;
  useEffect(() => {
    if (!data) return;
    setEnhance(String(data.enhance));
    setPrefix({ cls: data.prefix ?? '', arg: String(data.prefix_arg) });
    setSuffix({ cls: data.suffix ?? '', arg: String(data.suffix_arg) });
    setParts(data.combine ? data.combine.groups.map((_, i) => data.combine?.current[i] ?? null) : []);
  }, [data]);
  const combine = data?.combine ?? null;
  const complete = combine && parts.length === combine.groups.length && parts.every((p) => p) ? (parts as PartChoice[]) : undefined;
  // A combined item: the main part's refining type and enchant limit.
  const main = combine && parts[0] ? combine.groups[0]?.parts.find((p) => p.id === parts[0]?.part) : undefined;
  const enhanceMax = combine ? Math.max(main?.enhance_max ?? 0, 0) : (data?.enhance_max ?? 0);
  const enchantCap = combine ? (main ? (main.enchant_max ?? 99) : 0) : 99;
  const body = values(enhance, prefix, suffix, complete);
  const shown = useQuery({
    queryKey: ['item-upgrade-preview', cid, item.id, body],
    queryFn: () => preview(cid, item.id, body),
    enabled: !!data,
    placeholderData: keepPreviousData,
    retry: false,
  });

  if (options.error) return <p className="text-sm text-danger">{errorText(options.error)}</p>;
  if (!data) return <p className="text-sm text-muted">Carregando opções…</p>;
  return (
    <ActionForm
      submitLabel={combine ? 'Aplicar partes, refino e scrolls' : 'Aplicar refino e scrolls'}
      onCancel={onCancel}
      onDone={onDone}
      onSubmit={async (operation_id) => {
        await upgrade(cid, item.id, { operation_id, ...body });
      }}
    >
      <p className="text-sm text-muted">
        Só os valores que o jogo produziria para este item: níveis do tipo de refino e scrolls que aceitam a classe. Refino 9+ ou scroll de rank 7–9 deixam o item
        intransferível, como no jogo. O personagem precisa estar fora do jogo.
      </p>
      {combine && <PartsField combine={combine} value={parts} onChange={setParts} />}
      {combine && !complete && <p className="text-sm text-muted">Escolha uma parte para cada grupo (ou um tier) para gravar as partes.</p>}
      <div className="grid gap-3 sm:grid-cols-[8rem_1fr]">
        <div className="space-y-1.5">
          <Label htmlFor="upgrade-enhance">Refino (0–{enhanceMax})</Label>
          <select
            id="upgrade-enhance"
            className="h-9 w-full rounded-md border border-border bg-surface px-2 text-sm"
            value={enhance}
            disabled={enhanceMax === 0}
            onChange={(e) => setEnhance(e.target.value)}
          >
            {Array.from({ length: Math.max(enhanceMax, Number(enhance) || 0) + 1 }, (_, level) => (
              <option key={level} value={level}>
                {level === 0 ? 'sem refino' : `+${level}`}
              </option>
            ))}
          </select>
        </div>
        {enhanceMax === 0 && (
          <p className="self-end text-sm text-muted">
            {combine
              ? 'Peça do Combine Craft: o tipo de refino vem da parte principal. Escolha as partes (o tier) para liberar o refino.'
              : 'Este item não tem tipo de refino no conteúdo do jogo.'}
          </p>
        )}
        {!data.enchantable && <p className="self-end text-sm text-muted">Este item não aceita encantamento.</p>}
      </div>
      {data.enchantable && (
        <div className="grid gap-3 sm:grid-cols-2">
          <EnchantField
            id="upgrade-prefix"
            label="Prefixo"
            options={data.prefixes.filter((o) => o.rank <= enchantCap || o.class === prefix.cls)}
            value={prefix}
            onChange={setPrefix}
          />
          <EnchantField
            id="upgrade-suffix"
            label="Sufixo"
            options={data.suffixes.filter((o) => o.rank <= enchantCap || o.class === suffix.cls)}
            value={suffix}
            onChange={setSuffix}
          />
        </div>
      )}
      {shown.error && <p className="text-sm text-danger">{errorText(shown.error)}</p>}
      {shown.data && (
        <div className="flex flex-wrap items-start gap-3">
          <ItemTooltipBox item={{ ...item, tooltip: shown.data.before }} />
          <ArrowRight className="mt-16 size-5 text-muted" aria-label="depois" />
          <ItemTooltipBox item={{ ...item, tooltip: shown.data.after }} />
        </div>
      )}
    </ActionForm>
  );
}
