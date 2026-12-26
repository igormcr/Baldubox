# Spec numérica do M0 — fonte de verdade das regras

> **Status:** v1.2 — **superfícies dinâmicas e combos de BG3**: camada de superfícies sobre os tiles (fogo, água, gelo, graxa, veneno), água eletrificada (1d4 de raio/turno) e conversões entre superfícies (§6.1–§6.2, GRID-11/GRID-14, D-23); pulo, empurrar, arremessar, ajudar, dip, queda, prono, downed, altura, ameaça e superfícies seguem Baldur's Gate 3 (§4A, §5, §6); D-01…D-12 confirmadas em 22/12/2026 e **D-13…D-23 propostas** (§14) · **Alvo:** M0 — níveis 1–2, single-player
> **Regra de ouro:** este documento é a única fonte dos números. `RulesCore` implementa; os testes em
> `Tests/RulesCore/` provam. Mudou o número? Muda aqui, registra a decisão na §14 e muda o teste.
>
> **Convenções deste documento**
> - IDs (`CONV-03`, `ACT-12`, `JMP-04`, `SHV-06`, `THR-03`, `ENC-04`…) são citados nos nomes dos testes: `TEST_CASE("SHV-06 empurrar: Atletismo vs CD passiva")`.
> - A §14 registra as decisões fechadas (D-01…D-12) e as propostas da revisão BG3 (D-13…D-23).
> - **"BG3"** = regra de Baldur's Gate 3 (referência de mecânica do jogo; texto próprio, sem copiar conteúdo protegido do jogo). **"SRD"** = D&D 5e SRD 5.1 (CC-BY 4.0). **"Projeto"** = regra/decisão própria do Baldubox (inclui adaptações de grid do BG3 onde o jogo não publica fórmula ou usa metros contínuos).
> - Onde a regra diz **(BG3)** ela reproduz o jogo; onde diz **(Projeto)** é adaptação numérica fechada nesta spec. As divergências conscientes em relação ao BG3 estão listadas no fim da §14.
> - Nível = nível de personagem (1–2 no M0). `k` = número de jogadores na abertura da bolha.

---

## 0. Como esta spec vira código

1. Cada linha numerada desta spec vira **um ou mais casos de teste** Catch2 (tabela de rastreabilidade na §13).
2. `RulesCore` só recebe e devolve **inteiros** (`int32`/`int64`/`uint64`): sem `float`, sem `double`, sem relógio, sem UE.
3. O que depende de tempo real (timers, janela de reação, bolha) vive no runtime UE e **entra no `RulesCore` como eventos** já decididos (ex.: "turno expirou → encerrar turno sem agir").
4. Onde o BG3/SRD não fecha o número (ou o plano se contradiz), o valor foi decidido e está registrado na §14 (D-01…D-23). A §14 também diz o que é BG3, SRD e Projeto.

---

## 1. Convenções e aritmética (CONV)

| ID | Regra | Valor |
|---|---|---|
| CONV-01 | Tamanho do tile | 1 tile = 1,5 m = **150 uu** (X/Y) = 5 ft (SRD); distâncias do BG3 em metros convertidas para tiles: `tiles = floor(m / 1,5)` salvo fórmula própria |
| CONV-02 | Grid da arena | **24 × 16 = 384 tiles**; origem (0,0) no canto sudoeste; +x = leste, +y = norte |
| CONV-03 | Altura | 1 m = 100 uu = 10 dm (Z). Níveis da arena: **0 m, 1,5 m, 9,0 m** (0, 150, 900 uu; em dm: **0, 15, 90**). Alturas de regra são inteiras em **dm** (1 nível de 1,5 m = 15 dm) |
| CONV-04 | Direções | **8** (4 ortogonais + 4 diagonais) |
| CONV-05 | Distância entre tiles | **Chebyshev**: `max(|dx|, |dy|)`; diagonal custa 1 tile |
| CONV-06 | Modificador de atributo | `floor((valor − 10) / 2)` (tabela: 8–9 → −1 · 10–11 → 0 · 12–13 → +1 · 14–15 → +2 · 16–17 → +3 · 18–19 → +4 · 20–21 → +5) |
| CONV-07 | Bônus de proficiência (níveis 1–12) | 1–4: **+2** · 5–8: **+3** · 9–12: **+4** |
| CONV-08 | Arredondamento | Divisão inteira **para baixo** (floor), inclusive para negativos, salvo indicação contrária. `round(x)` = `floor(x + 1/2)` (meio para cima), em aritmética inteira |
| CONV-09 | Tipos no `RulesCore` | Distância em tiles (int) ou uu/dm (int); tempo em **ms** (int64); dano/HP/XP/peso (kg) em int; proibido ponto flutuante |
| CONV-10 | Alcances padrão | Corpo a corpo: **1 tile** (1,5 m). Arma à distância (arcos): alcance normal **12 tiles** (18 m) — GRID-12. Habilidades com alcance em metros: `max(1, floor(m / 1,5))` tiles (ex.: 2 m → 1 tile; 3 m → 2 tiles; 4,5 m → 3 tiles; 18 m → 12 tiles) |
| CONV-11 | Soma de dados + modificador | `total = Σ dados + modificador`; nunca negativo (mínimo 0 em dano/cura) |
| CONV-12 | Unidades de peso | Peso em **gramas (g)** (int): criaturas em kg inteiro ×1000 (ex.: goblin 35 kg = 35 000 g); armas com o valor exato (espada longa 1,35 kg = 1 350 g; espada curta 900 g). Toda fórmula de peso (SHV, THR) usa gramas |

---

## 2. RNG e dados (DICE)

Gerador único do projeto: **SplitMix64**. Toda rolagem é auditável por seed.

| ID | Regra | Valor |
|---|---|---|
| DICE-01 | Mix | `G = 0x9E3779B97F4A7C15`; `mix(z)`: `z=(z^(z>>30))*0xBF58476D1CE4E5B9`; `z=(z^(z>>27))*0x94D049BB133111EB`; retorna `z^(z>>31)` (tudo mod 2⁶⁴) |
| DICE-02 | Fluxo | `state` inicia na seed da rolagem; `next()`: `state += G`; retorna `mix(state)` |
| DICE-03 | Seed da r-ésima rolagem | `roll_seed(r) = mix(master_seed + r × G)`, `r = 1, 2, 3…` por encontro (conta **cada `RollRecord`**, inclusive dano, cura, salvaguarda e iniciativa) |
| DICE-04 | dN sem viés | `r=(UINT64_MAX mod N + 1) mod N`; `limite=UINT64_MAX−r`; repete `z=next()` até `z ≤ limite`; resultado `z mod N + 1` |
| DICE-05 | Vantagem / desvantagem | Rola **2d20**, mantém maior (vantagem) ou menor (desvantagem). Vantagem + desvantagem = cancelam → 1d20. O `RollRecord` guarda os 2 dados em `dice` e o mantido em `kept` |
| DICE-06 | Crítico (ataque) | 20 natural no dado mantido = acerto crítico; rola os dados de dano **duas vezes** e soma os modificadores **uma vez** |
| DICE-07 | Falha automática (ataque) | 1 natural no dado mantido = erro automático, independente de bônus, CA ou vantagem |
| DICE-08 | Sem 1/20 automático | Testes de atributo, salvaguardas e dano **não** têm sucesso/falha automáticos por 1 ou 20 naturais (SRD; ver divergências na §14). Exceção: death save (DICE-09) |
| DICE-09 | Death save (BG3) | d20 **sem modificadores** (nem atributo nem proficiência): **≥10** = 1 sucesso; **≤9** = 1 falha. **1 natural** = 1 falha (não conta 2); **20 natural** = 1 sucesso (não recupera HP). Sem crítico/falha crítica em death save. 3 sucessos antes de 3 falhas = **estável**; 3 falhas = morto |
| DICE-10 | Ordem dos dados | Dados rolados na ordem escrita na expressão (ex.: `2d6` = dois `next()` consecutivos no mesmo fluxo) |

**Vetores de teste (obrigatórios em `test_dice.cpp`)** — `master_seed = 0x0000000000000000`:

| r | `roll_seed(r)` | d20 #1 | d20 #2 | d20 #3 | d20 #4 |
|---|---|---|---|---|---|
| 1 | `0xE220A8397B1DCDAF` | 16 | 15 | 12 | 19 |
| 2 | `0x6E789E6AA1B965F4` | 1 | 19 | 17 | 7 |
| 3 | `0x06C45D188009454F` | 1 | 7 | 12 | 8 |
| 4 | `0xF88BB8A8724C81EC` | 13 | 14 | 10 | 18 |

Mesmos fluxos (saída do `next()` e dados variados), `master_seed = 0`:

| r | `next()` #1 | 2d8 | 2d6 | d10 | d4 | d100 |
|---|---|---|---|---|---|---|
| 1 | `0xA706DD2F4D197E6F` | 8, 7 | 6, 1 | 4 | 2 | 91 |
| 2 | `0x46B73E79F0C37C00` | 1, 7 | 3, 3 | 8 | 4 | 35 |
| 3 | `0xEE2751B92135351C` | 5, 3 | 2, 6 | 4 | 2 | 83 |
| 4 | `0x4E213BB3324A7B38` | 1, 2 | 2, 4 | 4 | 2 | 94 |

Exemplo de vantagem: `r=1` → d20 = `[16, 15]`; vantagem mantém 16, desvantagem mantém 15.

---

## 3. Atributos, perícias e iniciativa (ATTR)

| ID | Regra | Valor |
|---|---|---|
| ATTR-01 | Seis atributos | FOR, DES, CON, INT, SAB, CAR; modificador por CONV-06 |
| ATTR-02 | Salvaguarda | `mod + (prof se proficiente no atributo)` |
| ATTR-03 | Perícia | `mod + (prof se proficiente)`; sem expertise no M0 |
| ATTR-04 | Percepção passiva | `10 + bônus de Percepção` |
| ATTR-05 | Iniciativa | `d20 + mod DES` (DICE-05/06/07 não se aplicam) |
| ATTR-06 | Desempate de iniciativa | 1) maior mod DES · 2) maior rolagem bruta · 3) jogador antes de inimigo · 4) menor `id` de entidade. Ordem resultante é fixa pela rodada inteira |
| ATTR-07 | Teste contestado | Ambos rolam `d20 + mod + prof (se proficiente)`; maior total vence; empate = mantém o status quo (quem defende vence). Não usar em Empurrar: SHV-02 usa teste contra CD passiva (BG3) |

---

## 4. Economia de ações e turno (ACT)

| ID | Regra | Valor |
|---|---|---|
| ACT-01 | Recursos por turno | **1 ação**, **1 ação bônus**, **1 reação**, movimento = deslocamento |
| ACT-02 | Início do turno (ordem) | 1) Reseta ação, bônus, reação e movimento ao máximo; 2) expiram efeitos "até o início do seu próximo turno"; 3) **tick de condições em turnos**: Queimando causa 1d4 de fogo (COND-09); Eletrocutado causa 1d4 de raio (COND-10); Toxina de superfície causa 1d4/1d6/1d8/1d10 de veneno conforme a toxina (COND-11); Caído reduz a duração (COND-01); duração que chega a 0 remove a condição; 4) efeito do tile/superfície atual: fogo aplica Queimando (1 turno); água eletrificada/sangue eletrificado aplicam Eletrocutado (enquanto estiver na superfície); superfície de veneno aplica a toxina correspondente; gelo/graxa pedem salvaguarda de DES CD 12 (GRID-11); 5) se **Downed** e não estável: gasta o turno e rola **1 death save** (DICE-09, DMG-06) |
| ACT-03 | Reação | 1 uso entre dois inícios do seu turno (refresca em ACT-02); gasta no gatilho; gatilhos do M0: ataque de oportunidade (ACT-10), Riposte (CHR-F-06) |
| ACT-04 | Fim do turno | Expiram efeitos "até o fim do turno"; tick de condições com duração em rodadas; fim da condição "só ação bônus" de quem foi curado (COND-06) |
| ACT-05 | Ação de Ataque | 1 ataque corpo a corpo ou à distância. Sem Ataque Extra nos níveis 1–2 |
| ACT-06 | Ações comuns (BG3) | **Atacar** (ação), **Correr** (ação; ACT-06b), **Desengajar** (ação; ACT-06c), **Ajudar** (ação; HLP), **Arremessar** (ação; THR), **Pular** (ação bônus; JMP), **Empurrar** (ação bônus; SHV), **Dip** (ação bônus; DIP). **Não existe Esquivar** (removido do BG3) nem "Preparar" reativo. "Esconder" (Hide) fica fora do M0 (§15) |
| ACT-06a | (removido na v1.1) | O "Ajudar" do SRD (vantagem no próximo ataque) **não existe no BG3**; usar HLP-01…05 |
| ACT-06b | Correr (Dash, BG3) | Ação: ganha movimento extra igual ao deslocamento neste turno (Guerreiro/Ranger +6 tiles; Lobo +8); acumula com outros bônus de movimento |
| ACT-06c | Desengajar (BG3) | Ação: seu movimento não provoca ataques de oportunidade neste turno |
| ACT-06d | Esquivar (removido na v1.1) | Não existe no BG3. COND-05 extinta; TIME-03 não aplica mais Esquivar |
| ACT-07 | Ação bônus | No máximo 1 por turno: Second Wind, Marca do Caçador, Golpe Enredante, comando do Lobo, **Pular** (JMP), **Empurrar** (SHV), **Dip** (DIP) |
| ACT-08 | Movimento | Pode ser dividido antes/entre/depois das ações; **não** entra em tile de criatura hostil; pode atravessar aliado, mas não terminar no mesmo tile; custo 1 por tile (2 em terreno difícil) |
| ACT-09 | Terreno difícil | Entrar no tile custa **2** de movimento (`~`, `i`, `o`) |
| ACT-10 | Ataque de oportunidade (BG3) | Reação; gatilho: criatura hostil **visível** sai do seu alcance corpo a corpo (1 tile) **andando** (com o próprio movimento). 1 ataque corpo a corpo com a arma corpo a corpo da ficha. **Não provoca:** Pular (JMP-06), Desengajar (ACT-06c), movimento forçado (Empurrar, Arremessar, queda) e aparecimento/desaparecimento. Não pode usar quem está Caído, incapacitado ou sem percepção do alvo |
| ACT-11 | Levantar (caído, BG3) | Gasta **metade do deslocamento máximo** (`floor(deslocamento/2)`: 3 tiles com deslocamento 6; 4 com 8) do movimento do turno e remove Caído. Sem esse movimento disponível, não levanta |
| ACT-12 | Action Surge | Nível 2; **1×/descanso curto ou longo**; concede **+1 ação** neste turno (pode ser usada para Atacar de novo) |
| ACT-13 | Nunca gastar sem recurso | Consumir recurso inexistente retorna erro (`ErrNoResource`/`ErrNoMovement`/`ErrTooHeavy`/`ErrInvalidTarget`) **sem mutar estado** |
| ACT-14 | "Pronto" | Encerra o turno voluntariamente; recursos não usados são perdidos |

