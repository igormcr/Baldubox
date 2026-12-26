# Direção de arte — Baldubox

> Este documento é a **bíblia de arte** do projeto. Ele detalha a §9 do
> [plano do projeto](../plano-rpg-sandbox-mmo.md) e serve de guia prático para produzir assets
> do **M0 (protótipo de combate)**. O escopo visual do M0 é a arena de
> [m0-spec.md §7](m0-spec.md) e o elenco de [m0-spec.md §8–§9](m0-spec.md).

## 1. Objetivo e escopo

O M0 precisa de **poucos assets, muito legíveis**. A meta não é um mundo medieval
completo: é uma arena tática que "parece D&D/Baldur's Gate 3" o suficiente para o
playtest de 20 minutos e que sirva de base para o vertical slice (M1).

Ordem de prioridade (não inverter):

1. **Legibilidade tática** — dá para ler altura, cobertura, superfícies e unidades em 1 segundo?
2. **Atmosfera** — luz quente/fria, materiais gastos, silhuetas fortes.
3. **Fidelidade** — só depois de 1 e 2.

> **Regra de ouro:** caixa cinza com luz e câmera boas vale mais que modelo bonito
> com luz ruim. Iluminação e câmera fazem 70% do "look BG3".

## 2. Pilares visuais — "no formato de BG3" sem copiar o BG3

| Pilar | O que significa na prática |
| --- | --- |
| **Semi-realista contido** | Proporção ~1:7,5; nada de cartoon/chibi nem fotorrealismo de trailer. Realista no material, econômico na geometria de personagem. |
| **Mundo gasto** | Pedra lascada, musgo, madeira úmida, couro surrado, ferro com ferrugem. Nada de fantasia "lustrada". |
| **Luz como personagem** | Poças quentes de tocha/fogo contra sombra fria azulada. Contraluz (rim light) marcada, sombras suaves (Lumen). |
| **Silhueta primeiro** | Cada classe e cada inimigo tem contorno reconhecível a 20 m — armadura pesada, arco e capa, lobo agachado, goblin miúdo, bugbear corpulento. |
| **Paleta controlada** | Ambiente dessaturado (terra, pedra, musgo). Cor saturada é **reservada** para magia, fogo, água/gelo e UI. |
| **Leitura tática** | Alturas (0 / 1,5 m / 9 m), muretas, pilares e superfícies (fogo, água, gelo, graxa) têm tratamento visual distinto e imediato. |

### 2.1 Paleta mestra

| Uso | Cor | Hex aprox. |
| --- | --- | --- |
| Pedra clara / calcário | areia fria | `#8C8574` |
| Pedra média | cinza-oliva | `#6B6558` |
| Pedra escura / sombra | grafita quente | `#4A463D` |
| Madeira clara | carvalho | `#7A5C3E` |
| Madeira escura | nogueira | `#3D2E20` |
| Terra / lama | marrom | `#5A4632` |
| Musgo / folhagem | verde-oliva | `#4F5D3A` / `#6B7A4A` |
| Ferro | azul-acinzentado | `#3A3D42` |
| Aço polido | cinza claro | `#8A9099` |
| Latão / ouro velho | amarelo queimado | `#B08D4F` |
| Couro | marrom-avermelhado | `#6A4630` |
| **Luz quente** (tocha) | âmbar | `#FFB25C` |
| **Fogo** | laranja | `#FF7A2E` |
| **Luz fria** (luar/névoa) | azul | `#6F8FBF` / `#A9B8C9` |
| **Magia / arcano** | violeta | `#B05CE6` |
| **Gelo** | ciano | `#8FD8F2` |
| **Água** | azul profundo | `#2F7FB8` |
| **Graxa** | oliva escuro | `#3A3320` |
| **Cura / natureza** | verde | `#6FD08C` |
| **UI — fundo** | couro escuro | `#14110D` |
| **UI — pergaminho** | creme | `#D9C7A0` |
| **UI — tinta** | marrom quase preto | `#2B2318` |
| **UI — destaque** | ouro | `#E0A84A` |

