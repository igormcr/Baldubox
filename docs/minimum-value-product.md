# Minimum Value Product — Baldubox

> **Version:** 1.0 — defined 23/12/2026
> 
> **Goal:** Define the minimum set of features that delivers the core value proposition
> of Baldubox to players, enabling validation before investing in the full roadmap.

---

## 1. Value Proposition

The core value of Baldubox is: **"Tactical turn-based combat that's fun in short sessions, before any server or world persistence."**

The Minimum Value Product must deliver this value in the shortest time possible, so playtesters can answer: *"After 20 minutes, do I want to play 20 more?"*

---

## 2. MVP Success Criterion (Single Metric)

> **You play 20 minutes and want to play 20 more.**

This is the **single metric** that defines MVP success. All features included in the MVP must be justified by how they contribute to this metric. Anything that doesn't help achieve it (or actively harms it) is out of scope for M0.

---

## 3. MVP Scope — What's Included

The MVP delivers a **single-player prototypical combat experience** with these elements:

| Category | Deliverable | Notes |
|---|---|---|
| **Grid & Movement** | 24×16 tile grid, 8 directions, Chebyshev distance, terrain difficulty, height levels (0/1/2) | Grid arena pre-built (see `docs/m0-spec.md` §7) |
| **Core Rules** | D&D 5e-inspired economy: 1 ação, 1 ação bônus, 1 reação, movimento; Action Surge, Second Wind | All resolved by `RulesCore` (C++ puro, sem UE) |
| **Two Playable Characters** | Guerreiro (Lvl 1–2) + Ranger with Wolf pet | Both fully implemented in `RulesCore` with all abilities |
| **Basic Enemies** | Goblin, Hobgoblin elite, Bugbear chefe | Stat blocks from `docs/m0-spec.md` §9 |
| **Encounter Budget** | XP-based encounter scaling (`base_solo × k^0.9`), frozen at bolha opening | `docs/m0-spec.md` §10 |
| **Conditions & Damage** | Caído, Queimando, Downed, death saves, resistência/vulnerabilidade | `docs/m0-spec.md` §5 |
| **Grid Interactions** | LoS, cobertura, superfícies (fogo/água/gelo/graça), altura ±2 | `docs/m0-spec.md` §6 |
| **Smoke Test Bridge** | UE ↔ RulesCore integration: seed-based d20 roll logged on startup | `roadmap-implementacao.md` §2.6 |
| **UI Hotkey + Log** | Hotbar with explicit action costs (ação/bônus/reação), combat log with 22 fields | `roadmap-implementacao.md` §3.10 |

**Out of scope for MVP:**
- Multiplayer / netcode
- World persistence / saving/loading
- Other classes (Mago, Clérigo)
- Crafting, economics, factions
- Custom character creation
- Editor tools, camera polish, 3D assets
- AI beyond basic decision making

---

## 4. MVP Feature Set — Traceability

Each MVP feature traces back to the success criterion ("20 min → want 20 more"). Below is the mapping from the existing roadmap:

| Roadmap Section | MVP Delivery | Success Criterion Contribution |
|---|---|---|
| **Sprint 0** (wks 1–2) | Project setup, `RulesCore`, C++ modules, UE build, smoke test | Foundation: without this, nothing runs |
| **Sprints 3–4** (wks 3–4) | Grid, movement, LoS, cobertura, altura | Player walks and sees correctly → enables combat engagement |
| **Sprints 5–6** (wks 5–6) | Habilidades runtime, atributos, custos de ação/bônus/reação | Ability consumes resource & blocks without it → meaningful turns |
| **Sprints 7–8** (wks 7–8) | Turn manager, iniciativa, timer, reações, Guerreiro + Ranger + pet | 1v2 combat with pet acting → core loop is fun |
| **Sprint 9** (wk 9) | IA utility-based, 1 inimigo + 1 chefe | IA uses terrain, não trava → combat feels alive |
| **Sprint 10** (wk 10) | Hotbar, alvo, dados 3D, log, arena, tuning | 20-min loop divertido → metric passed |

All 48 `RulesCore` tests pass without UE, and the smoke test appears in the editor log — this is the technical foundation of the MVP.

---

## 5. Out of Scope for M0 (Explicit)

To protect the MVP focus, these are explicitly **not** included:

- Multiplayer replication or netcode
- Character creation / progression beyond pregenerated L1–2
- Classes: Mago, Clérigo, Ladino, Monge
- World map, zones, persistence
- Economy: crafting, gold, taxation, moradia
- PvP or open-world PvE
- Cinemáticas de diálogo ou social systems
- Advanced UI: tooltips, animations, accessibility
- 3D assets, animation retargeting, LOD, Nanite
- Dedicated server or headless multiplayer
- GAS (Gameplay Ability System) — own simple runtime remains

These are deferred to M1 (vertical slice) or later.

---

## 6. Definition of Done for MVP

The MVP is complete when **all** of the following are satisfied:

- [ ] **Build compiles** — `Build.bat BalduboxEditor Win64 Development` succeeds
- [ ] **RulesCore test suite** — `ctest` shows 48/48 tests verdes (already confirmed 23/12/2026)
- [ ] **Smoke test** — Editor log contains: `[Baldubox/RulesCore smoke] seed=0x... expr=1d20+5 dice=16 kept=16 mod=5 total=21`
- [ ] **Grid navigation** — Guerreiro can move across the 24×16 arena, respecting terrain, height, LoS, cobertura
- [ ] **Two characters playable** — Guerreiro + Ranger with Wolf pet, both with full ability sets (Second Wind, Action Surge, Marca do Caçador, Tiro Certeiro, etc.)
- [ ] **Basic combat loop** — Player takes a turn, enemy acts, initiative order repeats, combat resolves in ~20 minutes
- [ ] **Encounter budget** — Single encounter (1 goblin + 1 hobgoblin elite) fits within `base_solo(1) × 1^0.9 = 100 XP`; composition validated
- [ ] **Conditions work** — Caído, Queimando, Downed, death saves all function per `docs/m0-spec.md`
- [ ] **Playtest record** — A 20-minute playtest session is logged (notes, findings, whether the metric was met)

---

## 7. Post-MVP Path (What Comes Next)

Once the MVP success criterion is met, the project moves to **M1 (Vertical Slice)**:

| Area | M1 Goal |
|---|---|
| Classes | Add Mago (familiar Corvo) + Clérigo (arma espiritual) |
| Gameplay | Data-driven skills (levels 1–5), conditions restantes |
| Persistence | Save/load determinístico, loot por contribuição |
| Dungeon | 1 instanciada (Mina Abandonada) + criação mínima de personagem |
| Tech | Headless combate testes, build jogável ponta a ponta |
| Decision | Definitively decide on GAS adoption |

The MVP documentation (`docs/minimum-value-product.md`) is the reference that protects scope during this transition — anything not explicitly supporting the 20-min metric goes to the backlog or M1.

---

## 8. References

- `plano-rpg-sandbox-mmo.md` — Visão e pilares do projeto
- `roadmap-implementacao.md` — Etapas e marcos (Sprint 0 já concluído)
- `docs/m0-spec.md` — Spec numérica fonte de verdade (v1.1, 22/12/2026)
- `roadmap-implementacao.md` §2 — Sprint 0 checklist (todos os itens `[x]`)
- `roadmap-implementacao.md` §3 — Critério M0: "você joga 20 minutos e quer jogar mais 20."

---