### 4A. Ações físicas do BG3 (JMP / SHV / THR / HLP / DIP)

> Origem: **(BG3)** = mecânica do jogo reproduzida; **(Projeto)** = adaptação de grid/fórmula fechada nesta spec (D-13…D-18, D-22, D-23). Todas as distâncias em tiles; pesos em gramas (CONV-12).

#### 4A.1 Pular (JMP)

| ID | Regra | Valor |
|---|---|---|
| JMP-01 | Custo (BG3) | **Ação bônus + 2 tiles de movimento** (3 m). Sem ação bônus ou com movimento < 2: inválido (`ErrNoResource`/`ErrNoMovement`), sem mutar estado |
| JMP-02 | Alcance (BG3) | Metros: `4,5 + floor((FOR − 10)/2)` (mín. 4,5 m; +1 m por 2 de FOR acima de 10). Tiles (Projeto): `alcance = (45 + 10 × max(0, floor((FOR − 10)/2))) div 15` → FOR 8–13: **3 tiles** · 14–15: **4** · 16–19: **5** · 20: **6** |
| JMP-03 | Trajeto (Projeto) | Linha reta em uma das 8 direções, de 1 a `alcance` tiles. **Salta por cima** de tiles intermediários ocupados ou com `=`, `~`, `i`, `o`, `*`, `s`, criaturas e vãos (não paga terreno difícil, não sofre efeito de superfície, não provoca ataque de oportunidade). **Não** pode atravessar `#` nem `P` |
| JMP-04 | Desnível (Projeto) | O destino pode estar até `alcance` tiles de altura (1,5 m cada) acima (ex.: FOR 16 → 5 níveis = 7,5 m; só FOR 20 alcança o nível 2 da arena, 9,0 m = 6 níveis) ou abaixo. Destino precisa ser andável e estar desocupado |
| JMP-05 | Pouso (BG3) | Ao descer, sofre **queda** (DMG-10) pela diferença de altura (só há dano/efeito com desnível ≥ 4 m). Pousar em `*`/`o`/`i`/`~` aplica o efeito do tile (entrar no tile). Não há teste de Acrobacia por pousar em terreno difícil |
| JMP-06 | Ataque de oportunidade | Pular **não provoca** ataque de oportunidade (D-14) |
| JMP-07 | Ocupantes | Pode saltar sobre criaturas; o destino não pode estar ocupado. `=`, `P`, `#` são destinos inválidos |
| JMP-08 | Vetores | Guerreiro (FOR 16) = 5 tiles; Ranger (FOR 10) = 3; Lobo (FOR 12) = 3; Goblin (FOR 8) = 3; Hobgoblin (FOR 13) = 3; Bugbear (FOR 15) = 4 |

#### 4A.2 Empurrar / Shove (SHV) — ação bônus comum

> Não confundir com a manobra **Ataque Empurrador** (Pushing Attack, CHR-F-06), que é exclusiva do Guerreiro Battle Master nível 2.

| ID | Regra | Valor |
|---|---|---|
| SHV-01 | Custo e alcance (BG3) | **Ação bônus**; não faz parte da ação de Ataque; alcance **1 tile** (1,5 m); alvo = criatura a 1 tile (Chebyshev) com desnível ≤ 1,5 m |
| SHV-02 | Teste (BG3) | `d20 + Atletismo do empurrador` contra **CD = 10 + max(Atletismo, Acrobacia) do alvo** (perícia passiva); sucesso se `total ≥ CD`. **Sem** 1/20 automático e sem falha crítica. **Aliado** (mesmo time): sucesso automático, sem rolagem. Alvo com vantagem/desvantagem na perícia relevante: CD +5 / −5. Empurrador escondido/invisível: vantagem no teste (fora do M0) |
| SHV-03 | Limite de peso (BG3) | Só é possível se `peso_alvo ≤ FOR × 12 kg` (FOR pleno; em gramas `peso_alvo ≤ FOR × 12000`). Acima: inválido (`ErrTooHeavy`), sem rolagem. Tamanho do alvo não importa |
| SHV-04 | Distância (Projeto) | `d = clamp(1, 4, 1 + floor((FOR − 10)/3) − floor(peso_g / 55000))` tiles (1,5 a 6 m; limites do BG3: mín 1 m, máx 6 m) |
| SHV-05 | Direção e trajeto (Projeto) | Afasta o alvo em linha reta na direção empurrador→alvo (8 direções). Para cada um dos `d` passos: tile seguinte andável, desocupado, de **nível igual** → o alvo avança (tile de fogo aplica Queimando ao alvo); **nível menor** → o alvo **cai** nesse tile (queda por DMG-10 pela diferença de altura) e o empurrão termina; tile bloqueado (`=`, `P`, `#`), ocupado, borda do mapa ou nível maior → o empurrão para ali |
| SHV-06 | Efeitos colaterais (BG3) | Empurrar **não** deixa o alvo Caído (só cosmeticamente); Caído só se houver queda. Não provoca ataque de oportunidade. Não gasta a ação de Ataque |
| SHV-07 | CDs passivas do elenco M0 | Guerreiro **15** · Ranger **13** · Lobo **12** · Goblin **12** · Hobgoblin **11** · Bugbear **12** |
| SHV-08 | Vetores de distância | Guerreiro (FOR 16) → goblin (35 kg) **3 tiles**, hobgoblin (80 kg) **2**, bugbear (110 kg) **1**, Ranger (65 kg) **2**, Lobo (60 kg) **2** · Ranger (FOR 10) → qualquer um **1** · Bugbear (FOR 15) → goblin **2**, ≥ 55 kg **1** · Goblin (FOR 8) → pesos ≥ 55 kg **1** (não pode empurrar o bugbear: 110 kg > 96 kg) |
| SHV-09 | Exemplo de queda | Guerreiro empurra um goblin (3 tiles) na direção da borda da plataforma nível 2 (9,0 m): o goblin anda 1 tile até a borda e no passo seguinte cai (DMG-10: 9 m → `(7 × 50) div 170 + 1 = 3` de dano; `4 × 3 > 7` → Caído 2 turnos) |

#### 4A.3 Arremessar / Throw (THR)

| ID | Regra | Valor |
|---|---|---|
| THR-01 | Custo (BG3) | **Ação** (própria; não é ataque de arma, não combina com Ação de Ataque nem com ações de arma) |
| THR-02 | Peso máximo (BG3) | `peso ≤ FOR² / 5 kg` (em gramas: `peso_g ≤ 2 × FOR² × 100`): FOR 8 → 12,8 kg · 10 → 20 · 13 → 33,8 · 15 → 45 · 16 → 51,2 · 20 → 80. Acima: `ErrTooHeavy` |
| THR-03 | Alcance (BG3) | `range_m = clamp(3, 18, (3000 × FOR² − 8 × peso_g) div (2 × peso_g))`; alcance em tiles `= max(2, range_m × 2 div 3)`. Ex.: FOR 16, goblin 35 kg → **6 m = 4 tiles**; FOR 16, azagaia 900 g → 18 m = 12 tiles; FOR 20, 35 kg → 13 m = 8 tiles; FOR 13 no limite (33,8 kg) → 3 m = 2 tiles |
| THR-04 | Mira e ataque (Projeto) | Tile alvo a ≤ alcance em tiles, com LoS; ataque à distância `d20 + FOR + prof` (prof da ficha; para arma com Arremesso, a mesma) contra a **CA da criatura no tile alvo**. Sem criatura no tile: válido, sem dano. Acerto = efeitos abaixo; erro = ação gasta, nada acontece |
| THR-05 | Dano de objeto/criatura (BG3) | Pelo **peso arremessado**: `< 10 kg` → **1** contundente · `10 a 50 kg` → **1d4** · `> 50 kg` → **2d4**. Crítico dobra os dados (DICE-06) |
| THR-06 | Arma com Arremesso (BG3) | Dano e tipo iguais ao corpo a corpo da arma (azagaia do Bugbear: **2d6+2** perfurante, já com Brutal). Não recebe Dip/coating, não dispara Weapon Actions nem manobras |
| THR-07 | Criatura arremessada (BG3) | Exige `d20 + Atletismo` contra a mesma CD passiva do SHV-02 (10 + máx Atletismo/Acrobacia do alvo), **sem** vantagem por escondido/invisível; falha = ação gasta. A criatura arremessada sempre pousa **Caída por 1 turno** (COND-01), sem salvaguarda |
| THR-08 | Peso contra o alvo (BG3) | Se peso arremessado `> peso_alvo / 2` (em gramas: `2 × peso_lançado > peso_alvo`): alvo empurrado **1 tile** (2 m) na direção arremessador→alvo (trajeto do SHV-05). Se peso arremessado `> peso_alvo`: alvo também fica **Caído por 1 turno**, sem salvaguarda |
| THR-09 | Queda (BG3) | Criatura/objeto arremessado de altura (desnível ≥ 4 m) sofre queda (DMG-10) ao pousar no nível inferior; criatura acumula queda + Caído (2 turnos). Dano de esmagamento em quem está embaixo: fora do M0 |
| THR-10 | Vetores | Guerreiro (FOR 16) arremessa goblin (35 kg, CD 12): ataque +5, dano **1d4** contundente, range 4 tiles; Bugbear (FOR 15) arremessa azagaia: +4, **2d6+2** perfurante, 12 tiles; Ranger (FOR 10, peso máx 20 kg) não arremessa goblin (35 kg): `ErrTooHeavy` |

#### 4A.4 Ajudar / Help (HLP)

| ID | Regra | Valor |
|---|---|---|
| HLP-01 | Custo e alcance (BG3) | **Ação**; alcance **1 tile** (2 m → CONV-10); alvo = **aliado** (outra criatura do mesmo lado) a ≤ 1 tile |
| HLP-02 | Downed (BG3) | Aliado com Downed (COND-06) volta a **1 HP**, consciente, zera sucessos/falhas de death save. Até o fim da rodada, só pode usar ação bônus (COND-06) |
| HLP-03 | Condições removidas (BG3) | Remove **Caído** (COND-01) e **Queimando** (COND-09). (BG3 também remove Dazed, Ensnared, Entangled, Enwebbed, Feigning Death, Gaping Wounds, Off Balance, Sleeping e Muddy — fora do M0) |
| HLP-04 | Não dá vantagem (BG3) | Help **não** concede vantagem em ataque nem em teste de perícia |
| HLP-05 | "Un-skip" (BG3) | Remover Caído de um aliado que caiu no próprio turno não devolve o turno perdido; a concentração já quebrada permanece quebrada |

#### 4A.5 Dip (DIP)

| ID | Regra | Valor |
|---|---|---|
| DIP-01 | Custo e alcance (BG3) | **Ação bônus**; alcance **2 tiles** (3 m); alvo: superfície dippable a ≤ 2 tiles **ou** criatura/objeto com **Queimando** a ≤ 2 tiles (não precisa ser o próprio tile; a superfície não é alterada) |
| DIP-02 | Superfícies dippable (BG3) | **Fogo (`*`)** ou criatura/objeto Queimando → **Dipped in Fire por 3 turnos** (dura 3 turnos do portador; tick em ACT-02). **Toxina simples** (superfície de veneno, §6.1) → **Dipped in Poison por 3 turnos** (mesma duração). **Água (`~`)** lava o Dip (remove fire ou poison, sem novo efeito). Gelo e graxa não são dippable. Venenos compostos (Serpente/Wiverno/Verme Púrpura) não são dippable no M0 |
| DIP-03 | Efeito (BG3) | Dipped in Fire: cada ataque com a arma empunhada que **acerta** soma `+1d4` de dano de **fogo** (dado extra; dobrado em crítico, DICE-06). Dipped in Poison: `+1d4` de dano de **veneno** nas mesmas condições (dado extra; dobrado em crítico) |
| DIP-04 | Empunhadura dupla / coating (BG3) | Com duas armas, o Dip afeta as duas. Mutuamente exclusivo com coating (não há coating no M0) |
| DIP-05 | Interações (BG3) | Não se aplica a armas usadas em **Arremessar** (THR-06). Queimando é removido por Help (HLP-03), por qualquer cura ou por entrar em água; criatura em água é imune a Queimando (GRID-11). Entrar em água remove Dipped in Fire e Dipped in Poison (também ao entrar em água eletrificada, que é água) |

---

## 5. Condições, dano e morte (COND / DMG)

### 5.1 Condições do M0

