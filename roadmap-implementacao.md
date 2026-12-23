# Roadmap de Implementação — Baldubox

> Derivado de `plano-rpg-sandbox-mmo.md`. Organiza o passo a passo em ordem de execução,
> começando pelo Sprint 0 (semanas 1–2 do M0) e seguindo até o beta.
> Legenda: `[ ]` a fazer · `[~]` parcial · `[x]` concluído.

**Estado verificado em 22/12/2026**

| Item | Situação |
|---|---|
| Engine | UE 5.9.0 instalado em `A:\Epic UE 5\UE_5.9` (registrado no registro como `5.9`) |
| Projeto | `Baldubox.uproject` com módulo C++ `Baldubox` (`Source/` criado na §2.3) |
| Conteúdo | `Content/` vazio (só `Developers/IgorMarinho/Collections`) |
| Spec do M0 | `docs/m0-spec.md` v1.0 — números fechados; decisões D-01…D-12 registradas em 22/12/2026 |
| Repositório | git inicializado; commit `8df3d1c` (docs, config e Git/LFS) |
| Toolchain | VS 2026 Community + MSVC 14.52.37025 + Windows SDK 10.0.26100 + UBT (14.51 foi banido pelo UBT; VS atualizado em 22/12) |
| CMake | 4.5.2 instalado em `C:\Program Files\CMake\bin` (22/12/2026) |
| RulesCore | módulo UBT + lib CMake; 7 módulos, 48 testes verdes (23/12/2026) |

---

## 1. Decisões a travar antes de codar

- [ ] **`RulesCore` independente de UE:** C++ puro (C++20, sem exceções/RTTI/iostream, só inteiros),
      compilado por CMake para os testes com Catch2 e por UBT para o jogo.
- [ ] **GAS x `RulesCore`:** `RulesCore` é o dono único da economia de ações, condições, dano e
      orçamento de encontro. GAS (se usado) só espelha estado para UI/anim/FX. Para o M0,
      preferir runtime próprio simples (componentes/UObject) e adiar GAS para o M1.
- [ ] **Roster do M0:** Guerreiro + Ranger (com pet Lobo). Mago e Clérigo ficam para o M1.
- [ ] **Engine:** manter UE 5.9 (o plano pede 5.4+; tutoriais antigos podem ter APIs diferentes).
- [x] **Fonte de verdade das regras:** `docs/m0-spec.md` (números fechados, v1.0) antes dos testes.
- [ ] **git + Git LFS** desde o primeiro commit (assets binários da UE).

---

## 2. Sprint 0 — Fundação (semanas 1–2 do M0)

Objetivo: projeto compila C++, `RulesCore` existe com suíte de testes passando sem UE, e a
engine consome `RulesCore` num teste de fumaça. Nada de gameplay ainda.

### 2.1 Repositório e versionamento

- [ ] `git init` na raiz do projeto.
- [ ] Criar `.gitignore` cobrindo: `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`,
      `.vs/`, `*.sln`, `*.vcxproj*`, `*.user`, `*.opensdf`, `*.sdf`, `*.pdb` (fora de `Source/`).
- [ ] `git lfs install` e criar `.gitattributes` com LFS para `*.uasset`, `*.umap`, `*.png`,
      `*.jpg`, `*.tga`, `*.wav`, `*.fbx`, `*.obj`, `*.mp4`, `*.psd`.
- [ ] Primeiro commit: `plano-rpg-sandbox-mmo.md`, `roadmap-implementacao.md`, `.uproject`,
      `Config/` e `.gitignore`/`.gitattributes`.
- [ ] (Opcional) Criar repo remoto privado e fazer `git push`.

### 2.2 Spec do M0 (`docs/m0-spec.md`) — concluída (v1.0, 22/12/2026)

Preencher os números que o `RulesCore` vai testar:

- [x] Arena do M0: dimensões em tiles, obstáculos, níveis de altura, cobertura e superfícies. (§7: 24×16, mapa com níveis 0/1,5/3,0 m, muretas/pilares/muros, água/gelo/graxa/fogo)
- [x] Convenções: `1 tile = 1,5 m = 150 uu = 5 ft`; movimento base 6 tiles (9 m); 8 direções. (§1 CONV-01…11)
- [x] Guerreiro nível 1–2: Second Wind, Estilo de Luta, Action Surge, Empurrar, Derrubar, Riposte. (§8.1 CHR-F; manobras no nível 2 = D-01/D-04)
- [x] Ranger nível 1–2: Marca do Caçador, Tiro Certeiro, pet Lobo (HP, CA, iniciativa, comandos). (§8.2–8.3 CHR-R/CHR-W)
- [x] Inimigos do M0: 1 inimigo comum (ex.: goblin) + 1 chefe/elite, com CR, HP, CA, ataques. (§9: Goblin, Hobgoblin elite, Bugbear chefe)
- [x] Tabela de orçamento de XP (`base_solo`) por nível de personagem (SRD 5.1). (§10 ENC-01…11; atenção: a tabela de dificuldade **não** está no SRD 5.1 — é regra do projeto, D-05)
- [x] Regras de timeout (40 s/60 s, 2 turnos perdidos = Esquivar), janela de reação (5 s). (§11 TIME-01…09)
- [x] Formato do log de rolagens (campos e ordem). (§12 LOG; JSON Lines, 22 campos em ordem fixa)

