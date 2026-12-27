# Art

Almost all visual art in The Italian Wars is original, but v1.40.0 deliberately uses **historical public-domain art** for the base unit portraits and base building cards, alongside the existing public-domain title painting and the OFL-licensed period fonts. These sources are credited below, in [UNIT_ART.md](UNIT_ART.md), [DATA_SOURCES.md](DATA_SOURCES.md) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

- **2D art assets:** faction crests, company icons, the game icon, and the wood, parchment and gold-ornament UI textures are generated from scratch by [`tools/build_art.py`](../tools/build_art.py) and committed in `assets/ui/`. Character portraits and the older cartoon unit/building cards are generated from scratch by [`tools/build_cards.py`](../tools/build_cards.py) under `assets/ui/portraits/` and `assets/ui/cards/`; from v1.40.0 the base **unit portraits** (`assets/ui/units/`) and **building cards** (`assets/ui/cards/building_*.png`) are crops of public-domain historical art built by `tools/build_unit_art.py` and `tools/build_building_art.py`; see [UNIT_ART.md](UNIT_ART.md) and [CARDS_AND_PORTRAITS.md](CARDS_AND_PORTRAITS.md).
- **Title painting:** Paolo Uccello's *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (c. 1438-1440, National Gallery, London), public domain, cropped/resized to 1920x1080. Provenance in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md); reproducible crop in [`tools/build_title_art.py`](../tools/build_title_art.py).
- **Unit and building art (v1.40.0):** four unit portraits from Cesare Vecellio's costume book and the anonymous 16th-century *French Mounted Crossbowman*; three building cards from Canaletto, *Figures Beneath the Walls of a City* and the 1553 Turkish-customs frieze. All public domain and cropped/toned by [`tools/build_unit_art.py`](../tools/build_unit_art.py) / [`tools/build_building_art.py`](../tools/build_building_art.py). Full provenance: [UNIT_ART.md](UNIT_ART.md).
- **Fonts:** Cinzel, Cinzel Decorative and EB Garamond, SIL Open Font License 1.1, in `assets/fonts/`.
- **3D art:** campaign terrain/water shaders, low-poly settlements, army banners and soldiers, and the battle terrain are built procedurally in `src/main.cpp`. The generated crest textures are also used as camera-facing billboards on 3D army and battle banners.

No heraldry clip-art, stock art, Total War or other game art, AI image generators or other third-party art assets are used. The v1.40.0 unit/building sources are public-domain historical artworks (not game art and not newly drawn original illustrations).

## 2D assets

| File | Size | Use |
|---|---|---|
| `assets/ui/crest_france.png` | 256 x 256 | Blue roundel with a gold fleur-de-lis |
| `assets/ui/crest_venice.png` | 256 x 256 | Sea-green roundel with a winged lion, halo and book |
| `assets/ui/crest_papal.png` | 256 x 256 | Crimson/gold roundel with crossed keys and a tiara |
| `assets/ui/crest_spain.png` | 256 x 256 | Crimson roundel with a gold castle |
| `assets/ui/icon_pikes.png` | 128 x 128 | Pike company icon |
| `assets/ui/icon_swords.png` | 128 x 128 | Sword company icon (sword and shield) |
| `assets/ui/icon_crossbows.png` | 128 x 128 | Crossbow company icon |
| `assets/ui/icon_cavalry.png` | 128 x 128 | Horse company icon |
| `assets/ui/portraits/male_00.png` … `male_31.png` | 128 x 160 each | 32 male character portraits, original generated art |
| `assets/ui/portraits/female_00.png` … `female_23.png` | 128 x 160 each | 24 female character portraits, original generated art |
| `assets/ui/cards/unit_pikes.png`, `unit_swords.png`, `unit_crossbows.png`, `unit_cavalry.png` | 160 x 112 each | Older original group-card illustrations for the four engine base types, retained as **fallback** when a v1.40.0 portrait is missing; extra data units reuse the fallback for their `battle_type` |
| `assets/ui/units/pikes.png`, `swords.png`, `crossbows.png`, `cavalry.png` | 720 px high (425–557 px wide) | v1.40.0 single-soldier portraits from public-domain historical art; chosen by `battle_type` for settlement cards, unit detail, Army Roster and battle selected-company panel; no system per-id art |
| `assets/ui/cards/building_market.png`, `building_walls.png`, `building_barracks.png` | 480 x 336 each | v1.40.0 realistic public-domain building cards for the three base entries (extra catalogue buildings use the generic fallback card from v1.30.0) |
| `assets/ui/game_icon.png` | 512 x 512 | Four-colour game icon: window/taskbar, desktop shortcut |
| `assets/ui/game_icon.ico` | multi-size ICO | Windows executable resource icon |
| `assets/ui/wood.jpg` | 512 x 512 | Dark walnut grain for bars, cards and dialog frames |
| `assets/ui/parchment.jpg` | 512 x 512 | Aged vellum for province and battle company panels |
| `assets/ui/corner_tl.png`, `corner_tr.png`, `corner_bl.png`, `corner_br.png` | 128 x 128 each | Gold corner flourishes for cards and dialogs |
| `assets/ui/divider.png` | 512 x 32 | Gold rule with a central diamond for panel headers |
| `assets/ui/title_background.jpg` | 1920 x 1080 | Main-menu background: Uccello's Battle of San Romano (public domain) |

### Where they appear