| ID | Condição | Efeitos |
|---|---|---|
| COND-01 | **Caído** (prone, BG3) | Não pode se mover nem usar ação, ação bônus ou reação; **desvantagem em salvaguardas de FOR e DES**. Ataques contra: **vantagem se o atacante estiver a ≤ 2 tiles (3 m)**; sem crítico automático; ataque à distância contra caído não tem desvantagem por si. Pode gastar **metade do deslocamento máximo** (ACT-11) para se levantar e então agir normalmente. **Cair durante o próprio turno encerra o turno imediatamente** (se aplicado fora do turno, o turno do portador termina no ponto em que ele não levanta). Ficar caído **quebra concentração** (COND-04). Duração em turnos (tick em ACT-02.3): **2 turnos** (queda DMG-10, Mordida CHR-W-07, Ataque Derrubador CHR-F-06, alvo de arremesso mais pesado THR-08) ou **1 turno** (graxa/gelo GRID-11, criatura arremessada THR-07, empurrão por peso THR-08). Se a duração expirar no tick, a condição termina e a criatura age normalmente |
| COND-02 | **Preso** (restrained) | Deslocamento 0; ataques contra têm vantagem; ataques dele têm desvantagem; desvantagem em salvaguardas de DES |
| COND-03 | **Atordoado** (stunned) | Incapacitado (sem ação, bônus ou reação; concentração quebra); deslocamento 0; falha automática em salvaguardas de FOR e DES; ataques contra têm vantagem; não fala de forma coerente |
| COND-04 | **Concentração** | 1 efeito por vez; quebra se ficar incapacitado ou ao falhar em salvaguarda de CON **CD = max(10, floor(dano/2))** ao sofrer dano; começar outra concentração encerra a anterior; duração em rodadas definida pela fonte |
| COND-05 | (extinta na v1.1) | "Esquivando" não existe no BG3; ver TIME-03 |
| COND-06 | **Downed / Inconsciente** (0 HP, BG3) | Personagem jogador a 0 HP fica **inconsciente e caído** (não gasta movimento para levantar): não pode agir; ataques **corpo a corpo** contra ele são **sempre críticos** (ataques à distância, normais). No início do seu turno (ACT-02.5), se não estável: gasta o turno e rola 1 **death save** (DICE-09). 3 falhas = **morto**; 3 sucessos antes de 3 falhas = **estável** (continua inconsciente, não rola mais, **mantém as falhas acumuladas**; 3 falhas mesmo estável = morto). Dano recebido Downed: **1 falha por aplicação** (ataque à distância ou efeito); **crítico = 2 falhas** (todo corpo a corpo é crítico); HP continua 0. Qualquer **cura** ou **Help** (HLP-02): remove Downed, volta consciente e zera sucessos/falhas; **até o fim da rodada em que foi curado, só pode usar ação bônus** (não usa ação nem reação) |
| COND-07 | **Ferido** (Projeto) | Duração **600 s reais** (10 min); HP máximo reduzido à metade (`floor(HPmax/2)`) e cura não passa disso; recebida ao voltar da morte; termina ao fim do tempo ou com descanso longo |
| COND-08 | Duração | Condições com duração em **turnos** (tick no início do portador, ACT-02.3) ou **rodadas** (tick no fim do turno do portador); ao expirar, remove o efeito |
| COND-09 | **Queimando** (Burning, BG3) | No início de cada turno do portador (ACT-02.3): sofre **1d4** de dano de fogo (um `RollRecord` por tick) e a duração diminui em 1; ao chegar a 0, termina. Aplicada por: fogo (`*`, **1 turno**; GRID-11) ou empurrão/arremesso para tile de fogo. Removida por **Help** (HLP-03), por entrar em água (GRID-11) ou por qualquer cura. Criatura em água é **imune** a Queimando. Ser Queimando torna a criatura um alvo válido de Dip (DIP-02) |
| COND-10 | **Eletrocutado** (Electrocuted, BG3) | Enquanto a criatura estiver em **Água Eletrificada** (ou Sangue Eletrificado): no início de cada turno (ACT-02.3) sofre **1d4** de dano de **raio** (`RollRecord` `kind="damage"`, `ability="eletrocutado"`, `damage_type="lightning"`). Não impede agir nem se mover. Termina ao sair da superfície ou quando ela reverte a água (2 turnos, §6.1). Não é uma condição com duração própria: é o efeito de estar no tile eletrificado |
| COND-11 | **Toxina de superfície** (Simple Toxin, BG3) | Enquanto a criatura estiver em superfície de **veneno**: no início de cada turno (ACT-02.3) sofre o dano de veneno da toxina — **Simples 1d4**, **Veneno de Serpente 1d6**, **Veneno de Wiverno 1d8**, **Veneno de Verme Púrpura 1d10** (`kind="damage"`, `ability="toxina"`, `damage_type="poison"`). Termina ao sair da superfície. Não confundir com a condição **Envenenado** do SRD (não usada no M0) |

### 5.2 Dano e morte

| ID | Regra | Valor |
|---|---|---|
| DMG-01 | Tipos de dano usados no M0 | `slashing`, `piercing`, `bludgeoning`, `fire`. Enum completo dos 13 tipos reservado para M1 |
| DMG-02 | Resistência | `floor(dano / 2)` |
| DMG-03 | Vulnerabilidade | `dano × 2` |
| DMG-04 | Ordem dos modificadores | Imunidade (→ 0) → resistência (`floor/2`) → vulnerabilidade (`×2`); depois aplica em HP; HP não fica negativo (mínimo 0) |
| DMG-05 | 0 HP — inimigos e Lobo | Ficam **fora de combate** imediatamente; sem death saves |
| DMG-06 | 0 HP — personagem jogador (BG3) | Cai a 0 HP e recebe **Downed** (COND-06); rola death saves (DICE-09) no início de cada turno. Dano, estabilidade, cura e Help: ver COND-06 |
| DMG-07 | (removido na v1.1) | O BG3 **não** tem morte instantânea por dano excedente: dano acima do HP restante não gera falhas extras |
| DMG-08 | Estabilização solo (Projeto) | **1** estabilização automática (conta como sucesso) por descanso longo |
| DMG-09 | Cura | Não excede HP máximo (ou teto de COND-07); cura em 0 HP torna consciente (COND-06); quantidade mínima 0 |
| DMG-10 | Queda (BG3) | Altura `H` em **dm**. `H < 40` (< 4 m): **0 de dano e sem queda**. `H ≥ 40`: `dano_bruto = ((HPmax + HPtemp) × (H − 40)) div 170 + 1`, contundente (`HPtemp = 0` no M0). Resistência a contundente reduz o dano de HP (DMG-02/04), mas o limiar de Caído usa o **dano bruto**: fica **Caído por 2 turnos** (COND-01) se `4 × dano_bruto > HPmax` (mais de 25% do HP máximo), senão não cai. Chegar a 0 HP segue DMG-05 ou DMG-06 |
| DMG-11 | Vetores de queda (dm → dano/Caído) | HP 12: 15 dm → 0/não · 75 dm → 3/não · 90 dm → 4/sim · 210 dm → 13/morte · HP 20: 0/não · 5/não · 6/sim · 21 dm → 3/não · HP 7 (goblin): 75 dm → 2/sim · 90 dm → 3/sim · HP 11 (hobgoblin): 75 dm → 3/sim · 90 dm → 4/sim · HP 27 (bugbear): 75 dm → 6/não · 90 dm → 8/sim |

---

## 6. Grid: movimento, linha de visão, cobertura, altura e superfícies (GRID)

| ID | Regra | Valor |
|---|---|---|
| GRID-01 | Distância | Chebyshev (CONV-05) |
| GRID-02 | Deslocamento base | **6 tiles** (9 m) para Guerreiro e Ranger; **8 tiles** (12 m) para o Lobo |
| GRID-03 | Movimento diagonal | Custa 1; **proibida** se os dois tiles ortogonais adjacentes estiverem bloqueados (não corta canto) |
| GRID-04 | Terreno difícil | Custo 2 por tile (não cumulativo: continua 2) |
| GRID-05 | Linha de visão (LoS) | Bresenham entre centros dos tiles. Bloqueada por tile **opaco** (`#`) estritamente entre origem e destino. Não bloqueiam: `=`, `P`, superfícies, criaturas. Níveis de altura não bloqueiam LoS no M0 (simplificação) |
| GRID-06 | Cobertura (Projeto; divergência consciente: o BG3 não implementa bônus de cobertura) | Determinada pelos tiles atravessados pela linha de LoS, **excluindo** origem, destino e tiles **adjacentes (distância 1) ao atacante**. Vale a pior cobertura encontrada: `=` mureta → **meia (+2)**; `P` pilar → **3/4 (+5)**; `#` muro → **total**. Bônus em CA e em salvaguardas de DES contra efeitos do outro lado. Cobertura total: não pode ser alvo direto (ainda afetado por área) |
| GRID-07 | Níveis de altura (v1.1) | **0 = 0 m · 1 = +1,5 m · 2 = +9,0 m** (dm: 0, 15, 90). A altura só altera ataque (GRID-08) e alcance à distância (GRID-12); não muda CA nem dano |
| GRID-08 | High ground / Low ground (BG3) | Se `abs(z_atacante − z_alvo) ≥ 2,5 m` (≥ 25 dm): atacante acima → **+2** em **todos** os attack rolls (corpo a corpo e à distância); atacante abaixo → **−2**. Diferença < 2,5 m → 0. Na arena: nível 2 (9,0 m) contra nível 0 ou 1 → ±2 (Δ 90 ou 75 dm); nível 1 (1,5 m) contra nível 0 → 0 (Δ 15 dm) |
| GRID-09 | Mudança de nível | Só por tile `s` (escada/rampa), custo 1 (2 se também terreno difícil); liga-se a qualquer tile andável adjacente de nível diferente. Penhasco não é escalável a pé no M0 (só por Pular, JMP-04) |
| GRID-10 | Queda | DMG-10 |
| GRID-11 | Superfícies (BG3) | Camada dinâmica sobre os tiles: tipos, efeitos, duração, terreno e combos em §6.1–§6.2 (GRID-14). Os símbolos `*`, `~`, `i`, `o` do mapa são apenas as superfícies **iniciais**; magias, dano elemental e toxinas criam/convertem/removem superfícies em tempo de jogo |
| GRID-12 | Alcance de arma à distância (BG3) | Arcos (longo e curto): alcance normal **12 tiles** (18 m); não há alcance longo. Região alvejável = cilindro vertical: distância horizontal (Chebyshev) `≤ 12 + max(0, z_atacante − z_alvo em tiles de 1,5 m)`. **Desvantagem** "fora do alcance normal" se a distância real em tiles for `> 12`: `dx² + dy² + dz² > 144` (dz = diferença de altura em tiles de 1,5 m; ex.: nível 2 = 6 tiles). Ex.: no mesmo nível vale até 12 tiles; do nível 2 (dz = 6) para o nível 0 pode mirar até 18 tiles na horizontal, mas qualquer alvo a > 12 tiles (mesmo abaixo) tem desvantagem. Habilidades com alcance em metros (ex.: Marca do Caçador 18 m) usam só a distância horizontal em tiles (CONV-10) |
| GRID-13 | Ameaça e alvo próximo (BG3) | **Threatened**: criatura hostil a ≤ 1 tile do atacante (alcance corpo a corpo) → **desvantagem** em ataques à distância contra **qualquer** alvo. **Alvo muito próximo** ("Target is too close"): alvo a ≤ 2 tiles (3 m) do atacante → **desvantagem** no ataque à distância contra esse alvo. Fontes de desvantagem não acumulam (DICE-05); vantagem cancela |
| GRID-14 | Combos de superfície (BG3) | Dano/efeito elemental sobre uma superfície a converte (§6.2): **água/sangue + raio → água/sangue eletrificado** (1d4 de raio por turno, 2 turnos, depois volta a água/sangue); água/sangue/álcool + frio → gelo; água + fogo → vapor; gelo + fogo → água; graxa/óleo/álcool + fogo → fogo. Cobertura do M0: ver D-23 |

### 6.1 Superfícies (GRID-11) — regras BG3

> **Superfície é uma camada dinâmica**, não um tipo fixo de tile: um mesmo tile pode ser água e virar Água Eletrificada, Gelo ou Vapor; o estado da superfície (tipo + duração) pertence ao encontro, não ao mapa. O `RulesCore` implementa as duas camadas: `FGridMap`/`SurfaceForTile` (superfícies iniciais dos tiles e interação estática de início de rodada) e `FSurfaceLayer` (`RulesCore/Surfaces.h`: tipo + duração por tile, efeitos de turno, ticks de dano e combos de §6.2; coberto por `Tests/RulesCore/test_surfaces.cpp`).

| Superfície | Efeito ao entrar no tile ou começar o turno nele | Terreno | Interação / combos |
|---|---|---|---|
| **Fogo** (`*`) (BG3) | Aplica **Queimando** por **1 turno** (COND-09: 1d4 de fogo no início do turno) | normal | **Dippable: +1d4 de fogo** (DIP-02). Apagado no início da rodada se ortogonalmente adjacente a água (`~`) → **Vapor**. Acende graxa (`o`), óleo e álcool ortogonalmente adjacentes no início da rodada (viram Fogo). Dano de fogo sobre gelo → **Água** |
| **Água** (`~`) (BG3) | Remove **Queimando**, **Dipped in Fire** e **Dipped in Poison**; criatura conta como molhada (imune a Queimando enquanto estiver em água) | **difícil** (custo 2; Projeto) | Apaga fogo ortogonalmente adjacente (início da rodada) → **Vapor**. **+ dano de raio → Água Eletrificada**; **+ dano de frio → Gelo**; **+ dano de fogo → Vapor** (§6.2). Dip em água lava o Dip (DIP-02) |
| **Gelo** (`i`) (BG3; CD fixa 12 — Projeto) | Criatura que entra ou começa o turno: **salvaguarda de DES CD 12** → falha: **Caído por 1 turno** (COND-01). Máximo **1 teste por criatura por turno**; movimento forçado (empurrão/arremesso) não dispara o teste | **difícil** | Não é dippable. **+ dano de fogo → Água**. Criado por frio sobre Água, Sangue ou Álcool (§6.2) |
| **Graxa** (`o`) (BG3) | Criatura que entra ou começa o turno: **salvaguarda de DES CD 12** → falha: **Caído por 1 turno** (COND-01). Máximo **1 teste por criatura por turno**; movimento forçado não dispara o teste | **difícil** | Inflamável: vira **Fogo** (`*`) se houver fogo ortogonalmente adjacente no início da rodada ou ao sofrer dano de fogo |
| **Veneno / Toxina** (BG3; sem símbolo fixo no mapa) | Aplica **Toxina de superfície** (COND-11) enquanto a criatura estiver nela: no início de cada turno, **Simples 1d4**, **Veneno de Serpente 1d6**, **Veneno de Wiverno 1d8**, **Veneno de Verme Púrpura 1d10** de dano de **veneno** | normal (não é terreno difícil) | **Toxina simples é dippable: +1d4 de veneno** (DIP-02); venenos compostos não. **Água** remove **Dipped in Poison** (DIP-05). Não é inflamável (§6.2) |
| **Água Eletrificada** (BG3; sem símbolo fixo) | Aplica **Eletrocutado** (COND-10) enquanto a criatura estiver nela: no início de cada turno, **1d4** de dano de **raio** | **difícil** (herda a água; Projeto) | Criada quando **Água** sofre dano de **raio** (§6.2). Eletrifica **toda a poça/região de água conectada ortogonalmente** ao tile atingido. Dura **2 turnos** e então reverte para **Água** comum; novo dano de raio renova a duração. É água para Dip e para apagar fogo (lava Dipped in Fire/Poison e é imune a Queimando) |
| **Sangue** (BG3; fora do M0) | Nenhum efeito próprio | normal | **+ dano de frio → Gelo**; **+ dano de raio → Sangue Eletrificado** (mesmas regras da Água Eletrificada: 1d4 de raio/turno, dura 2 turnos e volta a Sangue) |
| **Vapor** (Steam Cloud, BG3) | Nuvem que obscurece a área; **sem dano** | normal | Criado por **fogo sobre água** (dano de fogo ou água adjacente apagando fogo). Regras de nuvem/obscuridade ficam fora do M0 |