### 2.3 Converter o projeto para C++ — concluída (22/12/2026)

- [x] Criar `Source/Baldubox.Target.cs` (`Type = Game`, `ExtraModuleNames = { "Baldubox" }`).
- [x] Criar `Source/BalduboxEditor.Target.cs` (`Type = Editor`, `ExtraModuleNames = { "Baldubox" }`).
      Ambos usam `BuildSettingsVersion.V8` e `IncludeOrderVersion.Unreal5_9`: com V5 a geração de
      project files falha porque os defaults de warning divergem do alvo base `UnrealEditor` no 5.9.
- [x] Criar módulo primário:
  - `Source/Baldubox/Baldubox.Build.cs` (dependências: `Core`, `CoreUObject`, `Engine`, `InputCore`, depois `RulesCore`);
  - `Source/Baldubox/Private/BalduboxModule.cpp` com `IMPLEMENT_PRIMARY_GAME_MODULE`;
  - `Source/Baldubox/Public/Baldubox.h`.
- [x] Adicionar no `Baldubox.uproject` o bloco `Modules` com `{ "Name": "Baldubox", "Type": "Runtime", "LoadingPhase": "Default" }`.
- [x] Não habilitar plugins ainda (GAS, EnhancedInput, CommonUI entram só quando usados).
- [x] Gerar arquivos de projeto Visual Studio:
      `Build.bat -ProjectFiles -Project="A:\Projetos UE5\Baldubox\Baldubox.uproject" -Game -Rocket -Progress`
      (gera `Baldubox.sln`/`.slnx` e `.vsconfig`; os `.sln*`/`.slnx` ficam fora do git).
- [x] Compilar o editor:
      `Build.bat BalduboxEditor Win64 Development -Project="A:\Projetos UE5\Baldubox\Baldubox.uproject" -WaitMutex -NoHotReloadFromIDE`
      → `Result: Succeeded`, `Binaries/Win64/UnrealEditor-Baldubox.dll` gerado. O `-NoHotReloadFromIDE`
      foi necessário porque o editor já estava aberto com Live Coding ativo.

**Aceite:** build do editor sem erros em 22/12/2026; módulo carregado no log confirmado na §2.6.
O aviso "MSVC 14.52 não é uma versão preferida" é esperado: o 14.51 original está
banido pelo UBT 5.9 e o VS foi atualizado para o 14.52 (fora da lista de banidos).

### 2.4 Instalar CMake e criar o `RulesCore` standalone

- [x] Instalar CMake (`winget install --id Kitware.CMake -e`) e confirmar `cmake --version` → 4.5.2 em
      `C:\Program Files\CMake\bin` (já no PATH de máquina; terminais abertos antes da instalação precisam ser reiniciados).
- [x] Estrutura:

```
Source/RulesCore/                 # módulo UBT (fonte única dos .h/.cpp puros)
  RulesCore.Build.cs              # depende só de "Core"
  Public/RulesCore/               # headers puros (sem includes de UE)
  Private/RulesCore/              # .cpp puros (sem includes de UE)
  Private/RulesCoreModule.cpp     # único arquivo com UE: IMPLEMENT_MODULE
Tests/RulesCore/
  CMakeLists.txt                  # lib estática + executável de teste Catch2
  test_*.cpp
  third_party/ ou FetchContent    # Catch2 v3 (FetchContent baixa na 1ª configuração)
```

- [x] `CMakeLists.txt`: compilar `Source/RulesCore/Private/RulesCore/*.cpp` + `Tests/RulesCore/test_*.cpp`
      (excluindo `RulesCoreModule.cpp`), `include dir = Source/RulesCore/Public`, ligar Catch2 v3.9.1 via
      `FetchContent` (baixado na 1ª configuração) e registrar no CTest via `catch_discover_tests`.