Regra de proporção na cena: **~80% tons terrosos/dessaturados, ~15% luz quente/fria,
~5% cor saturada de gameplay** (fogo, magia, superfícies, UI).

## 3. Limites legais (obrigatório)

- Usar **somente SRD 5.1 (CC-BY 4.0)** para nomes, fichas e criaturas, com atribuição
  no jogo e em [asset-credits.md](asset-credits.md).
- **Proibido** usar nomes, logos, arte, modelos, música ou texto de Baldur's Gate 3,
  D&D ou Wizards of the Coast (ex.: beholder, mind flayer, Forgotten Realms, Faerûn).
- **Proibido** extrair/rip de assets de qualquer jogo.
- Referências visuais do BG3 servem só para **estudar luz, composição e materiais** —
  nunca para copiar design de personagem, cenário ou ícone.
- Todo asset externo entra com **licença registrada** (CC0, CC-BY, Fab/Fab Standard,
  etc.) em [asset-credits.md](asset-credits.md). Na dúvida, não usar.

## 4. Escala, grid e convenções técnicas

| Grandeza | Valor |
| --- | --- |
| Escala world | **1 m = 100 uu** |
| Tile do grid | **1,5 m = 150 uu** (quadrado) |
| Alturas da arena | nível 0 = 0 uu · nível 1 = 150 uu · nível 2 = 900 uu |
| Alturas visuais da cidade (ARENA-02) | casas térreas 260–290 uu (sobrados ocasionais 530–560 uu) · cama 55 uu · mesa 78 uu · cadeira 88 uu · mureta 90 uu · muralha 380 uu · torres 640 uu (cantos 720 uu) · árvores 600–760 uu · torre de menagem 900 uu (nível 2 da regra). Só apresentação — as regras de altura continuam em dm (GRID-07/08/12) |
| Altura dos personagens | Guerreiro ~185 cm · Ranger ~175 cm · Lobo ~85 cm (cernelha) · Goblin ~110 cm · Hobgoblin ~180 cm · Bugbear ~220 cm |
| Pivô | base central no chão (Z = 0) de todo prop/personagem |
| Frente | personagens olham para **+X** no Unreal (exportar do Blender com `-Y Forward`, `Z Up`) |
| Transformações | aplicar escala/rotação no Blender antes de exportar; escala 1,1,1 no Unreal |
| Iluminação | **não** assar luz em textura/malha; tudo dinâmico (Lumen) |
| Colisão | cápsula simples em personagens; caixa/convexa em props; nunca colisão por triângulo em kit |

### 4.1 Material PBR

Um único modelo de material por família, texturas empacotadas:

| Canal | Textura | Observação |
| --- | --- | --- |
| Base Color | `_D` (sRGB) | albedo sem luz assada |
| Normal | `_N` (linear, DirectX) | detalhe fino vem daqui |
| ORM | `_ORM` (linear) | **R** = AO, **G** = Roughness, **B** = Metallic |

- Resolução: **1K** props pequenos · **2K** kit de ambiente e personagens · **4K** só heróis de cenário (M1+).
- Trim sheets e atlas de kit: 2K, reaproveitados entre peças.
- Roughness: pedra 0,75–0,95 · madeira 0,6–0,85 · couro 0,5–0,75 · metal 0,2–0,5 (aço) / 0,5–0,7 (ferro velho).
- Evitar metais 100% metálicos sem variação: sujeira e desgaste quebram o brilho.

### 4.2 Orçamento de geometria (M0)

| Categoria | Tris (alvo) | LODs |
| --- | --- | --- |
| Personagem/inimigo | 15k–35k | 2 (LOD1 ~50%) |
| Kit de arena (parede, piso, escada) | 300–2k | 1–2 |
| Props grandes (pilar, braseiro, árvore) | 1k–6k | 2 |
| Props pequenos (caixote, vaso, tocha) | 200–1,5k | 1 |
| Nanite | **só** heróis de cenário (M1+); não usar em kit repetido | — |