> Salvaguarda de superfície = `d20 + DES + prof (se proficiente)`, sem 1/20 automático (DICE-08); cada teste gera `RollRecord` (`kind = "save"`, `target_value = 12`, `ability = "gelo"` ou `"graxa"`). Cair nas superfícies durante o próprio turno encerra o turno (COND-01). Um `Caído` de 1 turno aplicado na própria criatura expira no início do turno seguinte (ACT-02.3) — na prática, ela perde o resto do turno em que escorregou.

> **Tick de dano de superfície** (Queimando, Eletrocutado, Toxina): no início do turno da criatura (ACT-02.3), **1 `RollRecord` por tick** (`kind="damage"`, `ability` e `damage_type` conforme COND-09/10/11). Superfícies não causam dano no instante em que são criadas; criaturas que já estão no tile quando a superfície é criada também passam a sofrer o tick a partir do próximo início de turno delas.

### 6.2 Combos de superfícies com magias e dano elemental (GRID-14) — BG3

| Combo | Gatilho | Resultado |
|---|---|---|
| **Água + raio → Água Eletrificada** | Magia/efeito de **dano de raio** atinge um tile de água ou sobrepõe sua área | Todos os tiles de **água conectados ortogonalmente** (a poça/riacho) viram **Água Eletrificada** por **2 turnos**; criaturas nela ficam sob **Eletrocutado** (COND-10: **1d4 de raio** no início de cada turno). Após 2 turnos, volta a ser **Água** comum. O efeito elétrico não se propaga para tiles secos nem atravessa gelo/vapor/terreno seco |
| **Sangue + raio → Sangue Eletrificado** | Magia/efeito de raio atinge tile de sangue | Mesmas regras da Água Eletrificada (1d4 de raio/turno, 2 turnos); ao expirar, volta a **Sangue** |
| **Água/Sangue/Álcool + frio → Gelo** | Magia/efeito de **dano de frio** atinge a superfície | A superfície vira **Gelo** (terreno difícil; salvaguarda de DES CD 12 ou Caído 1 turno ao entrar/começar turno; GRID-11) |
| **Água + fogo → Vapor** | Magia/efeito de **dano de fogo** atinge água, ou água adjacente apaga fogo no início da rodada | A água (e o fogo, se houver) vira **Vapor** (Steam Cloud): sem dano, nuvem que obscurece; regras de nuvem fora do M0 |
| **Gelo + fogo → Água** | Magia/efeito de dano de fogo atinge gelo | Gelo derrete e vira **Água** |
| **Graxa/Óleo/Álcool + fogo → Fogo** | Fogo ortogonalmente adjacente no início da rodada ou dano de fogo sobre a superfície | A superfície inflamável vira **Fogo** (`*`) |
| **Água sobre Dip** | Criatura entra em água (inclusive Água Eletrificada) | Remove **Dipped in Fire** e **Dipped in Poison** (DIP-05) |
| **Água sobre Queimando** | Criatura em água | Remove **Queimando** imediatamente e impede novo Queimando enquanto estiver em água (GRID-11) |

> **Escopo/regra de grid (Projeto, D-23):** "toda a água" = componente de tiles de água conectados **ortogonalmente** (4 direções) à área do efeito de raio/frio/fogo; diagonais não propagam. O dano elemental que dispara o combo é o da fonte (magia/ataque/efeito) e continua sendo aplicado normalmente às criaturas atingidas; a conversão da superfície é um efeito adicional do mesmo evento. **Veneno não é inflamável nem eletrificado** no BG3 (sem combo com fogo/raio). Novas superfícies só são criadas/convertidas por magias/habilidades com tag elemental explícita (`fire`, `cold`, `lightning`); dano físico não interage. **Venenos compostos** (Serpente/Wiverno/Verme Púrpura) são criados por habilidades/itens, não por tiles do mapa, e não são dippable no M0.

---

## 7. Arena do M0 (ARENA)

- Grade **24 × 16**, origem (0,0) no sudoeste (canto inferior esquerdo do mapa abaixo). Leitura: linha de cima = `y=15`, linha de baixo = `y=0`; colunas `x=0` (esquerda) a `x=23` (direita).
- Piso andável 358 tiles; 26 tiles bloqueados (`=`, `P`, `#`). Composição: piso 268 · nível 1: 24 · nível 2: 25 · escadas 3 · água 28 · gelo 4 · graxa 4 · fogo 2 · mureta 11 · pilar 4 · muro 11 = **384**.

```
y=15  #.22222....~~..........#
y=14  #.22222....~~.......P..#
y=13  #.22222....~~....##....#
y=12  ..22222....~~.......P..#
y=11  ..22222.oo.~~.....===...
y=10  ....s...oo.~~......P....
y= 9  ...P.......~~...........
y= 8  ......=.................
y= 7  .##.......*..*..s.......
y= 6  ...........~~.111111....
y= 5  .....=.....~~s111111=...
y= 4  ...ii......~~.111111....
y= 3  ...ii......~~.111111....
y= 2  ...........~~...........
y= 1  .=====.....~~...........
y= 0  ...........~~...........
```

| Símbolo | Tile | Andável | Bloqueia LoS | Cobertura | Notas |
|---|---|---|---|---|---|
| `.` | Chão nível 0 | sim | não | — | piso comum |
| `1` | Plataforma nível 1 (**+1,5 m**) | sim | não | — | acesso por `s`; sem bônus de altura (Δ 1,5 m < 2,5 m) |
| `2` | Plataforma nível 2 (**+9,0 m**) | sim | não | — | acesso por `s`; high ground ±2 (GRID-08); queda de 9 m (DMG-10) |
| `s` | Escada/rampa | sim | não | — | GRID-09 |
| `~` | Água | sim | não | — | terreno difícil, GRID-11 |
| `i` | Gelo | sim | não | — | terreno difícil, GRID-11 |
| `o` | Graxa | sim | não | — | terreno difícil, GRID-11 |
| `*` | Fogo (braseiro) | sim | não | — | dano ao entrar/terminar turno, GRID-11 |
| `=` | Mureta baixa | **não** | não | meia (+2) | cobertura contra quem atira pelo tile |
| `P` | Pilar | **não** | não | 3/4 (+5) | — |
| `#` | Muro | **não** | **sim** | total | bordas e ruínas |
| `T` | Árvore (floresta) | **não** | **sim** | total | usada só na cidade (§7.1); mesmas regras de `#` |
| `w` | Piso de madeira (interior) | sim | não | — | usado só nas casas da cidade (§7.1) |
| `d` | Porta (vão) | sim | não | — | liga cômodos/rua; não bloqueia LoS |
| `b` | Cama (2×1 tile) | **não** | não | meia (+2) | mobília de casa; não opaca |
| `t` | Mesa (2×1 tile) | **não** | não | meia (+2) | mobília de casa; não opaca |
| `c` | Cadeira (1 tile) | **não** | não | meia (+2) | mobília de casa; não opaca |

**Leitura tática intencional (regras BG3 da v1.1)**
- **Plataforma NW (nível 2 = 9,0 m, 5×5, x=2–6 · y=11–15)**: acesso a pé pela escada `s` em (4,10) (Pular só alcança 9 m com FOR 20). Quem ataca de cima recebe **+2** e quem ataca de baixo **−2** (Δ 9,0 m ou 7,5 m ≥ 2,5 m; GRID-08). Atirador de cima continua com desvantagem se o alvo estiver a > 12 tiles na horizontal ("fora do alcance normal", GRID-12). **Empurrar alguém de lá = queda de 9 m** (DMG-10: 4 de dano com 12 HP, 6 com 20 HP, 8 com 27 HP; sempre **Caído 2 turnos**).
- **Plataforma central-SE (nível 1 = 1,5 m, 6×4, x=14–19 · y=3–6)**: duas escadas — (16,7) ao norte e (13,5) a oeste; mureta em (20,5) protege a borda leste. Δ 1,5 m < 2,5 m → **sem** bônus/penalidade de altura; cair ou ser empurrado dela (1,5 m) → **0 de dano e sem queda** (GRID-09: só `s` sobe de volta a pé).
- **Riacho `~` (2 tiles de largura, x=11–12)**: terreno difícil; a **ponte** em (11–12, 7–8) é a única passagem sem custo extra, ladeada pelos braseiros `*` em (10,7) e (13,7). Entrar na água remove Queimando e Dip.
- **Braseiros `*` (10,7) e (13,7)**: quem entrar ou começar o turno neles pega **Queimando** (1d4 de fogo por turno; COND-09); são pontos de **Dip** para armas a até 2 tiles (DIP-02).
- **Graxa (x=8–9 · y=10–11)** e **gelo (x=3–4 · y=3–4)**: terreno difícil; ao entrar ou começar o turno, **salvaguarda de DES CD 12** ou **Caído 1 turno** (GRID-11). No layout inicial a graxa não é adjacente a nenhum braseiro; só acende se fogo chegar a um tile ortogonalmente adjacente (GRID-11).
- **Muretas SW (y=1, x=1–5)** e **muro NE (x=17–18, y=13)**: cobertura (Projeto; GRID-06) para o lado oeste e bloqueio de LoS no lado leste.

**Spawns propostos (fixture `ARENA-01`)**

| Entidade | Tile | Nível | Observação |
|---|---|---|---|
| Guerreiro | (6,2) | 0 | atrás das muretas SW |
| Lobo | (5,2) | 0 | adjacente ao Guerreiro |
| Ranger | (5,8) | 0 | a oeste do riacho, ao lado da mureta (6,8) |
| Goblin A | (17,9) | 0 | leste, a 2 tiles do pilar (19,10) |
| Goblin B | (20,8) | 0 | leste, perto da linha de muretas (y=11, x=18–20) |
| Chefe Bugbear | (18,12) | 0 | junto ao muro (17–18,13) |

> Alterar qualquer tile da arena exige atualizar esta seção e os testes `ARENA-01` (contagem de tiles e walkability dos spawns).

### 7.1 Cidade do primeiro mapa (ARENA-02)