- [x] Criar `rulescore_api.h` com fallback de exportação:
      `#ifndef RULESCORE_API` → `#define RULESCORE_API` (UBT define `RULESCORE_API` nas compilações UE;
      o CMake usa o fallback vazio). Anotar funções/classes públicas com `RULESCORE_API` para linkar entre módulos DLL no editor.
- [x] Criar `Source/RulesCore/RulesCore.Build.cs` e `RulesCoreModule.cpp` (`IMPLEMENT_MODULE(FDefaultModuleImpl, RulesCore)`).
- [x] Adicionar `"RulesCore"` como dependência do módulo `Baldubox`.
- [x] Confirmar que `RulesCoreModule.cpp` é o **único** arquivo de `Source/RulesCore/` que inclui headers da UE
      (grep: apenas `"Modules/ModuleManager.h"` nele).

**Aceite:** `cmake -S Tests/RulesCore -B build-rulescore && cmake --build build-rulescore --config Release && ctest --test-dir build-rulescore -C Release`
passa sem UE: **6/6 testes verdes** (23/12/2026) com `test_dice.cpp` (DICE-01…05, DICE-10 e os vetores da §2).
O editor também recompila com `UnrealEditor-RulesCore.dll` + `UnrealEditor-Baldubox.dll` (`Result: Succeeded`).

Nota: os títulos dos casos de teste são ASCII — acentos quebravam a descoberta de nomes do CTest com o
`catch_discover_tests` (encoding CMake ↔ Catch2).

### 2.5 Implementar `RulesCore` (nesta ordem, cada item com testes)

- [x] **`Dice`** — RNG determinístico com seed explícita (SplitMix64), `d20`, `XdY+mod`, vantagem/desvantagem,
      crítico (20 natural), falha automática (1 natural), death save (DICE-09) e `RollRecord` com expressão,
      dados, `kept`, modificador, total e `outcome`. Testes: `test_dice.cpp` (11 casos).
- [x] **`Attributes`** — 6 atributos, modificador `floor((valor-10)/2)`, bônus de proficiência por nível,
      salvaguardas, perícias, percepção passiva, iniciativa, desempate e teste contestado. Testes: `test_attributes.cpp` (7 casos).
- [x] **`ActionEconomy`** — ação, ação bônus, reação e movimento; reset no início de turno; Correr/Desengajar;
      levantar (metade do deslocamento); Action Surge 1×/descanso curto; gasto sem recurso nunca muta estado.
      Testes: `test_action_economy.cpp` (9 casos).
- [x] **`Conditions`** — caído, preso, atordoado, concentração, Downed, Ferido e Queimando; efeitos derivados;
      duração em turnos, rodadas ou ms injetados; progresso de death saves. Testes: `test_conditions.cpp` (6 casos).
- [x] **`Damage`** — 4 tipos do M0, imunidade → resistência (`floor/2`) → vulnerabilidade (`×2`), cura com teto,
      0 HP sem negativo, Ferido (metade do HP máximo), queda DMG-10/11 com todos os vetores, Downed = +1/+2 falhas.
      Testes: `test_damage.cpp` (6 casos).
- [x] **`Encounter`** — tabelas fechadas de `base_solo`/`M(k)`/`orçamento`, tetos 6 jogadores e 24 unidades,
      congelamento na abertura, reforços, custos de lacaios/veterano/HP; produto em `int64` para evitar overflow.
      Testes: `test_encounter.cpp` (6 casos).
- [x] **`Log`** — JSON Lines com 22 chaves em ordem fixa, saída determinística e texto legível.
      Testes: `test_log.cpp` (3 casos).
- [x] Regra permanente: nenhum `#include` de UE, nenhum `float`, nenhuma decisão no cliente.

**Aceite:** 48/48 testes verdes via `ctest` e editor recompilado (`Result: Succeeded`) com os sete módulos puros;
`grep` confirma que só `RulesCoreModule.cpp` inclui headers da UE. A ponte/efeito de fumaça da §2.6
foi validada no log do editor (`Baldubox.log`), encerrando o Sprint 0.

### 2.6 Ponte UE ↔ RulesCore e scripts

- [x] Criar scripts em `Tools/`:
  - `Tests-RulesCore.ps1` (configure + build + ctest);
  - `Build-Editor.ps1` (chama `Build.bat BalduboxEditor Win64 Development ...`).
- [x] No módulo `Baldubox`, criar um teste de fumaça: em `StartupModule`, rolar um d20 com seed fixa
      via `RulesCore` e logar com `UE_LOG(LogTemp, Display, ...)`; imprimir também o `RollRecord`.
      Isolado por `WITH_BALDUBOX_SMOKE_TEST` (desligado por padrão) para não poluir o log do jogo.
