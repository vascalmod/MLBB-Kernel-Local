# Menu.h — UI/UX Refactor

**Scope:** presentation layer only (`namespace Menu`). No feature logic, no
preference keys, no public symbols, no global state semantics changed.

## What changed, by area

| Area | Before | After |
|---|---|---|
| Style/theme | Colours written inline in `ApplyPremiumTheme` + scattered `PushStyleColor` calls all over the pages | One `Menu::Theme` block: palette, spacing, radii, touch metrics + `Theme::S()` scale helper |
| Navigation | 6 flat buttons, same visual weight; `Exit` was a tab (`page == 6`) that fired instantly | 5 pill nav items + a visually separated destructive `Exit` button with a confirm dialog; per-tab animated fill |
| Header | Only the OS window title (`@vascalvip \| MLBB (...)`) | In-window header: `MOD MENU`, subtitle with backend mode, live `ACTIVE`/`IDLE` badge |
| Footer | none | Status bar: active-feature count, current page `N/5`, `REC` indicator while screen recording |
| Section titles | `ImGui::Text` + `Separator` repeated ~10× | `DrawSectionHeader()` / `DrawSubHeader()` (accent spine, icon, hairline) |
| Layout | Long unstructured checkbox/table dumps | `DrawCard()` panels group related controls; grids replace the old tables |
| Toggles | `CheckboxWithChange` / `SquareCheckboxWithChange` per control | `DrawToggle()` / `DrawToggleGrid()`: full-row touch target, custom check, `ON`/`OFF` badge, accent spine |
| Sliders | `SliderInt` + duplicated `g_Preferences.set(...)` per line | `DrawPrefSliderInt/Float()` — label left, control right, one persist call |
| Exit | `page == 6` → immediate `wantToExit` | Confirm modal → same `p_showMenu = false; wantToExit = true;` |
| Animations | none | `static float` eased tab fill (delta-time based, no allocations) |

## Preserved exactly

* Every bound variable: `Features::Minimap::*`, `Features::ESP::*`,
  `Features::Skill::*`, `Features::FOV::*`, `g_Lang`, `g_ShowFPS`,
  `fpsPosX/Y`, `g_recordingBitrateMbps`, `g_isRecording`.
* Every preference key, including the historical quirk that the Minimap
  `Enable` toggle stores under **`"Minimap Icon"`**.
* Every callback's write semantics (`g_Preferences.set(key, value)`).
* `CheckboxWithChange`, `SquareCheckboxWithChange`, `StartScreenRecord`,
  `StopScreenRecord`, `T()`, `ApplyPremiumTheme()` — same names, same work.
* The whole Room Info page body (player card, role table, Top 10 / predicted
  picks, `RoomInfo()` calls) is byte-identical to the original.
* The FPS overlay is unchanged.
* Exit behaviour: menu hidden, `wantToExit = true`, `p_showMenu` cleared.

## Notes / follow-ups

* `AY_OBFUSCATE(...)` string literals became plain `static const char*` label
  tables so the new helpers can take them as data. If the obfuscator must cover
  UI labels too, route the label arrays back through `AY_OBFUSCATE` — preference
  keys are passed separately and stay identical either way.
* Navigation sits on one horizontal row (5 tabs + Exit). If a device is narrow
  enough that tab labels drop to icon-only, `DrawNavItem` already degrades
  gracefully; a two-row nav is the alternative if labels must always be visible.
* No runtime, touch or frame-cost testing was possible here (no NDK, no game
  binary, no ImGui checkout in the sandbox) — the header was checked with a
  syntax/API pass against a stubbed ImGui interface.