- Grade **80 × 80** (limite `KMaxGridWidth/Height`, 120 m × 120 m), origem (0,0) no sudoeste; linha de cima = `y=79`, de baixo = `y=0`.
- **Cidade murada no centro, floresta `T` em volta (10 tiles de margem)**: muralha `#`/`P` em x=10–69 · y=10–69, com 4 portões de 4 tiles (sul (38–41,10), norte (38–41,69), oeste (10,38–41), leste (69,38–41)) e 4 avenidas de terra (`.`) de 4 tiles que saem pelos portões até a borda do mapa.
- **Proporção dos ambientes (estilo Lower City de Baldur's Gate 3)**: 1 tile = 1,5 m = 1 criatura Média; cama `b` = **2×1**; mesa `t` = **2×1**; cadeira `c` = **1**; porta `d` = 1. Cada casa tem piso de madeira `w`, paredes `#`, porta para a rua e cômodos com espaço livre para circulação (sala + quarto, ou salão + 2 quartos). São **26 casas habitáveis**: casebres 6×5, casas 8×6, tavernas/lojas 10×7 e 12×8, distribídas nos 4 quarteirões.
- Composição (6400 tiles): floresta `T` 2590 · chão `.` 2084 · nível 1 `1` 60 · nível 2 `2` 36 · escadas `s` 18 · água `~` 41 · gelo `i` 2 · graxa `o` 2 · fogo `*` 9 · mureta `=` 10 · pilar/torre `P` 12 · muro/casa `#` 902 · piso de madeira `w` 436 · porta `d` 52 · cama `b` 66 · mesa `t` 52 · cadeira `c` 28. Andáveis: **2740** (inclui superfícies `~`/`i`/`o`/`*`; os braseiros da praça são decorativos/obstáculos, cercados); bloqueados: **3660**.
- Regra: `T` (árvore) é bloqueado, opaco e dá cobertura total — idêntico a `#` para GRID-03/05/06. `w` e `d` são andáveis e não opacos; `b`/`t`/`c` são bloqueados, não opacos e dão meia cobertura (+2), como `=`.

```
y=79 TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=78 TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=77 TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=76 TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.....*.TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=75 TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=74 TT~~~~TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=73 TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=72 TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=71 TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=70 TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=69 TTTTTTTTTTP#############P#############....#############P#############PTTTTTTTTTT
y=68 TTTTTTTTTT#..........................................................#TTTTTTTTTT
y=67 TTTTTTTTTT#..........................................................#TTTTTTTTTT
y=66 TTTTTTTTTT#...222222.##############..........######.########.######..#TTTTTTTTTT
y=65 TTTTTTTTTT#...222222.#twbb##www#bb#..........#twbb#.#www#bb#.#twbb#..#TTTTTTTTTT
y=64 TTTTTTTTTT#...222222.#twww##ttw#ww#..........#twww#.#ttw#ww#.#twww#..#TTTTTTTTTT
y=63 TTTTTTTTTT#...222222.#wwwc##wcwdww#..........#wwwc#.#wcwdww#.#wwwc#..#TTTTTTTTTT
y=62 TTTTTTTTTT#...222222.##d####www#ww#..........##d###.#www#ww#.##d###..#TTTTTTTTTT
y=61 TTTTTTTTTT#...222222.......###d####.................###d####.........#TTTTTTTTTT
y=60 TTTTTTTTTT#.....ss.......................................*...........#TTTTTTTTTT
y=59 TTTTTTTTTT#..................................############............#TTTTTTTTTT
y=58 TTTTTTTTTT#..................................#wwww#wwwbb#............#TTTTTTTTTT
y=57 TTTTTTTTTT#..######..##############..........#ttwwdwwwww#..########..#TTTTTTTTTT
y=56 TTTTTTTTTT#..#twbb#..#www#bb##twbb#..........#wcww#wwwww#..#www#bb#..#TTTTTTTTTT
y=55 TTTTTTTTTTP..#twww#..#ttw#ww##twww#..........#wwww###d###..#ttw#ww#..PTTTTTTTTTT
y=54 TTTTTTTTTT#..#wwwc#..#wcwdww##wwwc#..........#cwww#wwwbb#..#wcwdww#..#TTTTTTTTTT
y=53 TTTTTTTTTT#..##d###..#www#ww###d###..........#wwww#wwwww#..#www#ww#..#TTTTTTTTTT
y=52 TTTTTTTTTT#..........###d####................##d#########..###d####..#TTTTTTTTTT
y=51 TTTTTTTTTT#..........................................................#TTTTTTTTTT
y=50 TTTTTTTTTT#..########..##########............########.##########.....#TTTTTTTTTT
y=49 TTTTTTTTTT#..#www#bb#..#wwww#wbb#............#www#bb#.#wwww#wbb#.....#TTTTTTTTTT
y=48 TTTTTTTTTT#..#ttw#ww#..#ttwwdwww#............#ttw#ww#.#ttwwdwww#~~~..#TTTTTTTTTT
y=47 TTTTTTTTTT#..#wcwdww#..#wwww#####............#wcwdww#.#wwww#####~~~..#TTTTTTTTTT
y=46 TTTTTTTTTT#..#www#ww#..#wcwwdwww#............#www#ww#.#wcwwdwww#~~~..#TTTTTTTTTT
y=45 TTTTTTTTTT#..###d####..#wwww#wbb#............###d####.#wwww#wbb#.....#TTTTTTTTTT
y=44 TTTTTTTTTT#............####d#####.....................####d#####.....#TTTTTTTTTT
y=43 TTTTTTTTTT#..........*..............=......=.........................#TTTTTTTTTT
y=42 TTTTTTTTTT#........................111ssss111........................#TTTTTTTTTT
y=41 ...................................s11111111s...................................
y=40 ...................................s1*1111*1s...................................
y=39 ...................................s11111111s...................................
y=38 ...................................s11111111s...................................
y=37 TTTTTTTTTT#........................11*1111*11........................#TTTTTTTTTT
y=36 TTTTTTTTTT#........................1111111111........................#TTTTTTTTTT
y=35 TTTTTTTTTT#........................111ssss111##########.########.....#TTTTTTTTTT
y=34 TTTTTTTTTT#..######.########.######.=......=.#wwww#wbb#.#www#bb#.....#TTTTTTTTTT
y=33 TTTTTTTTTT#..#twbb#.#www#bb#.#twbb#..........#ttwwdwww#.#ttw#ww#.....#TTTTTTTTTT
y=32 TTTTTTTTTT#..#twww#.#ttw#ww#.#twww#..........#wwww#####.#wcwdww#.....#TTTTTTTTTT
y=31 TTTTTTTTTT#..#wwwc#.#wcwdww#.#wwwc#..........#wcwwdwww#.#www#ww#.....#TTTTTTTTTT
y=30 TTTTTTTTTT#..##d###.#www#ww#.##d###..........#wwww#wbb#.###d####.....#TTTTTTTTTT
y=29 TTTTTTTTTT#.........###d####.................####d#####..............#TTTTTTTTTT
y=28 TTTTTTTTTT#..........................................................#TTTTTTTTTT
y=27 TTTTTTTTTT#..########..##########............########................#TTTTTTTTTT
y=26 TTTTTTTTTT#..#www#bb#..#wwww#wbb#............#www#bb#................#TTTTTTTTTT
y=25 TTTTTTTTTT#..#ttw#ww#..#ttwwdwww#............#ttw#ww#...=..=..=......#TTTTTTTTTT
y=24 TTTTTTTTTTP..#wcwdww#..#wwww#####............#wcwdww#............*...PTTTTTTTTTT
y=23 TTTTTTTTTT#..#www#ww#..#wcwwdwww#............#www#ww#................#TTTTTTTTTT
y=22 TTTTTTTTTT#..###d####..#wwww#wbb#............###d####...=..=..=......#TTTTTTTTTT
y=21 TTTTTTTTTT#............####d#####....................................#TTTTTTTTTT
y=20 TTTTTTTTTT#..................................############............#TTTTTTTTTT
y=19 TTTTTTTTTT#..########..##########............#wwww#wwwbb#..########..#TTTTTTTTTT
y=18 TTTTTTTTTT#..#www#bb#..#wwww#wbb#............#ttwwdwwwww#..#www#bb#..#TTTTTTTTTT
y=17 TTTTTTTTTT#..#ttw#ww#..#ttwwdwww#............#wcww#wwwww#oi#ttw#ww#..#TTTTTTTTTT
y=16 TTTTTTTTTT#..#wcwdww#..#wwww#####............#wwww###d###oi#wcwdww#..#TTTTTTTTTT
y=15 TTTTTTTTTT#..#www#ww#..#wcwwdwww#............#cwww#wwwbb#..#www#ww#..#TTTTTTTTTT
y=14 TTTTTTTTTT#..###d####..#wwww#wbb#............#wwww#wwwww#..###d####..#TTTTTTTTTT
y=13 TTTTTTTTTT#............####d#####............##d#########............#TTTTTTTTTT
y=12 TTTTTTTTTT#..........................................................#TTTTTTTTTT
y=11 TTTTTTTTTT#..........................................................#TTTTTTTTTT
y=10 TTTTTTTTTTP#############P#############....#############P#############PTTTTTTTTTT
y=9  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=8  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=7  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=6  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=5  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT
y=4  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.*.....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT
y=3  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT.......TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT
y=2  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT~~~~TT
y=1  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
y=0  TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT....TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT
```

**Leitura tática intencional**
- **Praça central (nível 1, x=35–44 · y=35–42)**: 10×8 (piso elevado + 16 tiles de escada), cercada por ruas; só se entra pelas escadas `s` no meio de cada lado — (38–41,35) ao sul, (38–41,42) ao norte, (35,38–41) a oeste e (44,38–41) a leste. Braseiros `*` em (37,37), (42,37), (37,40) e (42,40); como Δ 1,5 m < 2,5 m, a praça não dá bônus de altura, mas obriga quem chega a usar as escadas (chokepoints). Barracas `=` ladeiam as escadas em (36,34), (43,34), (36,43) e (43,43).
- **Torre de menagem (nível 2, x=14–19 · y=61–66, 6×6, 9,0 m)**: única escada em (16–17,60). Atirador no topo tem **+2** contra alvos na praça/ruas (GRID-08); empurrar alguém de lá = queda de 9 m (DMG-10).
- **Casas (`#`/`w`/`d`/`b`/`t`/`c`)**: 26 casas fechadas por paredes `#` (LoS total) com porta `d` para a rua; o interior é piso de madeira `w` com cama `b` (2 tiles), mesa `t` (2 tiles) e cadeira `c` (1 tile) — meia cobertura, sem bloquear LoS. Portas e pisos são todos alcançáveis a pé a partir do spawn do Guerreiro; cada casa tem área livre suficiente para uma criatura (1 tile) circular. Todas as casas têm pelo menos 1 cama, 1 mesa e 1 cadeira.
  - SW (residencial, x=13–34 · y=13–34): 3 casas 8×6, 2 tavernas 10×7 e 2 casebres 6×5.
  - SE (mercado/oficinas, x=45–66 · y=13–35): loja/oficina 12×8, 3 casas 8×6 e taverna 10×7; **praça do mercado** aberta em x=54–66 · y=21–28, com 6 barracas `=` em (56,22), (59,22), (62,22), (56,25), (59,25), (62,25) e braseiro em (65,24).
  - NW (castelo + casas, x=13–34 · y=44–66): 3 casas 8×6, 1 taverna 10×7, 3 casebres 6×5 e a torre de menagem.
  - NE (tavernas + casas, x=45–66 · y=44–66): 3 casas 8×6, 1 taverna 10×7, 1 loja/oficina 12×8 e 2 casebres 6×5.
- **Graxa (57,16–17)** e **gelo (58,16–17)** no beco das oficinas (SE) (terreno difícil, GRID-11); **cisterna `~` (64–66,46–48)** no NE. Braseiros de beco em (21,43) e (57,60). Nenhuma superfície é ortogonalmente adjacente a fogo no layout inicial.
- **Floresta (bordas)**: `T` bloqueia movimento, LoS e dá cobertura total, como uma muralha de árvores; avenidas de terra (4 tiles de largura) cruzam a mata nos 4 portões. Clariolas: acampamento sul (35–37,3–5) com fogueira em (36,4), acampamento de caçadores ao norte (42–44,75–77) com fogueira em (43,76) e lagos decorativos em x=2–5 · y=74–77 e x=74–77 · y=2–5.
- **Muralha**: `#` em todo o anel, com torres `P` nos cantos e nos quartos de cada lado (10, 24, 55, 69) — 3/4 de cobertura, não opaco (dá para atirar por cima da torre).

**Spawns da cidade (`CitySpawnInfo`, mesmos ids de `EArenaSpawn`)**

| Entidade | Tile | Nível | Observação |
|---|---|---|---|
| Guerreiro | (39,14) | 0 | avenida sul, a 3 tiles do portão sul |
| Lobo | (40,14) | 0 | adjacente ao Guerreiro |
| Ranger | (39,16) | 0 | atrás, na avenida sul |
| Goblin A | (40,65) | 0 | avenida norte, a 4 tiles do portão norte |
| Goblin B | (39,64) | 0 | avenida norte |
| Chefe Bugbear | (40,63) | 0 | avenida norte, entre o Goblin B e o portão |

> Alterar qualquer tile da cidade exige atualizar esta seção e os testes `ARENA-02` (`Tests/RulesCore/test_city.cpp`). Prévia renderizada: `SourceArt/Reference/city_map_preview.png`.

---

## 8. Personagens do M0 (CHR)

> Não há criação de personagem no M0: os dois heróis são **pregens fixos** definidos aqui (a spec é a fonte).

### 8.1 Guerreiro (CHR-F)

**Atributos:** FOR 16 (+3) · DES 12 (+1) · CON 14 (+2) · INT 8 (−1) · SAB 12 (+1) · CAR 10 (0)
**Proficiências:** prof +2 (níveis 1–2); salvaguardas FOR +5, CON +4; perícias Atletismo +5, Acrobacia +1, Percepção +3; Percepção passiva 13.
**Equipamento:** cota de malha (CA 16), escudo (+2 CA), espada longa. **CA 18** (19 com Defesa). **Deslocamento 6 tiles.** **Iniciativa +1.** **Peso 90 kg** (Projeto). **CD passiva de Empurrar 15** (SHV-07).

| ID | Item | Nível 1 | Nível 2 |
|---|---|---|---|
| CHR-F-01 | HP máximo | **12** (10 + CON 2) | **20** (12 + 6 + CON 2) |
| CHR-F-02 | Dado de vida | d10 | d10 |
| CHR-F-03 | Ataque corpo a corpo | **Espada longa** +5 · 1 tile · **1d8+3** cortante (uma mão, com escudo); **1d10+3** (duas mãos). Com **Duelando**: 1d8+5 | idem |
| CHR-F-04 | Second Wind | **ação bônus**, 1×/descanso curto ou longo; cura **1d10 + nível** = **1d10+1** | cura **1d10+2** |
| CHR-F-05 | Estilo de Luta | Escolha fixa do pregen: **Duelando** (+2 de dano com arma corpo a corpo de uma mão e outra mão sem arma; escudo permitido). Alternativa: **Defesa** (+1 CA enquanto usar armadura) | — |
| CHR-F-06 | Manobras de Battle Master | **não** | **2 dados de superioridade d8** (voltam em descanso curto/longo); **CD 13** = 8 + prof 2 + FOR 3. Ver tabela abaixo |
| CHR-F-07 | Action Surge | — | **1×/descanso curto ou longo**; ver ACT-12 |

**Manobras (CHR-F-06, nível 2)** — todas gastam 1 dado de superioridade d8:

| Manobra | Gatilho / custo | Efeito |
|---|---|---|
| **Ataque Empurrador** (Pushing Attack) | Ao **acertar** ataque corpo a corpo com arma (sem custo de ação extra) | Soma **1d8** ao dano; alvo Grande ou menor faz **salvaguarda de FOR CD 13** ou é empurrado **3 tiles (4,5 m)** em linha reta (trajeto do SHV-05). Não atravessa obstáculo; desnível para baixo → queda (DMG-10) |
| **Ataque Derrubador** (Trip Attack) | Ao **acertar** ataque corpo a corpo com arma | Soma **1d8** ao dano; alvo Grande ou menor faz **salvaguarda de FOR CD 13** ou fica **Caído por 2 turnos** (COND-01) |
| **Riposte** | **Reação**, quando uma criatura **erra** um ataque corpo a corpo contra você | Gasta 1 dado e faz **1 ataque corpo a corpo com arma** contra ela; se acertar, soma **1d8** ao dano |

> As manobras são ativadas ao acertar e **não** custam ação; o **Empurrar** (SHV, ação bônus comum) é outra ação — não some dano, não é manobra e não usa dado de superioridade.

### 8.2 Ranger (CHR-R)

**Atributos:** DES 16 (+3) · CON 14 (+2) · SAB 14 (+2) · FOR 10 (0) · INT 10 (0) · CAR 8 (−1)
**Proficiências:** prof +2; salvaguardas FOR +2, DES +5; perícias Atletismo +0, Acrobacia +3, Percepção +4, Furtividade +5, Sobrevivência +4; Percepção passiva 14.
**Equipamento:** couro batido (CA 12 + DES 3 = **15**), arco longo, espada curta. **Deslocamento 6 tiles.** **Iniciativa +3.** **Peso 65 kg** (Projeto). **CD passiva de Empurrar 13** (SHV-07).

| ID | Item | Nível 1 | Nível 2 |
|---|---|---|---|
| CHR-R-01 | HP máximo | **12** (10 + CON 2) | **20** (12 + 6 + CON 2) |
| CHR-R-02 | Ataque à distância | **Arco longo** +5 · alcance **12 tiles (18 m; GRID-12)** · **1d8+3** perfurante | Com **Arquearia**: **+7** |
| CHR-R-03 | Ataque corpo a corpo | **Espada curta** +5 · 1 tile · **1d6+3** perfurante (acuidade, leve) | idem |
| CHR-R-04 | **Marca do Caçador** | **Ação bônus**, concentração, alcance **12 tiles (18 m)**, 1 alvo visível. Até **1 h (600 rodadas)**. Enquanto ativo: **+1d6** de dano sempre que você acertar o alvo marcado com ataque de arma. Sem gasto de espaço nos níveis 1–2. Se o alvo cai a 0 HP, em um turno posterior você pode usar ação bônus para marcar outro | idem |
| CHR-R-05 | **Tiro Certeiro** | **Ação** (ataque à distância com arma): bônus de ataque **dobra a proficiência** (`d20 + DES + 2×prof` = **+7** com arco longo) e **não soma o modificador de atributo ao dano** (dano = dado da arma + bônus de dados, ex.: Marca do Caçador) | idem |
| CHR-R-06 | Estilo de Luta | — | **Arquearia**: +2 em ataques à distância (já refletido em CHR-R-02) |
| CHR-R-07 | Conjuração | — | **2 espaços de nível 1** (voltam em descanso longo); **2 magias conhecidas**: *Marca do Caçador* e **Golpe Enredante**; atributo SAB; **CD de magia 12**; ataque mágico +4 |
| CHR-R-08 | **Golpe Enredante** | — | **Ação bônus** + 1 espaço de nível 1; concentração até **10 rodadas**; o próximo ataque de arma que acertar antes do fim: alvo faz **salvaguarda de FOR CD 12** ou fica **preso** (COND-02) por até 10 rodadas; criatura Grande ou maior tem vantagem na salvaguarda; no início de cada turno do alvo, sofre **1d6** perfurante |

### 8.3 Lobo (pet do Ranger) (CHR-W)

| ID | Item | Valor |
|---|---|---|
| CHR-W-01 | HP máximo | `5 + 5 × nível do Ranger` → **10** (nível 1) / **15** (nível 2) |
| CHR-W-02 | CA | `13 + prof` → **15** |
| CHR-W-03 | Iniciativa | **própria**: `d20 + 2` (DES 15 → +2); entra na ordem normal (ATTR-05/06) |
| CHR-W-04 | Deslocamento | **8 tiles** (12 m) |
| CHR-W-05 | Atributos | FOR 12 (+1) · DES 15 (+2) · CON 12 (+1) · INT 3 (−4) · SAB 12 (+1) · CAR 6 (−2) |
| CHR-W-06 | Perícias / sentidos | Percepção +3, Furtividade +4; Percepção passiva 13; visão no escuro 12 tiles |
| CHR-W-07 | **Mordida** | Ação de Ataque: **+4** · 1 tile · **2d4+2** perfurante. Se o alvo é criatura Grande ou menor: **salvaguarda de FOR CD 11** ou fica **Caído por 2 turnos** (COND-01) |
| CHR-W-08 | Táticas de Matilha | Vantagem no ataque se um aliado do Lobo (Guerreiro ou Ranger) estiver a ≤1 tile do alvo e não estiver incapacitado |
| CHR-W-09 | Olfato e audição aguçados | Vantagem em Percepção (SAB) baseada em audição ou olfato |
| CHR-W-10 | **Comandos** (ação bônus do Ranger) | **Atacar / Ajudar / Recuar** — ver tabela abaixo. 1 comando por turno do Ranger; fica **pendente** até o próximo turno do Lobo (máx. 1 pendente; novo comando substitui o anterior) |
| CHR-W-11 | **Sem comando — IA defensiva** | No turno do Lobo, sem comando pendente, resolve nesta ordem: (1) HP ≤ 25% do máximo → **Recuar**; (2) inimigo a ≤1 tile do Ranger → **Atacar** esse inimigo; (3) inimigo a ≤1 tile do Lobo → **Atacar**; (4) caso contrário, move-se pelo caminho mais curto para o tile andável livre adjacente ao Ranger e **encerra o turno** (ACT-14; Esquivar não existe no BG3) |
| CHR-W-12 | Lobo a 0 HP | Fica **fora de combate** (sem death saves — DMG-05); volta com HP máximo ao final de um **descanso curto** do Ranger (Projeto; D-07) |

**Comandos (CHR-W-10)** — executados no turno do Lobo:

| Comando | Execução |
|---|---|
| **Atacar** | Usa a ação de Ataque (Mordida, CHR-W-07) contra o alvo indicado, se ainda válido (vivo, visível, ao alcance de movimento+1 tile); senão, cai na IA defensiva |
| **Ajudar** | Usa **Ajudar** (HLP) em um aliado (Ranger ou Guerreiro) a ≤1 tile: se o aliado está Downed, volta a 1 HP (HLP-02); senão remove Caído ou Queimando (HLP-03). Sem aliado válido a ≤1 tile, cai na IA defensiva (CHR-W-11). **Não** concede vantagem (HLP-04) |
| **Recuar** | Usa Desengajar (ACT-06c) e gasta o movimento afastando-se até um tile livre a ≤2 tiles do inimigo mais próximo (se já estiver a ≥3 tiles, não se move) |

### 8.4 Pesos, tamanhos e pesos de arma (SHV / THR / DIP)

| Criatura | Tamanho | Peso (g) | Origem do peso | CD passiva (SHV-07) | Limite de Empurrar `FOR × 12` (kg) |
|---|---|---|---|---|---|
| Guerreiro | Médio | 90 000 | Projeto | 15 | 192 |
| Ranger | Médio | 65 000 | Projeto | 13 | 120 |
| Lobo | Médio | 60 000 | BG3 | 12 | 144 |
| Goblin | Pequeno | 35 000 | BG3 | 12 | 96 |
| Hobgoblin | Médio | 80 000 | Projeto | 11 | 156 |
| Bugbear | Médio | 110 000 | BG3 | 12 | 180 |

| Arma | Peso (g) | Propriedade Arremesso |
|---|---|---|
| Espada longa | 1 350 | não (via THR: objeto, 1 contundente) |
| Espada curta | 900 | não (via THR: objeto, 1 contundente) |
| Arco longo | 1 100 | não (via THR: objeto, 1 contundente) |
| Arco curto | 900 | não (via THR: objeto, 1 contundente) |
| Azagaia | 900 | **sim** (via THR: dano de corpo a corpo, THR-06) |

> No BG3 o peso da criatura não inclui itens equipados. Tamanho não influencia Empurrar (só o peso, SHV-03) nem Arremessar.

---

## 9. Inimigos do M0 (ENM)

> Fichas do SRD 5.1; alcance de arcos e pesos seguem o BG3/Projeto (§8.4). **"Goblin Boss" não existe no SRD 5.1** — o chefe/elite do M0 é o **Bugbear** (chefe, CR 1) e o **Hobgoblin** (elite, CR 1/2).

| Campo | Goblin (comum) | Hobgoblin (elite) | Bugbear (chefe) |
|---|---|---|---|
| ID | ENM-01 | ENM-02 | ENM-03 |
| CR / XP | 1/4 · **50 XP** | 1/2 · **100 XP** | 1 · **200 XP** |
| Tamanho/tipo | Pequeno humanoide (goblinoide) | Médio humanoide (goblinoide) | Médio humanoide (goblinoide) |
| Peso (g) · origem | **35 000** (BG3) | **80 000** (Projeto) | **110 000** (BG3) |
| CD passiva de Empurrar (SHV-07) | 12 | 11 | 12 |
| CA | **15** (couro, escudo) | **18** (cota de malha, escudo) | **16** (couro, escudo) |
| HP | **7** (2d6) | **11** (2d8+2) | **27** (5d8+5) |
| Deslocamento | 6 tiles | 6 tiles | 6 tiles |
| FOR / DES / CON | 8 (−1) / 14 (+2) / 10 (0) | 13 (+1) / 12 (+1) / 12 (+1) | 15 (+2) / 14 (+2) / 13 (+1) |
| INT / SAB / CAR | 10 (0) / 8 (−1) / 8 (−1) | 10 (0) / 10 (0) / 9 (−1) | 8 (−1) / 11 (0) / 9 (−1) |
| Iniciativa | +2 | +1 | +2 |
| Perícias | Furtividade **+6** | — | Furtividade **+6**, Sobrevivência **+2** |
| Sentidos | visão no escuro 12 tiles; Perc. passiva 9 | visão no escuro 12 tiles; Perc. passiva 10 | visão no escuro 12 tiles; Perc. passiva 10 |
| Idiomas | Comum, Goblin | Comum, Goblin | Comum, Goblin |
| Traço 1 | **Fuga Ágil**: Desengajar como ação bônus (Esconder fora do M0, §15) | **Vantagem Marcial**: 1×/turno, +**2d6** de dano ao acertar com arma se o alvo estiver a ≤1 tile de um aliado não incapacitado | **Brutal**: arma corpo a corpo soma 1 dado extra de dano (já incluído nos ataques) |
| Traço 2 | — | — | **Ataque Surpresa**: se surpreender e acertar na 1ª rodada, +**2d6** |
| Ataque 1 | **Cimitarra** +4 · 1 tile · **1d6+2** cortante | **Espada longa** +3 · 1 tile · **1d8+1** cortante (**1d10+1** duas mãos) | **Maça estrela** +4 · 1 tile · **2d8+2** perfurante |
| Ataque 2 | **Arco curto** +4 · **12 tiles (18 m)** · **1d6+2** perfurante | **Arco longo** +3 · **12 tiles (18 m)** · **1d8+1** perfurante | **Azagaia** +4 · corpo a corpo 1 tile **2d6+2** perfurante · à distância: **Arremessar** (THR-06: +4, até 12 tiles, **2d6+2** perfurante) |

**Comportamento padrão (será refinado na semana 9 pela IA utility)**
- Goblin: ataca à distância enquanto o alvo estiver longe; ao ficar adjacente, ataca e usa Fuga Ágil para Desengajar.
- Hobgoblin: busca flanquear com um aliado a ≤1 tile do alvo (Vantagem Marcial).
- Bugbear: fecha para corpo a corpo (Maça estrela) e usa Arremessar (azagaia) se não alcançar.

---

## 10. Orçamento de encontro (ENC)

> ⚠️ **Achado de licença:** a tabela de "XP Thresholds by Character Level" / construção de encontros **não está no SRD 5.1** (é conteúdo do DMG). O SRD 5.1 traz o XP por monstro e a tabela de avanço de nível, mas não o orçamento por nível. Portanto `base_solo` é **regra do projeto** (inspirada nas faixas conhecidas de 5e), não conteúdo SRD.

| ID | Regra | Valor |
|---|---|---|
| ENC-01 | `base_solo(n)` (Projeto) | Tabela abaixo — orçamento de XP para **1 personagem** de nível `n` com recursos cheios |
| ENC-02 | Multiplicador | `M(k) = round(k^0.9 × 10⁶)` em ponto fixo: k=1 → 1 000 000 · 2 → 1 866 066 · 3 → 2 687 875 · 4 → 3 482 202 · 5 → 4 256 700 · 6 → 5 015 753 |
| ENC-03 | Orçamento | `orçamento(n, k) = (base_solo(n) × M(k)) div 10⁶` (divisão inteira; `k = min(jogadores na abertura, 6)`) — equivalente a `floor(base_solo × k^0.9)` para toda a tabela |
| ENC-04 | Tetos | **6 jogadores** e **24 unidades** por bolha; composição que exceda 24 unidades para no 24º e ignora a sobra |
| ENC-05 | Congelamento | O orçamento é calculado **uma única vez na abertura** da bolha (`k` = jogadores presentes). Entrar depois **não** recalcula nada |
| ENC-06 | Reforços | Jogador que entra depois gera **reforços anunciados** (fim da rodada anterior): XP extra = `orçamento(n, k_novo) − orçamento(n, k_abertura)`; onda entra na rodada seguinte; inimigos em campo **nunca** recebem buff |
| ENC-07 | Sobra | Orçamento não precisa ser gasto exatamente; vale `Σ custos ≤ orçamento` |
| ENC-08 | Alavancas (nesta ordem) | 1) número de unidades · 2) lacaio de 1 HP · 3) template veterano · 4) multiplicador de HP. **Nunca** escalar CA e DC |
| ENC-09 | Custo do lacaio | Mesma ficha com **HP máximo 1**; custo = `floor(XP × 50 / 100)` → goblin **25**, hobgoblin **50**, bugbear **100** |
| ENC-10 | Custo do veterano | HP máximo `+50%` (floor), **+2** de dano por acerto, **+1 ataque** quando usa a ação de Ataque; custo = **2 × XP** |
| ENC-11 | Custo do multiplicador de HP | `+25%` do HP máximo por passo, máximo **2 passos**; custo = `XP × (100 + 25 × passos) / 100` (floor); último recurso |