### 4.3 Nomenclatura

| Prefixo | Tipo | Exemplo |
| --- | --- | --- |
| `SM_` | Static Mesh | `SM_Arena_Wall_01` |
| `SK_` | Skeletal Mesh | `SK_Goblin` |
| `SKEL_` | Skeleton | `SKEL_Humanoid_M` |
| `A_` | Anim Sequence | `A_Goblin_Attack_01` |
| `ABP_` | Animation Blueprint | `ABP_Goblin` |
| `BP_` | Blueprint | `BP_Brazier` |
| `M_` / `MI_` | Material / Material Instance | `M_Stone` / `MI_Stone_Wet` |
| `T_` | Texture | `T_Stone_Trim_D` |
| `NS_` | Niagara System | `NS_Fire_Brazier` |
| `WBP_` | Widget Blueprint | `WBP_Hotbar` |
| `S_` / `SC_` | Sound Wave / Sound Cue | `S_Hit_Sword_01` |

Padrão: `<Prefixo>_<Categoria>_<Nome>_<NN>` (sem espaços, sem acento, PascalCase).
Pastas dentro de `Content/Baldubox/`: `Characters/<Nome>/`, `Environment/Arena/`,
`Props/<Família>/`, `VFX/`, `UI/`, `Audio/`, `Animation/`, `Materials/`, `Maps/`.

## 5. Elenco do M0 — direção visual

Base comum: proporção realista estilizada, materiais gastos, silhueta única.
Personagens são o **único investimento real**; usar um corpo-base por raça com
armadura modular (peças separadas: ombreira, peitoral, manopla, bota, capa, elmo).

| Unidade | Ficha (m0-spec) | Direção visual | Silhueta-chave |
| --- | --- | --- | --- |
| **Guerreiro** | Cota de malha, escudo, espada longa, FOR 16 | Veterano humano, cota de malha + tabardo gasto, escudo de madeira com reforço de ferro, espada longa larga. Cores: aço + terra + um pano de cor de facção. | Massa nos ombros + escudo redondo grande |
| **Ranger** | Couro batido, arco longo, espada curta, DES 16 | Humano/mestiço ágil, capa curta esfarrapada, aljava, arco longo de teixo, couro com presilhas. Verde-oliva + couro. | Capa + arco alto nas costas |
| **Lobo** | Pet do Ranger, Médio, 60 kg | Lobo cinza-amarronzado, pelo em tufos, focinho claro, olhos âmbar. Sem coleira "fofa": coleira de couro rústica. | Linha baixa e alongada, orelhas pontudas |
| **Goblin** | Pequeno, couro + escudo, cimitarra + arco curto | Pele verde-oliva, orelhas grandes, magro, couro remendado, cimitarra serrilhada, escudo improvisado. | Baixo, cabeçudo, orelhas |
| **Hobgoblin** | Médio, cota de malha + escudo, espada longa + arco longo | Pele tijolo/avermelhada, militar e disciplinado, cota de malha escura, escudo retangular, elmo simples. | Postura reta, escudo retangular |
| **Bugbear** | Chefe, couro + escudo, maça estrela + azagaia | Peludo, ombros enormes, braços longos, couro com tachas, maça estrela tosca, azagaia no cinto. | Massa e braços compridos |

Cuidado: **não** copiar o design exato de goblin/bugbear do BG3 — partir do SRD
(goblinoides clássicos) e das nossas escolhas acima.

### 5.1 Animações mínimas (M0)

Usar o manequim UE5 + Mixamo/retarget (IK) e economizar:

- **Comum:** `Idle`, `Walk`, `Run`, `Attack`, `HitReact`, `Downed`, `Death`, `Cast`.
- **Específicas M0:** `Dash` (Correr), `Jump` (Pular), `Push` (Empurrar), `Throw` (Arremessar),
  `Help` (Ajudar), `Dip`, `SecondWind`, `HunterMark`, `EnsnaringStrike`, `Riposte`,
  `WolfBite`, `Howl`/`Sit`, `BowShot`.

## 6. Kit da arena do M0

A arena é 24×16 tiles (36 m × 24 m) com: piso nível 0, plataforma nível 1 (1,5 m),
plataforma nível 2 (9 m), escadas/rampas, riacho de 2 tiles, ponte, braseiros, graxa,
gelo, muretas, pilares e muro (ver `m0-spec.md §7`).

Construir como **kit modular de 150 uu + trim sheet**, não como peças únicas:

| Peça | Função | Leitura tática |
| --- | --- | --- |
| Piso pedra 1×1 (variações c/ rachaduras, musgo) | base | tom neutro |
| Piso terra 1×1 | base | mais escuro/quente que pedra |
| Piso madeira (ponte) | passagem | quente, tábuas visíveis |
| Piso pedra da plataforma nível 1 | elevação +1,5 m | borda com face vertical rebaixada |
| Piso/rocha da plataforma nível 2 | elevação +9 m | penhasco alto, face vertical íngreme |
| Módulo de escada/rampa 1 tile de largura | transição de nível | degraus claros |
| Mureta baixa (`=`) | meia cobertura | altura ~90 cm, pedra |
| Pilar (`P`) | 3/4 cobertura | coluna ~2,5 m, base e capitel |
| Muro (`#`) | cobertura total + LoS | pedra ~2,8 m, ameias simples; usar nas bordas |
| Piso de madeira (`w`) / porta (`d`) | interior de casa | tábuas quentes ~1,5 m/tile; porta como vão de parede |
| Cama (`b`, 2×1) / mesa (`t`, 2×1) / cadeira (`c`, 1 tile) | mobília (meia cobertura) | volumes simples: colchão 55 cm, tampo de mesa 78 cm, encosto de cadeira 88 cm |
| Braseiro (`*`) | fogo/fonte de Dip | tigela de ferro + carvão + chama (NS) |
| Água (`~`) | superfície | shader/plano animado raso, água escura |
| Gelo (`i`) | superfície | placas translúcidas azul-claro |
| Graxa (`o`) | superfície | poça oleosa oliva, brilho alto |
| Props de cena | ambientação | caixotes, barris, sacos, tochas de parede, estandarte, raízes, pedras, árvore seca |

Regras:

- **Texturas procedurais (já geradas)**: `Tools/Textures/gen_textures.py` produz os conjuntos PBR tileáveis (`_D`, `_N` DirectX, `_ORM`) em `SourceArt/Textures/City/` (rua, praça, muralha, torre, telhado, floresta, madeira, água, gelo, graxa, brasas) e as bases de personagem em `SourceArt/Textures/Characters/` (pele, linho, couro, cota de malha). `Tools/Textures/render_city_map.py` renderiza o mapa da cidade (ARENA-02) texturizado em `SourceArt/Reference/city_map_textured.png`; ver `Tools/Textures/README.md`.
- **Superfícies de gameplay** (`*`, `~`, `i`, `o`) precisam ser reconhecíveis de cima, na câmera isométrica, e distintas entre si inclusive em daltonismo (forma + valor, não só cor).
- **Coberturas** (`=`, `b`, `t`, `c`, `P`, `#`) têm alturas diferentes: meia (mureta ~90 cm, mobília 55–88 cm), 3/4 (pilar) e total (muro) — silhueta consistente.
- **Cidade (ARENA-02, 80×80)**: skyline terroso e terréo, mais próximo de Project Zomboid — quarteirões de casas baixas (2,6–2,9 m) com sobrados ocasionais (5,3–5,6 m), muralha (3,8 m) acima das casas térreas, torres (6,4–7,2 m) e árvores (6,0–7,6 m) como marcos, e a torre de menagem (9,0 m) como único ponto realmente alto. As alturas visuais são calculadas em `BalduboxGridMapActor.cpp` (componentes 4-conexos de `#` fora do anel da muralha) e não alteram as regras de grid. As 26 casas são habitáveis na escala do tile (1,5 m): piso de madeira, cama e mesa de 2 tiles, cadeira de 1 tile e espaço livre para uma criatura circular.
- Nada de detalhe excessivo no chão: a câmera vê de longe e o overlay de grid fica por cima.

