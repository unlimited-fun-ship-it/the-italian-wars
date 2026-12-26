# Construction and economy

The Italian Wars has a small province development layer. Select one of your provinces and press **B** (or click **BUILD** above Family Tree) to open the workshops overlay.

## Buildings

Each province has three building lines, levels 0–3. A project is paid up front, takes one or more seasons, and only one project per province may be in progress at a time. Projects finish at the end of the season; a captured province keeps its buildings.

| Building | Cost (level 1 / 2 / 3) | Turns (1 / 2 / 3) | Effect |
|---|---|---|---|
| **Market** | 40 / 80 / 140 | 2 / 3 / 4 | +3 income per level in that province (base income is unchanged; the faction total is recalculated) |
| **Walls** | 50 / 95 / 160 | 2 / 3 / 4 | +2 fortification per level. Fortification adds to the province's defence strength, and the defender deploys those extra companies in a fought 3D battle. |
| **Barracks** | 35 / 75 / 125 | 2 / 3 / 4 | Level 1 enables recruitment in that province (an army must be present); level 2/3 reduce the gold cost of companies recruited there by 1/2. The capital can always recruit companies. |

- **Income** is collected at the start of each turn; a Market finished at the end of a season raises income from the next turn.
- **Fortification** is part of `defense_strength` for auto-resolve and for the pre-battle comparisons; the garrison's own companies and the extra wall companies are added to the 3D defender's roster.
- **Recruitment at a province** requires a friendly army in the province and either that province is your capital or it has a Barracks. The province panel's Companies line and recruit row use the local barracks discount. Muster remains capital-only and still costs 35 gold.
- The province panel shows a compact `Buildings: M n  W n  B n` line and the current project; the overlay shows costs, turns and effects and lets you start a project.

## Rules and limits

- AI powers now build too: one province project per AI power per turn, keeping a 40-gold reserve. They choose the lowest building line in their capital first, then other owned provinces. AI powers also reinforce the army at their capital and may raise a second army when wealthy; they still do not recruit individual companies outside Muster and do not bombard walls.
- There is no demolish, cancel, repair, building capture damage, or queue; one project per province, three levels per line.
- Buildings are per province and survive capture. A province's base income is static data; markets add to it.
- The overlay is read-only about the wider campaign; it pauses the campaign while open. Click a build button to start; click **BUILD**/press **B** or **Esc** to close.
- Saves are format **v7**; building levels and the active project are stored per province. v1–v6 saves load with empty building states.

## Controls

- **B** or **BUILD**: open the workshops for the selected province (must be yours).
- **B** / **Esc**: close the overlay.
- Recruit row: at your capital or a province with Barracks, with an army present.