**`base_solo(n)` (Projeto) — coluna "mortal" de 5e, como referência de dificuldade:**

| Nível `n` | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `base_solo(n)` | **100** | **200** | 400 | 500 | 1 100 | 1 400 | 1 700 | 2 100 | 2 400 | 2 800 | 3 600 | 4 500 |

**`orçamento(n, k)` — tabela fechada (inteiros, ENC-03):**

| Nível \ k | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| **1** | **100** | **186** | 268 | 348 | 425 | 501 |
| **2** | **200** | **373** | 537 | 696 | 851 | 1 003 |
| 3 | 400 | 746 | 1 075 | 1 392 | 1 702 | 2 006 |
| 4 | 500 | 933 | 1 343 | 1 741 | 2 128 | 2 507 |
| 5 | 1 100 | 2 052 | 2 956 | 3 830 | 4 682 | 5 517 |
| 6 | 1 400 | 2 612 | 3 763 | 4 875 | 5 959 | 7 022 |
| 7 | 1 700 | 3 172 | 4 569 | 5 919 | 7 236 | 8 526 |
| 8 | 2 100 | 3 918 | 5 644 | 7 312 | 8 939 | 10 533 |
| 9 | 2 400 | 4 478 | 6 450 | 8 357 | 10 216 | 12 037 |
| 10 | 2 800 | 5 224 | 7 526 | 9 750 | 11 918 | 14 044 |
| 11 | 3 600 | 6 717 | 9 676 | 12 535 | 15 324 | 18 056 |
| 12 | 4 500 | 8 397 | 12 095 | 15 669 | 19 155 | 22 570 |

**Blueprints do M0 (composições de teste; `Σ XP ≤ orçamento`):**

| Nível | k | Orçamento | "Normal" | "Chefe/elite" |
|---|---|---|---|---|
| 1 | 1 | 100 | 2 goblins (**100**) · ou 4 lacaios goblin (**100**) | 1 hobgoblin (**100**) |
| 2 | 1 | 200 | 4 goblins (**200**) · ou 3 goblins + 2 lacaios (**200**) | 1 bugbear (**200**) · ou 1 hobgoblin + 2 goblins (**200**) |
| 1 | 2 | 186 | 3 goblins (**150**) · ou 1 hobgoblin + 3 lacaios (**175**) | 1 hobgoblin + 1 goblin (**150**) |
| 2 | 2 | 373 | 7 goblins (**350**) · ou 1 bugbear + 3 goblins (**350**) | 1 bugbear + 1 hobgoblin + 1 goblin (**350**) |

Exemplo de reforço (ENC-06): nível 1, abre com k=1 (100); entra 2º jogador → XP extra = 186 − 100 = **86** (1 goblin + 1 lacaio = 75, ou 3 lacaios = 75).

---

## 11. Tempo, timeout, reação e bolha (TIME)