## 7. Câmera, iluminação e atmosfera

| Modo | Câmera | Luz |
| --- | --- | --- |
| Exploração | 3ª pessoa próxima | luz do dia/névoa, luz de contorno do sol |
| Combate | isométrica com rotação e zoom livre (à la BG3) | **Lumen**; key light fria (luar/tempestade), poças quentes de tocha/braseiro, rim light nas unidades selecionadas |

- Hora do dia sugerida para o M0: **crepúsculo/noite enluarada** — justifica o contraste quente/frio e faz fogo e magia brilharem.
- Seleção de unidade: rim light dourado/anel no chão, nunca só o cursor.
- Overlays de grid: movimento (azul-claro), alcance (dourado), LoS/caminho (branco), cobertura (escudo), superfícies com contorno sutil.

## 8. VFX (Niagara) e UI

### 8.1 VFX do M0

- Ambientes: chama do braseiro (loop + fumaça), água corrente/reflexo, gelo (brilho + névoa baixa), graxa (bolhas lentas), vapour quando fogo+água se encontram.
- Ações: golpe corpo a corpo (corte + faísca), flecha (rastro), Empurrar (onda de poeira), Pular (poeira na saída/chegada), Arremessar (rastro), queda (poeira + tremor curto), Dip (brasa na arma), Second Wind (pulso verde/dourado), Marca do Caçador (marca arcana violeta), Golpe Enredante (vinhas verdes), Riposte (flash de aço), Queimando (partículas no corpo), Caído/Downed (indicador no chão).
- Estilo: legível > realista; curta duração (0,2–0,6 s para impactos); não cobrir o grid.

### 8.2 UI

- Estilo: **pergaminho + couro + ouro velho** (paleta §2.1), cantos gastos, ícones pintados em silhueta simples com fundo escuro e contorno quente.
- Ícones: PNG 256×256 com transparência, mesmo enquadramento e mesma luz (topo-esquerda).
- Itens: ícones de ações (Atacar, Correr, Desengatar, Ajudar, Arremessar, Pular, Empurrar, Dip, Second Wind, Action Surge, Marca do Caçador, Tiro Certeiro, Golpe Enredante, Riposte), condições (Caído, Downed, Queimando, Enredado, etc. — só as do M0), retratos dos 6 personagens, dados (d20, d8, d6, d4), moldura de hotbar, slots de ação/bônus/reação, marcadores de grid.
- Tipografia: uma serifada legível para títulos (medieval sem excesso) + uma sans limpa para números/tooltips.

### 8.3 Áudio

- Impactos: espada em carne/escudo, flecha, mordida, maça.
- Movimento: passos em pedra, terra, madeira (ponte), água; salto; queda.
- UI: clique, hover, rolagem de dado (por tipo), sucesso/falha, turno.
- Ambiente: vento noturno, crepitar de fogo, riacho, grilos/Coruja distante, música tensa de combate (loop curto, violino/tambor).
- Fontes CC0 (Kenney, Freesound com licença conferida); registrar tudo em `asset-credits.md`.

## 9. Estrutura de pastas