- Power-selection cards use the four base crests for slots 0–3; powers at index 4+ (v1.34.0, e.g. the Duchy of Milan) use the monogram/colour-circle fallback, and no new crests were generated.
- The campaign bottom bar and battle top bar use the player's/attacker's crest.
- The campaign army banners and battle company banners carry the crest as a 3D billboard above the flag.
- The settlement RECRUIT/RETRAIN unit cards, unit-detail scroll, Army Roster and battle selected-company panel use the v1.40.0 single-soldier portrait for the company's `battle_type`; if it is missing the older group card is used, then the old company-type icon. Extra data units reuse their archetype portrait. Unit cards show no stats/names/counts; clicking a settlement unit card opens the detail scroll.
- The four-colour roundel is the window/taskbar icon, Linux desktop shortcut icon and embedded Windows `.exe` icon.
- The title painting sits behind a dark overlay, the emblem and the power cards on the main menu (the base four use the four crests; a fifth card uses its monogram; v1.34.0).
- Family-tree nodes show a framed portrait at the left (dead characters dimmed; a gold frame still marks an army commander); the pre-battle/siege confirmation dialog shows the attacker's and defender's general portraits beside the general line (a garrison-only defender has none); the Army Roster shows the commanding general's portrait.
- The BUILD/REPAIR cards and the full BUILD overlay show the v1.40.0 public-domain building cards for Market, Walls and Barracks; the existing text, costs and buttons are unchanged. Further catalogue buildings still use the coloured fallback card.
- The Army Roster overlay shows framed unit cards in pages of four (all data company types from v1.32.0; empty types dimmed; `[`/`]` and `Page x / y` when N > 4), with the general's portrait on the left. With the base four it is one page.
- Walnut frames are used for the campaign bottom bar/battle top bar, power cards, attack/victory dialogs and toasts; vellum/parchment panels are used for the settlement, unit-detail, province and selected-company panels; gold corner flourishes and dividers are laid over those frames.
- Cinzel (engraved capitals), Cinzel Decorative (main titles and battle results) and EB Garamond (body, labels, buttons and numbers) give the interface its period look. DejaVu remains the fallback if an OFL font file is missing.
- If a texture file is missing, the game falls back to earlier procedural UI: portraits to a letter medallion, unit cards to the company icon, building cards to a coloured card, and other textures to the circle/letter and text-only UI. The images are not required for the rules or headless tests.

## Design notes

- The crests are stylised, original medallions, not reproductions of specific historical coats of arms. They use the game's four base power colours plus gold, dark rims and simplified symbols: fleur-de-lis (France), winged lion of St Mark (Venice), crossed keys and tiara (Papal States), three-towered castle (Castile/Spain).
- The roundels, gloss, rim rivets and symbols are drawn at 4x supersampling with Pillow and downscaled for smooth edges. All coordinates are in `tools/build_art.py`.
- The icons are symmetrical enough to read at selected-panel size; they are intentionally neutral about the four base powers. v1.34.0 adds no new crest art; new powers use the monogram/colour fallback (the 1521 Duchy of Milan uses a purple circle with `D`).
- Portraits are original stylised faces (varied hair, headwear, beards, collars, clothing and muted period palettes) drawn at 4x supersampling and indexed deterministically by sex and an FNV-1a hash of the name; they are not historical likenesses and no save field stores a portrait id. Unit portraits and building cards use public-domain historical art from v1.40.0 (chosen by `battle_type` / base building); the older cartoon cards remain original fallback assets. Both are presentation only; v1.32.0 data units reuse a portrait/card by `battle_type` without new art, and per-unit-id art is future work. The unit-detail scroll shows the large portrait, data stats and description. The contact sheet is `docs/screenshots/cards-contact-sheet.png`.
- 3D art stays low-poly and procedural: houses, walls, towers, banners, soldiers, pikes, shields, crossbows, horse bodies/riders, terrain and trees (where added) are code-built meshes. This keeps the art original, file-light and easy to regenerate without a modelling toolchain.

## Regenerating

```sh
python3 tools/build_art.py          # crests, icons, game icon, wood/parchment/ornaments
python3 tools/build_cards.py        # 56 portraits, old cartoon unit/building fallback cards, contact sheet
python3 tools/build_title_art.py    # downloads and crops the public-domain title painting
python3 tools/build_unit_art.py      # downloads/crops the four public-domain unit portraits
python3 tools/build_building_art.py  # downloads/crops the three public-domain base building cards
```

`build_art.py` requires Python 3.10+, Pillow and NumPy (development-only). `build_cards.py` requires Pillow (run from the repository root) and is deterministic. `build_unit_art.py` and `build_building_art.py` additionally need network access to Wikimedia Commons and Pillow. The generated/derived files are committed, so the game builds and runs without Python or network access. The generated/derived files and the contact sheet are committed, so the game builds and runs without Python or network access.

## Licence

The crests, icons, character portraits, older cartoon unit/building fallback cards, UI textures, generated 3D meshes, shaders, UI layout and writing are original project work under CC BY-NC-SA 4.0 plus the source-availability requirement. The v1.40.0 base unit portraits and building cards are public-domain historical artworks, not project copyright; the public-domain title painting is likewise not relicensed. See [LICENSE](../LICENSE) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

Non-original visual inputs: the public-domain Natural Earth coastline (see [DATA_SOURCES.md](DATA_SOURCES.md)); the public-domain Uccello painting used only as the title background; the v1.40.0 public-domain unit portraits and building cards (see [UNIT_ART.md](UNIT_ART.md)); and the OFL-licensed Cinzel/Cinzel Decorative/EB Garamond fonts. No Total War art, AI-generated images or stock art are used.