> Timers vivem no runtime (UE). O `RulesCore` só recebe o evento resultante. Valores em milissegundos (int64).

| ID | Regra | Valor |
|---|---|---|
| TIME-01 | Tempo real de turno por jogador (Projeto) | Escala com `k` = jogadores ativos na instância: **k=1 → 60 000 ms** · **2–3 → 40 000** · **4–6 → 30 000** · **7–10 → 20 000** · **11–20 → 15 000** · **21–40 → 10 000**. O teto de 40 jogadores é o teto de instância; o timer nunca fica abaixo de 10 000 ms. M0 (solo) = 60 000 ms |
| TIME-02 | Botão "Pronto" | Encerra o turno na hora; recursos não usados são perdidos (ACT-14) e registrados no ledger como expirados (EXPL-04) |
| TIME-03 | Timeout (Projeto, v1.1 sem Esquivar) | 1º turno perdido consecutivo: o turno termina sem agir (equivale a "Pronto" forçado; contador = 1). 2º consecutivo: o turno termina sem agir e o contador zera — **Esquivar não existe no BG3**, nenhuma condição extra é aplicada. Qualquer ação declarada zera o contador. O contador persiste entre turnos do mesmo personagem |
| TIME-04 | Janela de reação | **5 000 ms**; expirou = reação não é usada. Auto-resposta por tipo de gatilho: **Perguntar / Sempre usar / Nunca usar** (padrão: Perguntar) |
| TIME-05 | Bolha — raio | **30 m = 20 tiles**; entrada: 30 m + LoS; saída voluntária: teste de fuga contestado (Atletismo vs. Percepção, ATTR-07) **ou** ataque de oportunidade; PvP fora do M0 |
| TIME-06 | Estados da bolha | `idle → tensão → aberta → rodadas → resolução → cooldown`; **cooldown = 10 000 ms** |
| TIME-07 | Detecção (solo) | Inimigo hostil detecta jogador a ≤30 m com LoS → `tensão`; abertura congela o orçamento (ENC-05) com `k` = jogadores presentes |
| TIME-08 | Descanso curto (Projeto) | **2 por dia**; consome suprimento; restaura Second Wind, Action Surge, dados de superioridade e o Lobo (CHR-W-12); magias do Ranger voltam em descanso longo (CHR-R-07) |
| TIME-09 | Descanso longo (Projeto) | Só em acampamento/estalagem; cooldown de **12 h reais**; restaura HP, dados de vida, espaços de magia e remove Ferido (COND-07) |
| TIME-10 | Tempo relativo de turno | **1 turno = 5 s** (tempo relativo usado como referência para o bloqueio fora de combate e para narrativa/apresentação). **Não** controla o timer real do turno (TIME-01) nem substitui durações em turnos/rodadas (COND-08) |
| TIME-11 | Ações fora de combate (BG3; intervalo Projeto) | **Fora de combate:** o personagem pode usar qualquer ação a qualquer momento, sem iniciativa; após cada uso, espera **5 000 ms** (tempo relativo de 1 turno, TIME-10) antes de usar a próxima ação. **Em combate:** a ação só pode ser usada no **próprio turno** e respeita a economia de ações (ACT-01). O bloqueio de 5 s não vale dentro do turno nem substitui custos de ação; se o combate abrir durante o bloqueio, ele é ignorado e vale o turno normal |

### 11.1 Sugestões de jogada e explicabilidade (EXPL)

> Sugestões são **consulta pura** sobre o estado de jogo: entram no `RulesCore` como função sem efeito colateral (não consome RNG, não muta estado). Quem executa é o comando do jogador; o servidor sempre valida de novo.

| ID | Regra | Valor |
|---|---|---|
| EXPL-01 | Sugestões de jogada (Projeto) | Para o personagem ativo, retornar **1–3** jogadas legais recomendadas, ordenadas por heurística data-driven de **classe/subclasse** (ex.: Guerreiro prioriza engajar/cobrir; Ranger prioriza linha de tiro/alcance; pet prioriza comando seguro). Cada sugestão inclui: ação/habilidade, alvo ou tile/área, custo (ação/bônus/reação/movimento), efeito esperado, chance/estimativa inteira e IDs de regra. **Nunca** incluir ação ilegal; se não houver sugestão, retornar lista vazia. A UI pode ocultar/desligar; nunca executa sozinha |
| EXPL-02 | Ações visíveis fora do turno | O HUD de um personagem cujo turno não é o atual exibe o mesmo painel de ações em **modo leitura**: todas as ações conhecidas, custo, alcance e estado (disponível/bloqueado) com motivo. Inclui prévia dos gatilhos de reação que podem ser oferecidos naquele turno (TIME-04). Ver o painel não permite agir fora do turno |
| EXPL-03 | "Por que não posso usar?" | Qualquer ação/recurso bloqueado deve ter tooltip com: (1) recurso/reobro faltante e valor atual, (2) motivo de estado (fora do turno, sem alvo, fora de alcance, sem LoS, condição, descanso necessário), (3) ID da regra aplicável (ACT/COND/GRID/CHR) e, quando houver, o evento que consumiu o recurso |
| EXPL-04 | Ledger de recursos (audit trail) | Toda mutação de recurso gera um registro append-only no servidor: `seq`, `round`, `turn`, `actor`, `resource` (`action`, `bonus`, `reaction`, `movement`, `spell_slot_1`…, `superiority_die`, `action_surge`, `pet_command`…), `delta` (inteiro), `cause_ability`, `rule_id`, `target`, `ref_seq` (rolagem/evento que originou) e `note`. Recursos não usados que expiram no fim do turno entram com `delta = −restante` e `cause_ability = "expirou"`. O histórico exibido no tooltip é leitura desse ledger — a UI nunca o calcula por conta própria |
| EXPL-05 | Rastreabilidade no log | Cada consumo/perda de recurso referencia o `seq` correspondente no log de combate; o tooltip mostra o texto legível (`"Reação gasta: Ataque de Oportunidade (ACT-10) vs goblin-a — R2 T1 [seq 42]"`). O formato fixo de 22 campos do log de rolagens (§12) não muda |

---

## 12. Log de rolagens (LOG)

- Formato: **JSON Lines** (UTF-8, 1 objeto por rolagem, `\n`), exportável também em texto legível. Append-only, determinístico: mesma seed + mesmas entradas = mesmo arquivo byte a byte (campos de relógio/timer **não** entram no log determinístico).
- **Ordem fixa das chaves** (todas presentes; `null` quando não se aplica):

| # | Campo | Tipo | Descrição |
|---|---|---|---|
| 1 | `seq` | int | Sequencial do encontro, começa em 1 (também é o `r` de DICE-03) |
| 2 | `round` | int | Rodada (1…) |
| 3 | `turn` | int | Posição na ordem de iniciativa (0…) |
| 4 | `actor` | string | `id` de quem rola (`"guerreiro"`, `"goblin-a"`…) |
| 5 | `target` | string \| null | `id` do alvo |
| 6 | `kind` | enum | `initiative`, `attack`, `damage`, `save`, `check`, `heal`, `death_save`, `condition` |
| 7 | `ability` | string \| null | Ação/habilidade/fonte (`"espada_longa"`, `"second_wind"`, `"mordida"`, `"fogo"`…) |
| 8 | `seed` | string | `roll_seed` em hex de 16 dígitos com prefixo `0x` |
| 9 | `expression` | string | `"1d20+5"`, `"2d6+3"`… |
| 10 | `dice` | int[] | Todos os dados rolados, na ordem (brutos, sem descarte) |
| 11 | `kept` | int[] | Dados mantidos (vantagem/desvantagem); igual a `dice` quando não há descarte |
| 12 | `modifier` | int | Soma de modificadores |
| 13 | `total` | int | `Σ kept + modifier` (DICE-05) |
| 14 | `target_value` | int \| null | CA (ataques) ou CD (testes/salvaguardas) |
| 15 | `outcome` | enum | Ataque: `crit_hit`, `hit`, `miss`, `auto_miss` · Teste/salva: `success`, `failure` · Dano: `applied`, `resisted`, `vulnerable`, `immune` · Cura: `healed` · Death save: `success`, `failure` (BG3: sem crítico; 1 natural = `failure`; 20 natural = `success`) |
| 16 | `ref` | int \| null | `seq` da rolagem que originou esta (ex.: dano → ataque; queda → empurrão) |
| 17 | `damage` | int \| null | Dano/cura final aplicado |
| 18 | `damage_type` | string \| null | `slashing`, `piercing`, `bludgeoning`, `fire`… |
| 19 | `hp_before` | int \| null | HP do `target` antes |
| 20 | `hp_after` | int \| null | HP do `target` depois |
| 21 | `conditions` | string[] | Condições adicionadas/removidas (prefixo `+`/`−`, ex.: `"+prone"`) |
| 22 | `note` | string | Texto livre curto; vazio `""` no caso normal |

**Exemplo (uma linha):**
```json
{"seq":7,"round":1,"turn":3,"actor":"guerreiro","target":"goblin-a","kind":"attack","ability":"espada_longa","seed":"0xE220A8397B1DCDAF","expression":"1d20+5","dice":[16],"kept":[16],"modifier":5,"total":21,"target_value":15,"outcome":"hit","ref":null,"damage":null,"damage_type":null,"hp_before":7,"hp_after":7,"conditions":[],"note":""}
```
**Texto (mesma linha):** `[seq 7 · R1 T3] guerreiro → goblin-a ataca (espada_longa) 1d20+5 = 16+5 = 21 vs CA 15 → hit`

> `RollRecord` no `RulesCore` = subconjunto `{seq, seed, expression, dice, kept, modifier, total}` (roadmap §2.5); os demais campos são enriquecidos pela camada de combate/log.
>
> **Ações BG3 no log (v1.1):** Empurrar (SHV-02) → `kind="check"`, `ability="empurrar"`, `expression="1d20+Atletismo"`, `target_value`=CD passiva; Arremessar (criatura, THR-07) → `kind="check"`, `ability="arremessar"`; superfícies (GRID-11) → `kind="save"`, `ability="gelo"`/`"graxa"`, `target_value=12`; queda (DMG-10) → `kind="damage"`, `ability="queda"`, `ref` = `seq` do empurrão/arremesso (ou `null`); Queimando (COND-09) → `kind="damage"`, `ability="queimando"`, `damage_type="fire"`; **Eletrocutado (COND-10) → `kind="damage"`, `ability="eletrocutado"`, `damage_type="lightning"`; Toxina de superfície (COND-11) → `kind="damage"`, `ability="toxina"`, `damage_type="poison"`; combos de superfície (§6.2) não geram rolagem própria — a conversão entra em `note` do evento que a causou (ex.: `"agua->eletrificada"`, `"gelo->agua"`, `"agua->vapor"`)**; death save (DICE-09) → `kind="death_save"`, `expression="1d20"`, `modifier=0`. O formato de 22 campos não muda.

---

## 13. Rastreabilidade: spec → `RulesCore` → teste

| Spec | Módulo/alvo em `RulesCore` | Teste previsto (`Tests/RulesCore/`) |
|---|---|---|
| CONV-01…11, ATTR-01…07 | `Grid`, `Attributes` | `test_attributes.cpp`, `test_grid.cpp` |
| DICE-01…10 + vetores §2 | `Dice` | `test_dice.cpp` |
| ACT-01…14 | `ActionEconomy` | `test_action_economy.cpp` |
| JMP-01…08, SHV-01…09, THR-01…10, HLP-01…05, DIP-01…05 (§4A) | `ActionsBg3` (pulo, empurrar, arremessar, ajudar, dip) | `test_actions_bg3.cpp` |
| COND-01…11 | `Conditions` | `test_conditions.cpp` |
| DMG-01…11 | `Damage` | `test_damage.cpp` |
| GRID-01…14 (superfícies dinâmicas e combos §6.1–§6.2) | `GridMap`, `FSurfaceLayer` | `test_grid.cpp`, `test_surfaces.cpp` |
| ARENA-01 (grid, contagens, spawns, LoS/cobertura em tiles-chave) | fixture de `GridMap` | `test_arena.cpp` |
| ARENA-02 (cidade 80×80, floresta `T`, portões, praça/torre, 26 casas habitáveis com `w`/`d`/`b`/`t`/`c`, spawns e conectividade) | `BuildCityMap`, `CitySpawnInfo` | `test_city.cpp` |
| CHR-F-01…07, CHR-R-01…08, CHR-W-01…12 | `Combatant`/`Ability` (dados) | `test_m0_roster.cpp` |
| ENM-01…03 | `Combatant` (dados) | `test_m0_roster.cpp` |
| ENC-01…11 + tabelas §10 | `Encounter` | `test_encounter.cpp` |
| LOG §12 | `Log` | `test_log.cpp` |
| TIME-01…09 | runtime UE (fora do `RulesCore`) | roteiro manual/automação UE (semana 7–8) |

**Casos de fumaça obrigatórios do M0 (fecham a spec ponta a ponta):**
1. `ENC`: `orçamento(1,1)=100`, `(2,1)=200`, `(1,2)=186`, `(2,2)=373`; blueprints da §10 todos com `Σ ≤ orçamento`.
2. `DICE`: vetores da §2 batem exatamente.
3. `GRID`/`ARENA` (LoS por Bresenham, §7): (5,2)→(5,9) atravessa `=` em (5,5) → **meia cobertura** (+2); (16,12)→(21,8) atravessa `P` em (19,10) → **3/4** (+5); (16,13)→(20,14) atravessa `#` em (17,13)/(18,13) → **LoS bloqueada**.
4. `ENC` + `Combatant`: composição nível 1 solo (2 goblins, 100 XP) válida; nível 2 solo chefe (1 bugbear, 200 XP) válida.
5. `JMP`/`GRID`: Guerreiro (FOR 16) salta até 5 tiles (7,5 m) por 2 de movimento + ação bônus, sem provocar ataque de oportunidade; Ranger (FOR 10) salta 3 tiles; nível 2 = 9,0 m → high ground +2 contra nível 0 e −2 no inverso; nível 1 (1,5 m) → 0.
6. `SHV`: Guerreiro empurra goblin (Atletismo +5 vs CD 12; distância 3 tiles; 35 kg ≤ 192 kg); goblin (FOR 8) não pode empurrar o Bugbear (110 kg > 96 kg) e empurra o Ranger (65 kg) 1 tile; aliado = sucesso automático sem rolagem.
7. `THR`: Bugbear arremessa azagaia (18 m = 12 tiles, +4, 2d6+2 perfurante); Guerreiro arremessa goblin (35 kg ≤ 51,2 kg; 6 m = 4 tiles; +5; 1d4 contundente; goblin pousa Caído 1 turno).
8. `DMG`/`COND`: queda de 9,0 m em personagem de 12 HP → 4 de dano (33%) + Caído 2 turnos; queda de 7,5 m → 3 de dano (25%), sem Caído; queda de 1,5 m → 0. Fogo aplica Queimando (1d4 no início do turno seguinte); Help remove Caído/Queimando e levanta Downed a 1 HP sem dar vantagem.

