# Art

Almost all visual art in The Italian Wars is original. The exceptions are one public-domain Renaissance painting used as the title-screen background and the OFL-licensed period fonts; both are credited below and in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

- **2D art assets:** faction crests, company icons, the game icon, and the wood, parchment and gold-ornament UI textures are generated from scratch by [`tools/build_art.py`](../tools/build_art.py) and committed in `assets/ui/`. Character portraits, unit cards and building cards are generated from scratch by [`tools/build_cards.py`](../tools/build_cards.py) and committed under `assets/ui/portraits/` and `assets/ui/cards/`; see [CARDS_AND_PORTRAITS.md](CARDS_AND_PORTRAITS.md).
- **Title painting:** Paolo Uccello's *Niccolò Mauruzi da Tolentino at the Battle of San Romano* (c. 1438-1440, National Gallery, London), public domain, cropped/resized to 1920x1080. Provenance in [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md); reproducible crop in [`tools/build_title_art.py`](../tools/build_title_art.py).
- **Fonts:** Cinzel, Cinzel Decorative and EB Garamond, SIL Open Font License 1.1, in `assets/fonts/`.
- **3D art:** campaign terrain/water shaders, low-poly settlements, army banners and soldiers, and the battle terrain are built procedurally in `src/main.cpp`. The generated crest textures are also used as camera-facing billboards on 3D army and battle banners.

No heraldry clip-art, stock art, Total War art, AI image generators or other third-party art assets are used.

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
| `assets/ui/cards/unit_pikes.png`, `unit_swords.png`, `unit_crossbows.png`, `unit_cavalry.png` | 160 x 112 each | Illustrated unit cards for the four engine base types; from v1.32.0 data units reuse the card for their `battle_type` |
| `assets/ui/cards/building_market.png`, `building_walls.png`, `building_barracks.png` | 160 x 112 each | Illustrated cards for the three base building entries (extra catalogue buildings use the generic fallback card from v1.30.0) |
| `assets/ui/game_icon.png` | 512 x 512 | Four-colour game icon: window/taskbar, desktop shortcut |
| `assets/ui/game_icon.ico` | multi-size ICO | Windows executable resource icon |
| `assets/ui/wood.jpg` | 512 x 512 | Dark walnut grain for bars, cards and dialog frames |
| `assets/ui/parchment.jpg` | 512 x 512 | Aged vellum for province and battle company panels |
| `assets/ui/corner_tl.png`, `corner_tr.png`, `corner_bl.png`, `corner_br.png` | 128 x 128 each | Gold corner flourishes for cards and dialogs |
| `assets/ui/divider.png` | 512 x 32 | Gold rule with a central diamond for panel headers |
| `assets/ui/title_background.jpg` | 1920 x 1080 | Main-menu background: Uccello's Battle of San Romano (public domain) |

### Where they appear

- Power-selection cards use the four base crests for slots 0–3; powers at index 4+ (v1.34.0, e.g. the Duchy of Milan) use the monogram/colour-circle fallback, and no new crests were generated.
- The campaign top bar and battle top bar use the player's/attacker's crest.
- The campaign army banners and battle company banners carry the crest as a 3D billboard above the flag.
- The battle selected-company panel shows a framed illustrated unit card for the selected company's `battle_type`; from v1.32.0 extra data units reuse the card for their archetype. The old company-type icon is the fallback if a card file is missing.
- The four-colour roundel is the window/taskbar icon, Linux desktop shortcut icon and embedded Windows `.exe` icon.
- The title painting sits behind a dark overlay, the emblem and the power cards on the main menu (the base four use the four crests; a fifth card uses its monogram; v1.34.0).
- Family-tree nodes show a framed portrait at the left (dead characters dimmed; a gold frame still marks an army commander); the pre-battle/siege confirmation dialog shows the attacker's and defender's general portraits beside the general line (a garrison-only defender has none); the Army Roster shows the commanding general's portrait.
- The Workshops of Italy (BUILD) overlay shows an illustrated building card beside each Market, Walls and Barracks row; the existing text, costs and buttons are unchanged.
- The Army Roster overlay shows framed unit cards in pages of four (all data company types from v1.32.0; empty types dimmed; `[`/`]` and `Page x / y` when N > 4), with the general's portrait on the left. With the base four it is one page.
- Walnut frames are used for the campaign/battle top bars, power cards, attack/victory dialogs and toasts; vellum panels are used for the province and selected-company panels; gold corner flourishes and dividers are laid over those frames.
- Cinzel (engraved capitals), Cinzel Decorative (main titles and battle results) and EB Garamond (body, labels, buttons and numbers) give the interface its period look. DejaVu remains the fallback if an OFL font file is missing.
- If a texture file is missing, the game falls back to earlier procedural UI: portraits to a letter medallion, unit cards to the company icon, building cards to a coloured card, and other textures to the circle/letter and text-only UI. The images are not required for the rules or headless tests.

## Design notes

- The crests are stylised, original medallions, not reproductions of specific historical coats of arms. They use the game's four base power colours plus gold, dark rims and simplified symbols: fleur-de-lis (France), winged lion of St Mark (Venice), crossed keys and tiara (Papal States), three-towered castle (Castile/Spain).
- The roundels, gloss, rim rivets and symbols are drawn at 4x supersampling with Pillow and downscaled for smooth edges. All coordinates are in `tools/build_art.py`.
- The icons are symmetrical enough to read at selected-panel size; they are intentionally neutral about the four base powers. v1.34.0 adds no new crest art; new powers use the monogram/colour fallback (the 1521 Duchy of Milan uses a purple circle with `D`).
- Portraits are original stylised faces (varied hair, headwear, beards, collars, clothing and muted period palettes) drawn at 4x supersampling and indexed deterministically by sex and an FNV-1a hash of the name; they are not historical likenesses and no save field stores a portrait id. Unit cards illustrate the four engine base types and building cards the three building lines; both are presentation only, and v1.32.0 data units reuse a unit card by `battle_type` without generating new art. The contact sheet is `docs/screenshots/cards-contact-sheet.png`.
- 3D art stays low-poly and procedural: houses, walls, towers, banners, soldiers, pikes, shields, crossbows, horse bodies/riders, terrain and trees (where added) are code-built meshes. This keeps the art original, file-light and easy to regenerate without a modelling toolchain.

## Regenerating

```sh
python3 tools/build_art.py          # crests, icons, game icon, wood/parchment/ornaments
python3 tools/build_cards.py        # 56 portraits, 4 unit cards, 3 building cards, contact sheet
python3 tools/build_title_art.py    # downloads and crops the public-domain title painting
```

`build_art.py` requires Python 3.10+, Pillow and NumPy (development-only). `build_cards.py` requires Pillow (run from the repository root) and is deterministic. `build_title_art.py` additionally needs network access to Wikimedia Commons. The generated/derived files and the contact sheet are committed, so the game builds and runs without Python or network access.

## Licence

The crests, icons, portraits, unit and building cards, UI textures, generated 3D meshes, shaders, UI layout and writing are original project work under CC BY-NC-SA 4.0 plus the source-availability requirement. See [LICENSE](../LICENSE) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

Non-original visual inputs: the public-domain Natural Earth coastline (see [DATA_SOURCES.md](DATA_SOURCES.md)); the public-domain Uccello painting used only as the title background; and the OFL-licensed Cinzel/Cinzel Decorative/EB Garamond fonts. No Total War art, AI-generated images or stock art are used.