```
Content/Baldubox/
  Characters/<Nome>/     SK_, ABP_, materiais e texturas do personagem
  Environment/Arena/     kit modular da arena (SM_)
  Props/                 props reutilizáveis por família
  VFX/                   NS_ e materiais de efeito
  UI/                    WBP_, texturas de ícones/retratos
  Audio/                 S_ / SC_
  Animation/             A_ compartilhadas (retarget)
  Materials/             M_ / MI_ mestres
  Maps/                  L_Arena_M0 etc.
Content/Developers/<SeuNome>/   rascunhos e testes (não entra em build)
SourceArt/               arquivos-fonte (Blender, PSD, texturas, export FBX, áudio bruto)
  Blender/ Textures/ PSD/ Exports/ Audio/ Reference/
```

- `SourceArt/` é versionado via Git LFS (`.gitattributes` cobre `.blend`, `.psd`, `.fbx`, `.png`, `.wav` etc.).
- Nunca colocar fonte dentro de `Content/` (o Unreal importa tudo que está lá).
- `Content/Developers/IgorMarinho/` continua para experimentos; o que for aprovado é promovido para `Content/Baldubox/`.

## 10. Checklist de assets do M0

### Fase A — Greybox da arena (primeiro!)
- [ ] `L_Arena_M0`: grid 24×16 montado com cubos/planos nas alturas 0 / 150 / 900 uu
- [ ] Materiais planos por tipo: piso, plataforma, água, gelo, graxa, fogo, mureta, pilar, muro
- [ ] Câmera isométrica com rotação/zoom + luz noturna fria + 2 braseiros quentes
- [ ] Overlays de grid: movimento, alcance, LoS, cobertura

### Fase B — Unidades e animação
- [ ] 6 blockouts (Guerreiro, Ranger, Lobo, Goblin, Hobgoblin, Bugbear) com escala correta
- [ ] Set de animações comuns + específicas do M0 (§5.1) via Mixamo/retarget
- [ ] Anel de seleção, hover e indicador de turno

### Fase C — Kit pass 1 + feedback
- [ ] Kit modular: piso pedra/terra, plataformas níveis 1 e 2, escada, ponte, mureta, pilar, muro
- [ ] Braseiro + Niagara de fogo; shaders de água, gelo e graxa
- [ ] Props de cena: caixotes, barris, tochas, estandarte, pedras, árvore seca
- [ ] VFX de ações e condições (§8.1) — placeholders aceitáveis
- [ ] Ícones de UI, retratos, dados, moldura de hotbar (§8.2)
- [ ] SFX essenciais (§8.3)

### Fase D — Polimento (antes do M1)
- [ ] Pass de materiais/texturas PBR nos personagens (um corpo-base por raça, armadura modular)
- [ ] Retratos e ícones finalizados
- [ ] Substituir animações placeholder por animações com peso
- [ ] Revisão de leitura na câmera de combate (teste com daltonismo/sem cor)

## 11. Fluxo de trabalho

1. **Referência** (pasta `SourceArt/Reference/`): juntar imagens de luz, material e silhueta; nunca arte de jogo protegido.
2. **Blockout** no Unreal (Modeling Mode) para validar escala e leitura na câmera real.
3. **Modelagem/UV** no Blender (kit modular, trim sheets), exportar FBX em `SourceArt/Exports/`.
4. **Texturização** (PBR: `_D`, `_N`, `_ORM`), salvar fontes em `SourceArt/Textures/` ou `PSD/`.
5. **Import** em `Content/Baldubox/...` com nomenclatura e pastas da §4.3 / §9.
6. **Registrar licença** em `asset-credits.md` se o asset não foi feito internamente.
7. **Commit** com LFS (`git lfs status` antes de commitar).

## 12. Referências internas

- [Plano do projeto](../plano-rpg-sandbox-mmo.md) §9 — direção de arte original.
- [m0-spec.md](m0-spec.md) §7 (arena), §8 (personagens), §9 (inimigos) — o que existe no M0.
- [asset-credits.md](asset-credits.md) — registro de licenças.