---

## 14. Decisões registradas (D-01…D-23)

> **D-01…D-12:** confirmadas em 22/12/2026 com o valor recomendado. **D-13…D-23:** propostas na revisão v1.1/v1.2 (revisão BG3) — adotadas no texto da spec, **pendentes de confirmação explícita** do dono do projeto. Mudança futura nesses números = nova decisão nesta tabela + ajuste dos testes correspondentes.

| ID | Questão | Decisão vigente |
|---|---|---|
| **D-01** | Manobras de Battle Master no Guerreiro (SRD: nível 3) | Nível 2 do M0 com **2 dados de superioridade d8** (voltam em descanso curto/longo), **CD 13**; ver CHR-F-06 |
| **D-02** | Estilo de Luta do Guerreiro ("+1 CA com escudo" no plano) | **Defesa** = +1 CA usando **armadura** (SRD); escudo continua +2 CA. O pregen usa **Duelando** (+2 de dano); Defesa fica como alternativa |
| **D-03** | Efeito de **Tiro Certeiro** | Ação de ataque à distância com arma: **dobra a proficiência** no ataque (+7 com arco longo) e **não soma o modificador de atributo ao dano**; bônus de dados (ex.: Marca do Caçador) continuam valendo |
| **D-04** | Ataque Empurrador / Ataque Derrubador (manobras de Battle Master) | Regras de manobra do SRD (equivalentes às do BG3): sem ação extra (gatilho = acertar), **+1d8** de dano, salva **FOR CD 13**, empurra **3 tiles (4,5 m)** / deixa **Caído por 2 turnos**; alvo Grande ou menor. Não confundir com o **Empurrar** comum (D-15) |
| **D-05** | `base_solo(n)` (tabela de dificuldade não está no SRD 5.1) | Tabela própria do projeto (§10), coluna "mortal": 100, 200, 400, 500, 1 100, 1 400, 1 700, 2 100, 2 400, 2 800, 3 600, 4 500 |
| **D-06** | Efeito de **Ferido** (o plano só dá a duração) | HP máximo pela metade (`floor(HPmax/2)`) por **600 s reais**; cura não passa desse teto; recebida ao voltar da morte; sai ao fim do tempo ou em descanso longo |
| **D-07** | Lobo a 0 HP | Fica **fora de combate** (sem death saves); volta com HP máximo ao fim de um **descanso curto** do Ranger |
| **D-08** | Grid, altura e cobertura | Diagonal custa 1 tile e é proibida se os dois tiles ortogonais adjacentes estiverem bloqueados; cobertura ignora tiles adjacentes ao atacante; **regra de altura substituída por D-20** (high ground ±2 se desnível ≥ 2,5 m); `P` não bloqueia LoS; `#` bloqueia; `=` e `P` dão meia/3-4 cobertura |
| **D-09** | RNG e derivação de seed | SplitMix64 + amostragem por rejeição (DICE-04); `roll_seed(r) = mix(master_seed + r × G)`; vetores de teste da §2 congelados |
| **D-10** | Inimigos elite/chefe do M0 ("Goblin Boss" não é SRD) | **Hobgoblin** (elite, CR 1/2, 100 XP) e **Bugbear** (chefe, CR 1, 200 XP) |
| **D-11** | Durações de condições fora das habilidades | **Preso**: até 10 rodadas (Golpe Enredante, com 1d6 no início do turno do alvo); **Atordoado**: duração definida pela fonte (nenhuma fonte no M0) |
| **D-12** | Marca do Caçador no nível 1 (SRD: magia de nível 1, slots só no nível 2) | Habilidade de nível 1 **à vontade** (1 alvo, concentração, +1d6, alcance 12 tiles/18 m); os 2 espaços de nível 1 do Ranger nível 2 servem para Golpe Enredante |
| **D-13** | Escopo da revisão BG3 | Regras **físicas** e diretamente ligadas passam a seguir o BG3: Pular (JMP), Empurrar (SHV), Arremessar (THR), Ajudar (HLP), Dip (DIP), queda (DMG-10), Caído (COND-01), Downed/death saves (COND-06/DICE-09), Queimando e superfícies (COND-09/GRID-11), high ground (±2; GRID-08), alcance à distância (GRID-12), ameaça/alvo próximo (GRID-13), ataque de oportunidade (ACT-10), Correr/Desengajar (ACT-06b/c), remoção de Esquivar (ACT-06d/COND-05/TIME-03). O restante (iniciativa d20, crítico, proficiência, XP etc.) continua SRD 5.1. Divergências conscientes listadas abaixo da tabela |
| **D-14** | Pulo no grid | Custo: ação bônus + 2 tiles de movimento. Alcance: `(45 + 10 × max(0, floor((FOR−10)/2))) div 15` tiles → FOR 8–13: 3 · 14–15: 4 · 16–19: 5 · 20: 6. Linha reta em 8 direções; salta sobre `=`, `~`, `i`, `o`, `*`, `s` e criaturas; não atravessa `#`/`P`; desnível até o alcance em níveis de 1,5 m; descer sofre queda (DMG-10); **não provoca ataque de oportunidade** (página Jump do BG3 não cita OA; decisão de projeto para o pulo funcionar como mobilidade, como no jogo) |
| **D-15** | Empurrar (Shove) comum | Ação bônus, 1 tile, `d20 + Atletismo` vs CD passiva `10 + max(Atletismo, Acrobacia)` do alvo (CD ±5 por vantagem/desvantagem na perícia), sem 1/20 automático, aliado = sucesso automático, limite `peso ≤ FOR × 12 kg`. Distância (fórmula própria; a do jogo não é pública, limites 1 m e 6 m): `clamp(1, 4, 1 + floor((FOR−10)/3) − floor(peso_g/55000))` tiles. Direção: afastando em linha reta; para em obstáculo/borda/nível maior; nível menor = queda (DMG-10); não deixa Caído sozinho |
| **D-16** | Arremessar (Throw) | Ação. Peso máx `FOR²/5 kg`. Alcance `clamp(3, 18, (3000×FOR² − 8×peso_g) div (2×peso_g))` m → `max(2, range_m×2 div 3)` tiles. Dano por peso (objeto/criatura): <10 kg = 1; 10–50 kg = 1d4; >50 kg = 2d4 contundente. Arma com Arremesso (azagaia) = dano de corpo a corpo. Ataque à distância com FOR contra a CA do alvo; impacto só na criatura alvo (Projeto). Criatura arremessada: teste de Atletismo vs a CD passiva do SHV, sem vantagem por escondido, e pousa Caída 1 turno. Peso > metade do alvo: empurra 1 tile; peso > alvo: alvo Caído 1 turno |
| **D-17** | Ajudar (Help) | Ação, 1 tile (2 m). Remove Downed (volta a 1 HP, zera death saves), Caído e Queimando. **Não** concede vantagem (o Help do SRD/ACT-06a foi removido). Quem é curado só usa ação bônus até o fim da rodada |
| **D-18** | Dip | Ação bônus, 2 tiles (3 m): superfície de fogo `*` ou criatura/objeto Queimando → Dipped in Fire por 3 turnos (+1d4 de fogo por acerto com a arma); água lava o Dip; não altera a superfície; duas armas = ambas; não vale para armas arremessadas |
| **D-19** | Queda e altura da arena | Fórmula BG3 em dm: `H < 40` → 0 e sem queda; `H ≥ 40` → `((HPmax + HPtemp) × (H − 40)) div 170 + 1` contundente; Caído 2 turnos se `4 × dano_bruto > HPmax` (resistência não muda o limiar). `DMG-07` (morte por dano excedente) removido. Arena: níveis **0 m, 1,5 m e 9,0 m** (o nível 2 sobe de 3,0 m para 9,0 m para que a queda cause dano e Caído no BG3) |
| **D-20** | Altura, alcance e ameaça | High ground/low ground: ±2 em todos os attack rolls se `abs(Δz) ≥ 2,5 m` (≥ 25 dm). Arcos: alcance normal 12 tiles (18 m; sem alcance longo); região alvejável = cilindro `horizontal ≤ 12 + desnível a favor (em tiles de 1,5 m)`; desvantagem se `dx² + dy² + dz² > 144`. Threatened (hostil a ≤1 tile) e alvo a ≤2 tiles (3 m) = desvantagem em ataque à distância. Cobertura +2/+5 mantida como (Projeto) — o BG3 não tem bônus de cobertura |
| **D-21** | Caído, Downed, death saves, Queimando, superfícies e Esquivar | Caído: não age; desvantagem em salvaguardas de FOR/DES; vantagem contra a ≤2 tiles; sem crítico automático; levantar = metade do deslocamento máximo; cair no próprio turno encerra o turno; quebra concentração; dura 2 turnos (queda, Mordida, Trip, peso) ou 1 turno (graxa, gelo, arremesso). Downed/death save: 10+ sucesso, ≤9 falha, 1 = 1 falha, 20 = 1 sucesso (sem cura); dano = 1 falha, crítico = 2 (corpo a corpo sempre crítico); estável mantém falhas; cura/Help zera e limita a ação bônus até o fim da rodada. Queimando: 1d4 de fogo no início do turno, 1 turno (fogo), removida por Help/água/cura, imune em água. Graxa e gelo: salvaguarda de DES CD 12 (CD fixa no gelo, Projeto) ou Caído 1 turno; 1 teste por criatura por turno. Esquivar removido (ACT-06d, COND-05, TIME-03 sem penalidade extra) |
| **D-22** | Pesos, tamanhos e pesos de arma | Criaturas: Guerreiro 90 kg e Ranger 65 kg (Projeto); Lobo 60 kg, Goblin 35 kg e Bugbear 110 kg (BG3); Hobgoblin 80 kg (Projeto). Armas (BG3): espada longa 1,35 kg; espada curta, arco curto e azagaia 0,9 kg; arco longo 1,1 kg. Tudo em gramas no `RulesCore` (CONV-12) |
| **D-23** | Superfícies dinâmicas, condições de chão e combos elementais (BG3) | Superfície é **camada dinâmica** do tile (tipo + duração no estado do encontro), não só símbolo do mapa. **Água/Sangue + dano de raio → Água/Sangue Eletrificado**: 1d4 de **raio** no início do turno de quem está na superfície (COND-10), dura **2 turnos** e volta à água/sangue; eletrifica **toda a região conectada ortogonalmente** ao tile atingido. **Água/Sangue/Álcool + frio → Gelo**; **Água + fogo → Vapor** (sem dano; nuvem fora do M0); **Gelo + fogo → Água**; **Graxa/Óleo/Álcool + fogo → Fogo**. **Superfícies de veneno** (criadas por habilidades/itens, não por tiles do mapa): Simples 1d4, Serpente 1d6, Wiverno 1d8, Verme Púrpura 1d10 de dano de veneno por turno (COND-11); **Toxina simples é dippable** (+1d4 de veneno por acerto, DIP-02/03); veneno **não** é inflamável nem eletrificável. Água (inclusive eletrificada) remove Dipped in Fire/Poison. Conversão de superfície não gera rolagem própria (vai em `note` do evento); tick de dano = 1 `RollRecord` por tick (ACT-02.3). Regra de propagação ortogonal (4 direções) e fidelidade ao bg3.wiki (Surfaces / Electrified Water / Encumbered) — implementada em `FSurfaceLayer` (`RulesCore/Surfaces.h/.cpp`) e coberta por `test_surfaces.cpp`. `Steam`/`Vapor` e `Blood` existem na camada dinâmica; nuvem/obscuridade e superfícies de sangria continuam fora do M0 |

> **Marcas de origem na v1.1:** **(BG3)** = reproduz o jogo; **(Projeto)** = regra própria ou adaptação de grid/valor não publicado; **(SRD)** = D&D 5e SRD 5.1. Os valores "Projeto" fora das ações físicas continuam: `base_solo` e alavancas (§10), Ferido (COND-07), descansos, bolha e timers (§11), cobertura (GRID-06) e Lobo fora de combate (DMG-05/CHR-W-12).
>
> **Divergências conscientes em relação ao BG3 (permanecem SRD/Projeto):** iniciativa d20 + DES (BG3 usa d4); 1/20 naturais sem efeito em testes de perícia e salvaguardas (BG3: 1 natural sempre falha e 20 natural sempre passa em teste de perícia; salvaguardas de combate iguais ao SRD); dados de vida e descansos; `base_solo` e orçamento; Ferido; cobertura +2/+5; Lobo a 0 HP fora de combate; Marca do Caçador à vontade no nível 1; magias e espaços do Ranger. Se alguma dessas também tiver de seguir o BG3, registrar decisão nova.
>
> **Mudanças de regra do BG3 aplicadas nesta revisão (fontes: páginas do bg3.wiki listadas no histórico da tarefa):** Jump, Shove, Throw, Help, Dip, Prone, Downed/Death saving throw, Falling damage, High ground rules, Threatened, Opportunity Attack, Burning, Fire/Grease/Ice/Water surfaces, Surfaces, Electrified Water, Electrolyzed/Electrified Blood, Simple Toxin/Serpent Venom/Wyvern Poison/Purple Worm Poison surfaces e a página "D&D 5e rule changes".

---

## 15. Fora do M0 (não implementar/testar agora)

Rede/multiplayer e replicação · persistência · criação de personagem e raças · Mago, Clérigo, Ladino, Monge · níveis 3+ · loot, XP de recompensa e contribuição (M1) · Cunning Action, familiar, Arma Espiritual · PvP e flag · magias além de Marca do Caçador e Golpe Enredante · objetos/caixotes destrutíveis · **Esconder (Hide) e Furtividade** · escalada/natação · **grappling, empurrar para abismo/morte instantânea, queda com dano de esmagamento ("crushing"), arremesso de poções, armas improvisadas, troca de armas em combate, coatings/toxinas compostas (no M0 só Dip em fogo/toxina simples; superfícies de toxina já existem na camada dinâmica)** · regras de nuvem/obscuridade do Vapor e Sangue como superfície de mapa (os tipos existem em `FSurfaceLayer`, sem símbolo no mapa) · condições fora de COND-01…11 e das removidas por HLP-03.