- [x] Compilar, abrir o editor e conferir a linha no log (`Saved/Logs/Baldubox.log`):
      `[Baldubox/RulesCore smoke] seed=0xE220A8397B1DCDAF expr=1d20+5 dice=16 kept=16 mod=5 total=21`.
- [x] Commit do Sprint 0.

**Aceite do Sprint 0:** suíte do `RulesCore` verde sem UE (48/48); editor compila e abre; rolagem de teste
aparece no log com seed; commit com LFS concluído. O log de fumaça ficou **isolado** por macro,
não removido — reativável com `PublicDefinitions.Add("WITH_BALDUBOX_SMOKE_TEST=1")` no módulo `Baldubox`.

---

## 3. M0 — Protótipo de combate (semanas 3–10)

Critério geral do M0: **"você joga 20 minutos e quer jogar mais 20."**

### Semanas 3–4 — Grid, movimento, linha de visão, cobertura e altura

- [ ] `RulesCore`: coordenadas de grid, 8 direções, distância, custo de movimento/terreno difícil,
      consultas de LoS/cobertura/altura sobre um grid puro (`GridMap`).
- [ ] Testes de grid (movimento, bordas, bloqueio, cobertura, altura).
- [ ] UE: componente/ator de grid no mapa (visualização em debug), personagem com movimento por tiles,
      câmera isométrica com rotação e zoom (input).
- [ ] Pré-visualização de alcance e caminho ao passar o mouse; linha de visão e cobertura desenhadas.
- [ ] Altura: +2 de dano por 3 m de queda; desvantagem em ataque à distância morro acima; cobertura +2/+5/total.

**Aceite:** personagem anda no grid e vê/é visto corretamente com cobertura e altura.

### Semanas 5–6 — Habilidades, atributos e economia de ações

- [ ] Runtime de habilidades na UE: definição de habilidade, alvo, alcance, formato de área,
      teste de resistência, dano, condições e custo (ação/bônus/reação). Tudo resolve em `RulesCore`.
- [ ] Dados das habilidades do M0 conforme `docs/m0-spec.md` (começar por Second Wind, Action Surge,
      Marca do Caçador, Tiro Certeiro, Empurrar, Derrubar, Riposte).
- [ ] Atributos/recursos do personagem expostos para UI e animação (ponte, não segunda fonte de verdade).
- [ ] Log de combate por habilidade (custo, alvo, rolagens, dano, condições).

**Aceite:** habilidade consome o recurso correto e é bloqueada sem ele; log mostra a regra aplicada.

### Semanas 7–8 — Turnos, iniciativa, timers, reações e classes

- [ ] Turn manager: iniciativa `d20 + mod. DES` (desempate por DES), rodadas, início/fim de turno
      (reset de ação/bônus/movimento, tick de condições e concentração).
- [ ] Timer de turno (40 s, 60 s em solo), botão "Pronto", regra de timeout (2 turnos perdidos → Esquivar).
- [ ] Janela de reação de 5 s com prompt e auto-resposta configurável.
- [ ] Guerreiro completo (níveis 1–2 do M0) e Ranger com pet Lobo: iniciativa própria, comandos
      com ação bônus (Atacar/Ajudar/Recuar), IA defensiva sem comando.
- [ ] Máquina de estados da bolha: `idle → tensão → aberta → rodadas → resolução → cooldown` (versão solo:
      detecção por distância/LoS, congelamento do orçamento na abertura, cooldown de 10 s).
- [ ] `Encounter` conectado: orçamento calculado na abertura e reforços anunciados se entrar alguém depois (quando houver grupo).

**Aceite:** combate 1v2 completo com pet agindo por iniciativa própria.

### Semana 9 — IA utility-based

- [ ] IA com pontuação de ações (dano, chance de morte, segurança, cobertura, altura, LoS, condições)
      com a avaliação pura e testável em `RulesCore`/lib pura.
- [ ] Inimigo comum + chefe/elite usando o terreno; visualização de debug da ação escolhida.
- [ ] Testes de decisão (não trava, não escolhe ação inválida, respeita custos).

**Aceite:** IA usa terreno e não trava.

### Semana 10 — UI, câmera, dados 3D, arena e tuning

- [ ] Hotbar com custo explícito (ação/bônus/reação), slots de magia/recurso, indicador de concentração com cancelar.
- [ ] Ícones de condições com duração; tooltip citando a regra (não só o número).
- [ ] Frame do pet/familiar; log de combate completo e exportável.
- [ ] Overlay de dados 3D no mundo; inspeção por hover; transição suave entre câmera de exploração e de combate.
- [ ] Arena do M0 montada; sessão de playtest de 20+ minutos; ajustes de números.

**Aceite:** loop de 20 minutos divertido; achados de playtest registrados para o M1.

---

## 4. Pós-M0 — Marcos seguintes

### M1 — Vertical slice (3–4 meses)
- [ ] Consolidar aprendizados do M0 (o que fica, o que refatora; decidir GAS definitivamente).
- [ ] Mago (familiar Corvo) e Clérigo (Arma Espiritual) com segunda unidade e concentração.
- [ ] Habilidades data-driven (níveis 1–5 do documento); condições restantes.
- [ ] Loot por contribuição, inventário, equipamento, ouro; save/load determinístico.
- [ ] Uma dungeon instanciada (ex.: Mina Abandonada) e criação mínima de personagem.
- [ ] Testes headless de combate completos; build jogável de ponta a ponta.

### M2 — Servidor dedicado e persistência (2–3 meses)
- [ ] Servidor dedicado headless por zona; autoridade total do servidor sobre regras e RNG.
- [ ] Gateway (auth, sessão, transferência de zona); cliente só envia intenção e anima.
- [ ] Replicação de estado de turno/bolha para até 8 jogadores (reavaliar Iris x Replication Graph no 5.9).
- [ ] Persistência assíncrona (Postgres + Redis) fora do tick de combate.
- [ ] Serviço/back-end em Go + gRPC; login com EOS.

### M3 — Zona 1 e sandbox v1 (4–6 meses)
- [ ] Vale de Aldevar com World Partition e Data Layers; zonas independentes de 64 jogadores.
- [ ] Economia: fontes e sumidouros, leilão local, caravanas físicas, telemetria de inflação.
- [ ] Craft (5 profissões, 3 tiers), moradia (lotes, módulos, imposto, permissões).
- [ ] Save/persistência de mundo; eventos de mundo com aviso prévio.

### M4 — Facções, PvP e social (4–6 meses)
- [ ] 3 facções + neutros, território, guerra com janela agendada, PvP por flag em zona de fronteira.
- [ ] Crime, notoriedade, prisão, itens roubados, reputação por facção/cidade.
- [ ] Chat por canais, grupo/raid, guilda, amigos, correio, LFG, mapa, lista de eventos.

### M5 — Beta fechado (3–6 meses)
- [ ] Telemetria e balanceamento; acessibilidade (remapeamento, escala de UI, daltônico, auto-resposta).
- [ ] Revisão jurídica: só SRD 5.1 (CC-BY 4.0) com atribuição, sem marcas registradas.
- [ ] Hardening, anti-cheat (EAC opcional), operação em VPS.

---

## 5. Cuidados técnicos (repetir sempre que relevante)

- **Não copiar o documento ao pé da letra onde ele se contradiz:** decisões e custos de ação
  ficam no `RulesCore`; GAS/UE só apresentam.
- **Regras nunca no cliente:** mesmo no single-player, o cliente só pede e anima o resultado.
- **Determinismo:** RNG com seed, aritmética inteira, log auditável de toda rolagem.
- **Não cortar a economia de ações do 5e** (Action Surge, Cunning Action etc.).
- **Não criar módulos UE demais no M0:** `Baldubox` + `RulesCore` bastam; `GameCore`, `Combat`,
  `Social`, `UI`, `Net` só quando cada um tiver razão própria de existir.
- **LFS antes de qualquer asset binário**; nunca commitar `Saved/`, `Intermediate/`, `Binaries/`, `DerivedDataCache/`.
- **Monolito x modular no editor:** funções/classes do `RulesCore` usadas por outros módulos precisam de `RULESCORE_API`.
- **`RulesCore` compila em dois lugares** (CMake e UBT): ao adicionar um `.cpp` puro, incluir no `CMakeLists.txt`;
  arquivos de teste moram só em `Tests/RulesCore/`.

---

## 6. Primeiro dia — ordem prática

1. `git init` + `.gitignore` + LFS + commit inicial.
2. Criar `docs/m0-spec.md` (pelo menos arena, Guerreiro, Ranger e inimigos). — **feito** (v1.0)
3. Criar módulos `Baldubox` e converter o `.uproject` para C++; compilar o editor. — **feito** (§2.3; reiniciar o editor para confirmar o módulo carregado)
4. Instalar CMake; criar `Tests/RulesCore/` + CMake + Catch2; fazer o primeiro teste de `Dice` passar. — **feito** (CTest 6/6; §2.4)
5. Implementar `Dice` → `Attributes` → `ActionEconomy` e fechar o Sprint 0. — **feito** (7 módulos, 48 testes verdes; smoke UE ↔ RulesCore no log; §2.6 concluída).
