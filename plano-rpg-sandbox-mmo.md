# Projeto: RPG tático sandbox em mundo aberto (MMO)

**Versão:** 1.4 — plano generalista especificado + diretrizes do evento principal (guerra de castelos), do sandbox, de ações fora/dentro de combate, de mundo vivo (NPCs, tempo, missões), de acessibilidade e lições do Fractured Online (`docs/licoes-fractured-online.md`)
**Gênero:** RPG tático por turnos, mundo aberto persistente, multiplayer
**Referências:** Baldur's Gate 3 (combate, câmera, UI), Dofus/Wakfu (turnos em MMO), Ultima Online / Eve Online (sandbox e economia), Neverwinter Nights (regras persistentes), Lineage 2 / Guild Wars 2 WvW (guerra de castelos), Albion Online / New World (construção, extração, caça), Fractured Online (lições do que evitar)
**Base de regras:** D&D 5e SRD 5.1 (CC-BY 4.0)
**Motor:** Unreal Engine 5.4+

> Nota legal: o SRD 5.1 é licenciado em CC-BY 4.0 e pode ser usado com atribuição.
> Marcas "Dungeons & Dragons", "Baldur's Gate" e conteúdo fora do SRD **não** podem ser usados.

---

## 1. Visão

Um mundo medieval persistente onde o combate é tático e por turnos, o mundo é simulado
(economia, crime, território) e cada jogador controla **um único personagem**.

**Frase de posicionamento:**
> "Baldur's Gate 3 encontra Ultima Online: combate tático de verdade dentro de um
> mundo que continua vivo quando você desloga."

### Conclusão prática (lições do Fractured Online)

> **O Baldubox é parecido com o Fractured no sandbox, mas diferente no que mais importa:**
> **PvP consentido, classes claras, combate tático e um evento central que dá sentido ao mundo.**
>
> O maior aprendizado é não repetir a dispersão: **escopo pequeno, PvE forte como porta de
> entrada, PvP de fronteira bem delimitado, operação estável e comunicação pública desde o
> início.**

Anti-padrões, evidências e checklist por marco: [`docs/licoes-fractured-online.md`](docs/licoes-fractured-online.md).

### Pilares

1. **Tática real** — posicionamento, altura, cobertura, superfícies, reações.
2. **Mundo que responde** — economia, crime, reputação, território, clima.
3. **Um personagem** — profundidade vertical em vez de gerenciar party.
4. **Regras auditáveis** — toda rolagem resolvida no servidor, determinística e logada.
5. **Sessões curtas e longas** — 20 minutos rende algo; 4 horas rende mais.
6. **Sobrevivência imersiva** — systems inspirados em Project Zomboid: moodlets, animações focadas, mecânicas de sobrevivência que adicionam camadas de imersão ao mundo aberto persistente.
7. **Guerra de castelos como clímax** — o evento principal é a disputa PvP por ~7 castelos muito grandes entre guildas; dominar todos encerra o ciclo e reseta o mundo.
8. **Sandbox que alimenta a guerra** — construção de jogadores, extração de recursos e caça (inspirados em Albion Online / New World) produzem os meios para sustentar guildas, cercos e território; jogadores também podem erguer castelos e cidades.
9. **Mundo habitado e acessível** — NPCs com rotinas complexas e administração que passa para os jogadores quando o castelo é dominado; missões ligadas a acontecimentos reais (sem time-gate) e grind baixo, pois o jogo é feito para ser jogado por pouquíssimas pessoas.

### Anti-pilares

- Sem party de 4 controlada.
- Sem servidores ou campanhas hospedadas por jogadores.
- Sem PvP aberto em todo o mundo; PvP apenas em zones designadas (frentes/frontiers).
- Sem combate em tempo real.
- Sem "action combat" ou esquiva manual.
- Mundo não é instanciado globalmente; o mundo é aberto e contínuo, com instâncias limitadas a 40 jogadores para batalhas/PvP.
- Sobrevivência não é o foco principal do combate tático por turnos; systems de sobrevivência (fome, sede, sono) são opcionais e não interferem no core de combate BG3.
- Sem quests **time-gated** (esperar timer/dia para concluir) e sem grind inflado: toda missão depende de ações reais no mundo e o esforço é acessível para grupos pequenos.
- Sem NPCs estáticos sem rotina; sem NPC administrando castelo que já pertence a uma guilda (a administração é dos jogadores).

---

## 2. Decisões travadas

| Item | Decisão |
|---|---|
| Modelo de combate | Combate tático por turnos na grade, visível no mapa aberto; grid de 1,5 m; regras seguindo BG3 (shove/jump consomem ação bônus, altura/dano,etc.) |
| Personagens por jogador | 1 (+ pet/familiar em classes específicas) |
| Segunda unidade em combate | Apenas Ranger (pet) e Mago (familiar/invocação) |
| Escalonamento de encontros | Dinâmico, por orçamento de XP, congelado na abertura; tetes de 40 jogadores por instância |
| PvP | Em zones designadas (frentes/frontiers), flag opcional; não é PvP global aberto; castelos ficam em zonas de PvP designadas |
| Uso de ações | Qualquer ação a qualquer momento fora de combate (bloqueio de 5 s por uso); em combate, apenas no próprio turno e limitado à economia de ações |
| Mundo | Mundo aberto contínuo, sem carregamento entre zones (estilo WoW); instâncias limitadas a 40 jogadores para batalhas/PvP; zones de PvP designadas (como frontiers de Albion) |
| Evento principal | Guerra de castelos PvP por guildas (inspirada em Lineage 2 e Guild Wars 2 WvW) |
| Castelos | Cerca de **7** castelos **muito grandes**, espalhados pelas zonas de fronteira; cada um pode ser capturado por uma guilda |
| Vitória e reset | Quando **uma única guilda domina todos os castelos**, o mundo reseta e inicia-se um novo ciclo/temporada |
| Sandbox | Construção de jogadores, extração de recursos, caça e craft (inspirados em Albion Online / New World) como base econômica da guerra |
| Construção de castelos/cidades | Jogadores e guildas também podem construir seus próprios castelos e cidades; por isso o mapa precisa ser **muito grande** |
| NPCs | Presentes no mundo com **rotinas complexas** (trabalho, descanso, deslocamento, comércio); vendedores e serviços funcionam por NPCs |
| Administração de castelo | Castelo neutro/sem dono é administrado por NPCs; quando **dominado por uma guilda**, a administração passa aos **jogadores** |
| Tempo do jogo | **1 hora de jogo = 20 minutos reais** (1 dia de jogo = 8 h reais; relógio do jogo 3× mais rápido que o real; ciclo dia/noite e rotinas de NPC) |
| Missões | **Sem time-gate**; toda quest está ligada a acontecimentos reais do mundo (ex.: ajudar a construir uma casa juntando e entregando os materiais de fato) |
| Acessibilidade / grind | Grind **baixo** e construção sem longas esperas (referência: menos grind que Albion); jogo pensado para pouquíssimos jogadores, tudo acessível |
| Escalonamento de instâncias | Dungeons, missões grandes e bosses escalam de acordo com o **número de jogadores executando a instância** |
| Cenário | Fantasia medieval clássica, mundo persistente |
| Atos e Progressão | Mundo dividido em instâncias por atos; atos equivalentes ao nível do jogador; avanço de ato por escolha do jogador |
| Direção de arte | Semi-realista no formato de BG3 |
| Motor | Unreal Engine 5 |
| Stack | Gratuita para desenvolvimento |

---

## 3. Combate

### 3.1 Fundamentos

| Item | Regra |
|---|---|
| Grid | Quadrados de 1,5 m, 8 direções; combate ocorre no mapa aberto, visível a todos |
| Iniciativa | d20 + mod. DES; desempate por DES |
| Tempo relativo de turno | **1 turno = 5 s** (referência para o bloqueio fora de combate e para narrativa/durações; não é o relógio do mundo — §6.6) |
| Ações fora/dentro de combate | Como em BG3: **fora de combate** o jogador pode usar qualquer ação a qualquer momento; **em combate** o uso fica limitado ao próprio turno e à economia de ações (ação, bônus, reação, movimento) |
| Bloqueio fora de combate | Ao usar uma ação fora de combate, o personagem espera **5 s reais** (tempo relativo de 1 turno) antes de usar a próxima ação |
| Timer real do turno | Solo **60 s**; 2–3 jogadores **40 s**; 4–6 **30 s**; 7–10 **20 s**; 11–20 **15 s**; 21–40 **10 s**; botão "Pronto" |
| Timeout | 1º turno perdido encerra sem agir; 2º consecutivo idem e zera contador; **sem Esquivar** (BG3) |
| Ações | 1 ação, 1 ação bônus, 1 reação, movimento |
| Reação | Janela de 5 s com prompt; auto-resposta configurável |
| Teto de unidades por instância | 40 jogadores (batalhas/PvP em instâncias limitadas) |
| Sugestão de jogada | 1–3 jogadas recomendadas por classe/subclasse, determinísticas, baseadas em ações legais; nunca executam sozinhas |
| Explicabilidade | Todo gasto/perda de recurso (ação, bônus, reação, movimento, espaços, cargas) gera registro auditável e tooltip "por que não posso usar isso?" |
| Alcance de combate | Visível no mapa aberto; alcance de habilidades segue regras BG3 |

### 3.2 Sistema de combate em mundo aberto

```
estado → detecção de hostilidade → início do combate no mapa → rodadas → resolução → cooldown
```

- **Detecção de hostilidade**: quando jogadores entram em alcance de inimigos/monstros, o combate é iniciado no mapa aberto; todos os jogadores na área vizível podem participar (até o limite de 40 por instância).
- **Rodadas**: ordem de iniciativa compartilhada; ações visíveis a todos na área.
- **Resolução**: XP, loot por contribuição, condições persistentes.
- **Cooldown**: tempo antes de novo combate ocorrer na mesma área (evita farm em cascata).

### 3.3 Entrada e saída

- Entrada: quando hostilidade é detectada dentro de 30 m + linha de visão.
- Entrar em combate aberto: permitido para qualquer jogador na área; recompensa reduzida para assistência (como está atualizado).
- Sair: teste de fuga contestado (Atletismo vs. Percepção) ou ataque de oportunidade.
- PvP: exige flag de PvP ativa e estar em zona autorizada (zone designada/fronteira).
- **Ações fora de combate:** qualquer ação/habilidade pode ser usada a qualquer momento, sem iniciativa;
  cada uso aplica um bloqueio de **5 s** (tempo relativo de 1 turno) antes da próxima ação. O bloqueio
  não concede ações extras em combate: se um combate abrir durante a espera, valem o turno normal e a
  economia de ações (ação/ação bônus/reação/movimento).

### 3.4 Reforços em vez de escalonamento retroativo

> **Regra dura:** inimigos já em campo nunca recebem buff silencioso.

Jogadores que entram depois geram **reforços anunciados**:
"O som do combate atrai mais goblins" → nova onda entra na rodada seguinte.

### 3.5 Superfícies, altura e cobertura (v1)

- Superfícies: fogo, água (e **água eletrificada**: 1d4 de raio/turno ao ser atingida por magia de raio), gelo, graxa, veneno (toxinas de 1d4 a 1d10/turno) e combos entre elas (frio sobre água → gelo, fogo sobre água → vapor, fogo sobre gelo → água, fogo sobre graxa → fogo). Detalhes em `docs/m0-spec.md` §6.1–§6.2 (GRID-11/GRID-14, D-23).
- Altura: +2 de dano por 3 m de queda; desvantagem em ataque à distância morro acima.
- Cobertura: meia cobertura (+2 CA), três quartos (+5 CA), total (não pode ser alvo direto).

### 3.6 Morte e consequências

| Situação | Regra |
|---|---|
| 0 HP | Caído, 3 death saves |
| Solo | 1 estabilização automática por descanso longo |
| Morte | Condição "Ferido" persistente (10 min de tempo real) |
| Ressurreição | Templo da cidade, custo em ouro crescente |
| Fuga | Recall para o último santuário, com custo e perda de loot do combate |

### 3.7 Auto-resolve

Combate com diferença de CR muito acima do grupo é resolvido automaticamente,
com **log completo de dados** exibido. Preserva o sabor sem desperdiçar 15 minutos.

### 3.8 Escalonamento dinâmico — algoritmo

```
orçamento(k) = base_solo × k^0.9        (k = jogadores na abertura, m máximo 40)
```

- `base_solo`: orçamento de XP do SRD para 1 personagem no nível do encontro.
- Alavancas, em ordem de preferência:
  1. Número de unidades.
  2. Lacaios de 1 HP (ameaça sem inflar a contagem de turnos).
  3. Template veterano (+HP, +dano, +1 ação).
  4. Multiplicador de HP (último recurso).
- **Nunca escalar** CA e DC.
- Teto: **40 unidades** por instância (antes era 24 unidades / 6 jogadores).

| Jogadores | Composição típica |
|---|---|
| 1 | 2–3 inimigos de CR baixo, ou 1 chefe + 1 lacaio |
| 2 | 4–5 inimigos |
| 4 | 8–10 + 1 elite |
| 6 | Até 40 jogadores em instância combinada; formação de até 6 grupos de 6+ |

### 3.9 Escalonamento de instâncias — dungeons, missões grandes e bosses

> **Regra dura:** dungeons, missões grandes e bosses escalam de acordo com o **número de
> jogadores executando a instância**, nunca com o nível do personagem.

- O número de jogadores (`k`) é congelado na abertura da instância, como no orçamento de
  encontros (§3.8); quem entra depois gera reforços/ondas anunciadas, não buff silencioso.
- **Solo é viável** e grupos pequenos são o caso normal (jogo feito para poucas pessoas):
  escalonar por quantidade de inimigos/ondas, elites e padrões do chefe — **nunca** escalar
  CA e DC; multiplicador de HP só como último recurso.
- Bosses têm mecânicas/fases que respondem ao tamanho do grupo (ex.: mais invocações ou
  áreas adicionais), não apenas mais HP.
- Loot e recompensas escalam por contribuição e número de participantes; a instância
  continua limitada a **40 jogadores**.
- Tabelas/fórmulas específicas por dungeon, missão grande e boss a fechar antes do M4.

---

## 4. Classes

### 4.1 Princípio de compensação

> **Não dar ação extra de graça.** Usar a economia de ações que o 5e já projetou.

O erro clássico de MMO é cortar Action Surge, Cunning Action e Spiritual Weapon
"para balancear". Isso destrói justamente o que faz essas classes funcionarem sozinhas.

| Classe | Segunda unidade | Compensação |
|---|---|---|
| Guerreiro | — | Action Surge, Second Wind, Extra Attack, Indomitable |
| Ranger | **Pet** | Companheiro com iniciativa própria |
| Mago | **Familiar** | Familiar combat-viável + controle de superfície |
| Clérigo | Arma espiritual | Channel Divinity + sustentação |
| Ladino *(stretch)* | — | Cunning Action, Sneak Attack, Uncanny Dodge, armadilhas |
| Monge *(stretch)* | — | Ki convertido em ações |

### 4.2 Guerreiro

**Fantasia:** o personagem que nunca fica sem resposta.

| Nível | Habilidade | Custo | Efeito |
|---|---|---|---|
| 1 | Second Wind | bônus | Cura 1d10 + nível, 1/descanso curto |
| 1 | Estilo de Luta | passivo | +2 dano com uma arma / +1 CA com escudo |
| 2 | Action Surge | livre | Ação adicional, 1/descanso curto |
| 3 | Manobra: Empurrar | ação | Teste contestado; empurra 1,5 m |
| 3 | Manobra: Derrubar | ação | Alvo fica caído |
| 3 | Riposte | reação | Contra-ataque ao errar contra você |
| 5 | Ataque Extra | passivo | Duas ações de ataque por turno |

**Solo:** excelente. **Grupo:** âncora de linha de frente.

### 4.3 Ranger

**Fantasia:** caçador e seu companheiro.

**Companheiro (Lobo):**
- Iniciativa própria.
- HP = 5 + nível × 5; CA = 13 + proficiência.
- Comandos via ação bônus: Atacar / Ajudar / Recuar.
- Sem comando explícito, usa IA defensiva.

| Nível | Habilidade | Custo | Efeito |
|---|---|---|---|
| 1 | Marca do Caçador | bônus, concentração | +1d6 por acerto no alvo marcado |
| 1 | Tiro Certeiro | ação | +proficiência no ataque, sem bônus de dano |
| 2 | Golpe Enredante | bônus | Alvo preso em teste de FOR |
| 3 | Matador de Colosso | passivo | +1d8 contra alvo ferido |
| 5 | Ataque Extra | passivo | Dois ataques por turno |

**Solo:** muito bom (pet cobre economia de ações). **Grupo:** dano sustentado e controle.

### 4.4 Mago

**Fantasia:** controle do campo de batalha.

**Familiar (Corvo):**
- Age com ação bônus do mago.
- Pode **Ajudar** (vantagem para um aliado) ou entregar magias de toque.
- 1 HP; morrer custa 10 min de conjuração para retornar.
- *Desvio consciente do 5e*: familiar pode atacar (dano baixo 1d4).

| Nível | Habilidade | Custo | Efeito |
|---|---|---|---|
| 1 | Raio de Fogo | ação | 1d10 fogo |
| 1 | Escudo | reação | +5 CA até o próximo turno |
| 1 | Graxa | ação, concentração | Superfície: queda e movimento reduzido |
| 2 | Passo Enevoado | bônus | Teleporte 9 m |
| 2 | Teia | ação, concentração | Área de terreno difícil e preso |
| 3 | Bola de Fogo | ação | 8d6 em área |
| 3 | Contrafeitiço | reação | Anula magia de nível ≤ 3 |

**Concentração** é o eixo da classe: só uma magia por vez. **Solo:** frágil, alto impacto.

### 4.5 Clérigo

**Fantasia:** o que mantém o grupo vivo e o campo sob controle.

| Nível | Habilidade | Custo | Efeito |
|---|---|---|---|
| 1 | Raio Guiador | ação | 4d6 radiante; próximo ataque tem vantagem |
| 1 | Bênção | ação, concentração | +1d4 em ataques e testes de 3 aliados |
| 1 | Palavra de Cura | bônus | Cura 1d4 + mod. SAB à distância |
| 2 | Arma Espiritual | bônus | **Segunda unidade**: ataca 1d8 + SAB por turno |
| 2 | Channel Divinity | ação | Preservar Vida ou Radiância |
| 3 | Guardiões Espirituais | ação, concentração | Aura de 1d8 radiante em área |

**Solo:** bom (a arma espiritual é a segunda unidade). **Grupo:** sustentação.

### 4.6 Ladino (stretch)

Cunning Action (bônus: Correr/Desengajar/Esconder), Sneak Attack (1d6/2 níveis),
Uncanny Dodge (reação), armadilhas e venenos preparados antes do combate.
Sem unidade extra — compensa com mobilidade e burst.

---

## 5. Regras base e adaptação do SRD

### 5.1 Mantido do 5e

Atributos e modificadores, proficiência, vantagem/desvantagem, economia de ação,
condições, concentração, sintonia, descanso, tipos de dano, testes de resistência.

### 5.2 Adaptado para MMO

| Regra | 5e | Adaptação |
|---|---|---|
| Descanso curto | 1 h | Consome **suprimentos**; 2 por dia |
| Descanso longo | 8 h | Só em acampamento/estalagem; cooldown de 12 h reais |
| Morte | Revive | "Ferido" + ressurreição paga |
| Ouro | Pouco usado | Economia redesenhada do zero |
| Nível | 1–20 | **1–12**, depois progressão horizontal |
| XP | Combate | Combate + descoberta + comércio + território |

### 5.3 Progressão

- Níveis 1–12 por XP.
- Pós-12: reputação, títulos, fortalezas, receitas raras, montarias, aparência.
- Respec com custo crescente.

### 5.4 Determinismo

- `RulesCore`: módulo C++ puro, sem dependência de UE.
- RNG no servidor, com seed e log auditável.
- Matemática inteira na resolução (evita divergência de ponto flutuante).
- Cliente nunca decide resultado — apenas anima.

---

## 6. Mundo

### 6.1 Estrutura

- **Mundo aberto contínuo**, sem carregamento between zones (estilo WoW); o mapa é um todo grande e conectado.
- **Mapa muito grande:** precisa comportar os ~7 castelos gigantes, zonas de fronteira, cidades e ainda espaço para **castelos e cidades construídos por jogadores** (§7.3).
- Instâncias limitadas a **até 40 jogadores** para batalhas, dungeons e PvP; o mundo em si é persistente e compartilhado.
- **World Partition** e **Data Layers** para estados de mundo (evento ativo, facção dominante, estação), aplicados ao mundo aberto.
- Zonas de **PvP designadas** (frentes/frontiers, como o modelo de Albion); fora dessas zones, PvP está desativado ou restrito.
- Os **~7 castelos** da guerra entre guildas ficam nessas zonas de fronteira (§6.4).
- Portões ou fronteiras virtuais entre regiões, mas sem telas de carregamento completas; transições suaves baseadas em distância/área.

### 6.2 Zona 1 — "Vale de Aldevar" (níveis 1–8)

| Local | Tipo | Função |
|---|---|---|
| Aldevar | Cidade | Hub social, leilão, templo, treino, moradia |
| Vila do Moinho | Vila | Primeiras quests, craft básico |
| Floresta de Urm | Wilderness | Coleta, emboscadas, pet raro |
| Mina Abandonada | Dungeon (instância, até 40 p.) | Loot, chefe, progressão 3–5 |
| Ruínas de Kald | Dungeon aberta | PvP opcional, evento de mundo (zone de PvP opcional) |
| Passo da Fronteira | Zona de fronteira | PvP por flag, guerra de facção; zone de PvP designada |

### 6.3 Eventos de mundo (substituem o DM)

Disparados pelo servidor, com aviso prévio:

- Invasão de monstros a uma vila.
- Praga que reduz colheita e sobe preço de poções.
- Bloom de recurso raro em área de fronteira.
- Cerco de facção com janela agendada.

### 6.4 Guerra de Castelos — evento principal

O objetivo de longo prazo do jogo é a **guerra de castelos PvP entre guildas**
(referências: Lineage 2 e Guild Wars 2 WvW). Todo o sandbox — economia, craft,
construção, extração, caça e caravanas — existe para sustentar essa disputa.

| Diretriz | Regra |
|---|---|
| Quantidade | **~7 castelos** (alvo: 7) espalhados pelas zonas de fronteira/PvP, cada um com geografia e recursos próprios |
| Escala | Castelos **muito grandes**: muralhas externas, portões, arcos internos/bairros, keep central, pontos de cerco e passagens; pensados para batalhas de grande porte, não para escaramuças |
| Propriedade | Cada castelo pertence a **uma guilda** por vez; castelos neutros no início do ciclo |
| Administração | Castelo neutro/sem dono é administrado por **NPCs** (serviços, vendedores, guarda); quando **dominado por uma guilda**, a administração passa aos **jogadores** da guilda |
| Captura | Cerco em janela agendada (como o resto das guerras); a guilda atacante toma o keep e assume o controle |
| Benefícios do castelo | Impostos/renda da região, acesso a recursos e instalações, ponto de respawn/buff da guilda e controle de rotas de caravana |
| PvP | Castelos ficam em zonas de PvP designadas: PvP liberado na área do castelo e no seu entorno de cerco |
| Vitória do ciclo | Quando **uma guilda captura todos os castelos**, ela vence o ciclo e o **mundo reseta** |
| Reset | Novo ciclo/temporada: todos os castelos voltam a ficar neutros, território e construções de fronteira são limpos, ranking/histórico da guilda vencedora é preservado |

**Regras de design do evento:**

- A conquista de um castelo exige suprimentos e estruturas de cerco produzidos pelo
  sandbox (extração, craft, construção e caravanas), não apenas presença em combate.
- Guildas podem construir defesas e bases de apoio no entorno do castelo; o atacante
  precisa quebrá-las para abrir caminho.
- **Jogadores também constroem castelos e cidades próprios** (além dos ~7 castelos do evento):
  construção livre em áreas de fronteira/território, com administração integral dos jogadores;
  o mapa é dimensionado para isso e para o reset limpar essas construções (§6.4, §7.3).
- A administração do castelo reflete quem controla: NPCs só cuidam do que é neutro; após a
  captura, os serviços/rendas são geridos pela guilda dona (e voltam a NPC no reset).
- O reset é consequência da vitória, não um wipe punitivo: o escopo exato do que reseta
  (personagens, progressão, itens) deve ser fechado antes do M4.
- **Pontos em aberto (fechar antes do M4):** número exato de castelos, duração do ciclo,
  regra de alianças entre guildas, escopo do reset e limite de jogadores por batalha de
  castelo (o teto atual de 40 por instância precisará ser revisto ou dividido em camadas
  para cercos de grande porte).

### 6.5 NPCs, rotinas e administração por jogadores

- **NPCs são a espinha do mundo vivo:** vendedores, artesãos, ferreiros, alquimistas,
  taverneiros, guardas, camponeses, mensageiros, etc. Serviços essenciais (venda, craft,
  banco, templo, leilão local) existem via NPCs.
- **Rotinas complexas:** cada NPC tem agenda diária (acordar, trabalhar, comer, descansar,
  dormir), se desloca de verdade pelo mapa (casa → trabalho → feira → templo) e reage a
  contexto (noite, chuva, cerco, praga, incêndio, castelo dominado, casa nova).
- **Persistência:** a rotina continua enquanto o jogador está offline; o servidor simula os
  NPCs e o estado de comércio/estoque. Longe do jogador, a simulação pode ser agregada/LOD;
  perto, a rotina é completa.
- **Administração por NPC:** cidades, vilas e castelos **neutros/sem dono** são administrados
  por NPCs (serviços, guarda, impostos locais básicos).
- **Administração por jogadores:** quando uma guilda domina um castelo, a administração passa
  aos jogadores da guilda; cidades e castelos construídos por jogadores são administrados por
  eles desde o início. No reset, o castelo volta a ser neutro e a NPC.
- NPCs não são móveis estáticos: se o mundo mudou (construção concluída, ponte destruída,
  castelo capturado), a rotina e os serviços respondem a essa mudança.

### 6.6 Tempo do jogo

- **1 hora de jogo = 20 minutos reais** (1 minuto de jogo = 20 s reais; o relógio do jogo corre
  3× mais rápido que o real; **1 dia de jogo = 8 horas reais**).
- O relógio do mundo é do servidor e compartilhado: todos os jogadores veem a mesma hora no
  mesmo mapa.
- O relógio controla ciclo dia/noite, agendas e rotinas de NPCs, abertura/fechamento de lojas,
  plantações, eventos de mundo e estações.
- **Não confundir:** tempo relativo de turno (1 turno = 5 s, §3.1) é uma referência de combate
  e de bloqueio fora de combate; o relógio do mundo (1 hora = 20 min reais) é o tempo do mundo.
- O relógio nunca é usado para **time-gate de quest** (§6.7).

### 6.8 Atos e Progressão (Novo)

- **Mundos/Instâncias Ilimitadas:** O jogo suporta instâncias de mundo separadas por atos, permitindo um sistema de mundos ilimitados.
- **Atos baseados em nível:** A progressão do jogador é dividida em atos, onde cada ato é equivalente ao nível do personagem.
- **Avanço de ato:** O jogador tem a liberdade de escolher quando avançar para o próximo ato, permitindo que ele controle seu próprio ritmo de progressão.

---

## 7. Sandbox

### 7.1 Economia

**Fontes:** extração/coleta, caça, craft, loot, recompensas de evento, comércio entre jogadores.
**Sumidouros:** imposto de moradia, reparo, ressurreição, respec, viagem, treino, leilão.

| Regra | Decisão |
|---|---|
| Leilão | **Local por zona** (não global) |
| Transporte | Caravana física, com risco de emboscada |
| Moeda | Ouro, prata, cobre |
| Inflação | Monitorada por telemetria; ajuste de sumidouros a cada temporada |

### 7.2 Craft

- Profissões: Ferraria, Alquimia, Curtume, Cozinha, Encantamento.
- Qualidade em 3 tiers (comum, refinado, magistral).
- Receitas raras vêm de dungeons e eventos, não de loja.

### 7.3 Construção de jogadores e moradia

Inspirado em Albion Online / New World: construir é um loop central do sandbox e a base
logística da guerra de castelos.

- **Construção livre de jogadores:** bases, oficinas, fortificações, estruturas de cerco,
  baús e acampamentos erguidos com recursos extraídos/craftados.
- **Castelos e cidades de jogadores:** jogadores/guildas podem erguer castelos e cidades
  próprios no mapa, com administração integral dos jogadores (serviços, impostos, permissões e
  defesa), aproveitando a construção modular. É o principal motivo de o mapa ser **muito grande**.
- **Construção ativa e curta:** juntar/entregar materiais e participar da obra; **sem timers
  longos de espera** (alvo: conclusão em minutos após os materiais, não horas/dias — §7.7).
- **Lotes:** na cidade (seguros) e na fronteira (atacáveis); na fronteira a construção pode
  ser destruída em cerco ou PvP de zona.
- Construção modular: oficina, baú, estábulo, cama (descanso longo), muralhas, torres,
  aríetes/estruturas de cerco.
- Imposto periódico; inadimplência libera o lote.
- Permissões: visitante, cofre, oficial, membro de guilda.
- Construções de fronteira são limpas no reset do mundo (§6.4).

### 7.4 Extração de recursos e caça

- **Extração:** madeira, pedra, minério, ervas, couro e componentes; nós espalhados pelo
  mundo aberto, mais ricos e disputados nas zonas de fronteira (risco x recompensa).
- **Caça:** animais e monstros por bioma; fornecem couro, carne, ossos e materiais raros.
  Caça maior pode exigir grupo; respawn/cooldown por área para evitar farm em cascata.
- Ferramentas e profissões definem o tier do que se extrai/caça; recursos refinados nas
  cidades alimentam craft, construção e cerco.
- Transporte em caravana física, com risco de emboscada; rotas de caravana fazem parte do
  controle territorial dos castelos.

### 7.5 Facções e território

- 3 facções + neutros; guildas são a unidade proprietária dos castelos (§6.4).
- Pontos de controle geram recurso; caravanas de suprimento podem ser interceptadas.
- **Guerra com janela agendada** (2 h, aviso de 24 h).
- Leis locais: impostos, PvP liberado ou não, preços.

### 7.6 Crime e reputação

| Elemento | Regra |
|---|---|
| Testemunhas | Roubo/morte vista por NPC ou jogador |
| Notoriedade | 0–5; guardas reagem por faixa |
| Prisão | Timer real ou fiança |
| Bens roubados | Marcados; precisam ser "lavados" |
| Reputação | Por facção e por cidade, separada da notoriedade |

### 7.7 Acessibilidade, baixo grind e tempo de construção

> **Diretriz:** o jogo é feito para ser jogado por **pouquíssimas pessoas**; tudo deve ser
> acessível a solo e a grupos pequenos, sem grind de MMO tradicional e sem esperas artificiais.

| Diretriz | Regra |
|---|---|
| Grind | **Baixo** — bem abaixo de Albion Online. Coleta, craft, loot e progressão calibrados para minutos/horas, não dias/semanas; evitar objetivos repetitivos ("mate 1.000 ursos") |
| Construção | Sem timers longos de obra: quem tem os materiais conclui a construção em **poucos minutos** participando ativamente; nada de esperar horas/dias |
| Quests | Zero time-gate (§6.7); progresso sempre por ação real no mundo |
| Escala de jogadores | Conteúdo de mundo, dungeons, bosses e missões grandes funcionam com 1–4 jogadores e escalam para grupos maiores (§3.9); nada exige exército de jogadores |
| Economia | Preços, impostos e recompensas pensados para população pequena; NPCs garantem serviços básicos e recursos alcançáveis |
| Propósito | Todo recurso/construção deve ter uso real no craft, na economia ou na guerra de castelos; sem grind decorativo |

---

## 8. UI / UX

### 8.1 HUD de combate

- Barra de ações com custo explícito: **ação / bônus / reação**.
- **Painel sempre visível fora do seu turno** (modo leitura): mostra o que o personagem pode fazer, custos, alcance e o que está indisponível **e por quê** (não é seu turno, sem recurso, sem alvo, fora de alcance, sem LoS, condição ativa, descanso).
- **Prévia de reações**: fora do turno, o painel lista os gatilhos que podem pedir sua reação (ex.: ataque de oportunidade, Riposte) e a janela correspondente.
- **Sugestões de jogada**: 1–3 recomendações por classe/subclasse, geradas apenas a partir de ações legais no estado atual; mostram alvo/área, custo, efeito esperado, chance estimada e ID da regra. São consultivas, determinísticas, não gastam RNG e **nunca executam sozinhas**; podem ser desligadas.
- **"Por que não posso usar isso?"**: ao passar o mouse em ação/recurso bloqueado, o tooltip cita a regra e o motivo exato; ao passar em um recurso, mostra o **histórico de consumo/perda** (quem gastou, quando, em qual rodada/turno, com qual habilidade, alvo e link para o log).
- **Livro-razão de recursos** (audit trail no servidor/RulesCore): toda mutação de ação, ação bônus, reação, movimento, espaço de magia, dados de superioridade, cargas de classe e comandos do pet registra causa e origem; a UI só exibe o ledger, nunca o infere.
- **Recursos não usados expirados** no fim do turno também entram no histórico ("não usado — expirou no fim do turno").
- Indicador de **concentração** (com botão de cancelar).
- Slots de magia e recursos de classe.
- Condições como ícones com duração em turnos.
- Tooltip que **cita a regra**, não só o número.
- Frame do pet/familiar.
- Log de combate completo, exportável, com `seq` para o qual os tooltips de histórico apontam.
- Overlay de dados 3D no mundo.

### 8.2 Câmera

- **Exploração:** terceira pessoa, aproximada.
- **Combate:** isométrica com rotação e zoom livre, à la BG3.
- Inspeção por hover; pré-visualização de alcance, linha de visão e cobertura.
- Transição suave entre os dois modos.

### 8.3 Social / MMO

Chat por canais, frames de grupo e raid, guilda, amigos, mapa, correio,
leilão local, LFG, lista de eventos de mundo.

### 8.4 Acessibilidade

Remapeamento completo, escala de UI, modo daltônico, velocidade de animação,
auto-resposta de reação, leitura de log, tamanho de fonte.

---

## 9. Direção de arte — "no formato de Baldur's Gate 3"

### 9.1 O que "formato BG3" significa

| Elemento | Decisão |
|---|---|
| Proporção | Semi-realista, ~1:7,5 (não cartoon, não fotorrealista) |
| Materiais | PBR, com forte contraste quente/frio |
| Iluminação | Lumen, luz de contorno marcada, sombras suaves |
| Silhueta | Armaduras e armas com leitura clara a 20 m |
| Câmera | Cinematográfica em diálogo, isométrica em combate |
| Paleta | Terrosos + acentos mágicos saturados |

### 9.2 Mitigação de custo (obrigatório para time pequeno)

- **Um corpo-base por raça**, com armadura modular (peças, não modelos únicos).
- **Um rosto por raça** no MVP; customização depois.
- Cenário com **kits modulares** + trim sheets, não assets únicos.
- Quixel/Megascans e Fab para ambiente; personagens são o investimento real.
- Retarget de animações (Mixamo + packs) com IK para adaptar.
- Nanite só em heróis de cenário; LOD agressivo em props repetidos.
- Diálogo sem cinemática completa no MVP: câmera + retratos + poses.

> **Risco assumido:** realismo é o maior custo do projeto. A regra é
> "realista no material, econômico na geometria de personagem".

---

## 10. Arquitetura técnica

### 10.1 Módulos UE5

```
Source/
  RulesCore/     C++ puro — dados, condições, economia de ação (sem UE)
  GameCore/      Personagem, inventário, progressão
  Combat/        Grid, bolha, turnos, IA
  Social/        Chat, grupo, guilda
  UI/            Common UI + UMG
  Net/           Replicação, sessão, handoff de zona
```

### 10.2 Stack

| Camada | Escolha | Custo |
|---|---|---|
| Engine | UE5.4+ (C++ sistemas, BP conteúdo) | grátis até US$ 1M, depois 5% |
| Habilidades | Gameplay Ability System | incluso |
| Replicação | Replication Graph | incluso |
| Mundo | World Partition + Data Layers | incluso |
| Login/social | Epic Online Services | grátis |
| Backend | Go + gRPC | grátis |
| Banco | Postgres + Redis | grátis |
| Testes | Catch2 / GoogleTest | grátis |
| Assets | Fab, Quixel, Mixamo, Kenney, Freesound | grátis |
| Anti-cheat | EAC (opcional) | grátis com Epic |

### 10.3 Servidores

- Servidor dedicado headless para o mundo aberto (sem render); autoridade total sobre o estado do mundo e RNG.
- Zones de PvP designadas têm seu próprio estado de flag PvP; fora delas, PvP está desativado.
- Instâncias de batalha/dungeon limitadas a 40 jogadores; cada instância tem seu próprio servidor dedicado headless ou um servidor shared com limite de players.
- Serviço de gateway: autenticação, sessão, transferência entre zones do mundo aberto e handoff entre instâncias.
- Persistência assíncrona; o servidor nunca escreve direto no banco em combate.
- Turnos perdoam latência: 150 ms é irrelevante. É a maior vantagem técnica do projeto.
- O mundo aberto é um único mapa contínuo; a transferência entre regions é feita sem telas de carregamento (streaming de zona).

### 10.4 Custo real

Desenvolvimento: **zero**. Beta fechado: ~US$ 20–50/mês por zona em VPS.

---

## 11. M0 — Protótipo (10 semanas, single-player, sem rede)

### 11.1 Objetivo

Provar que o combate é divertido **antes** de qualquer servidor.

> **Critério de sucesso:** você joga 20 minutos e quer jogar mais 20.

### 11.2 Tarefas

| Semanas | Entrega | Aceite |
|---|---|---|
| 1–2 | Projeto UE5, módulos C++, `RulesCore` + testes | Suíte passa sem dependência de UE |
| 3–4 | Grid, tiles, movimento, LoS, cobertura, altura | Personagem anda e vê corretamente |
| 5–6 | GAS: atributos, condições, custos de ação/bônus/reação | Habilidade consome recurso e é bloqueada sem ele |
| 7–8 | Turn manager, iniciativa, timer, reações, Guerreiro + Ranger com pet | Combate 1v2 completo com pet agindo |
| 9 | IA utility-based, 1 inimigo + 1 chefe | IA usa terreno, não trava |
| 10 | Hotbar, alvo, dados 3D, log, arena, tuning | Loop de 20 min divertido |

### 11.3 Estrutura de `RulesCore` (esboço)

```
RulesCore/
  Dice.cpp            d20, vantagem, desvantagem, crítico
  Attributes.cpp      modificadores, proficiência
  ActionEconomy.cpp   ação, bônus, reação, movimento
  Conditions.cpp      caído, preso, atordoado, concentração
  Damage.cpp          tipos, resistência, vulnerabilidade
  Encounter.cpp       orçamento de XP, escalonamento k^0.9
  Log.cpp             registro auditável de rolagens
```

### 11.4 Fora do M0

Rede, persistência, mundo aberto, economia, moradia, PvP, outras classes,
customização de personagem, áudio final.

---

## 12. Roadmap

| Fase | Entrega | Tempo |
|---|---|---|
| **M0** | Protótipo single-player de combate | 10 semanas |
| **M1** | Vertical slice: 4 classes, 1 dungeon, loot, save | 3–4 meses |
| **M2** | Servidor dedicado, 8 jogadores, persistência, escalonamento de instâncias por nº de jogadores | 2–3 meses |
| **M3** | Zona 1 aberta, 64 jogadores, economia, extração, caça, construção e moradia v1, **NPCs com rotinas**, tempo do jogo (1 hora = 20 min reais), **missões sem time-gate ligadas ao mundo** | 4–6 meses |
| **M4** | Facções, PvP de fronteira, **guerra de castelos** (~7 castelos, captura por guilda, administração NPC → jogadores, reset do mundo), **castelos/cidades construídos por jogadores**, social completo | 4–6 meses |
| **M5** | Beta fechado, telemetria, balanceamento | 3–6 meses |

---

## 13. Riscos

| Risco | Impacto | Mitigação |
|---|---|---|
| Combate solo raso | Alto | Pet/familiar + economia de ações 5e + M0 como porteira |
| Custo de arte realista | Alto | Corpo-base modular, 1 rosto por raça, kits |
| Ritmo lento por turnos | Alto | Timer, "Pronto", auto-resolve, lacaios de 1 HP |
| Inflação econômica | Médio | Sumidouros desde o dia 1, telemetria, temporadas |
| Griefing em bolhas abertas | Médio | Bolha fechada, loot por contribuição, PvP só em zonas de fronteira/cercos agendados, sem full loot, sem karma como única defesa; testar griefing em playtest antes do M4; mundo aberto com instâncias limitadas a 40 p. |
| População pequena / baixa retenção | Alto | Design para 1–4 jogadores (solo viável, scaling por `k`), NPCs e castelos neutros funcionais, um mundo/shard só, sem dividir a comunidade; onboarding PvE-first com mudança real no mundo na 1ª sessão; ver `docs/licoes-fractured-online.md` |
| Instabilidade operacional, segurança e rollbacks | Alto | Estado 100% no servidor; admin com menor privilégio + 2FA e auditoria; backups com restauração testada; rollback por entidade; plano público de incidente a partir do M2 |
| Comunicação opaca / perda de confiança | Médio | Devlog público + changelog versionado + roadmap curto desde o primeiro playtest; Discord não é o único canal; política de reset/rollback explicada antes do M4 |
| Escopo do mundo aberto | Alto | Mundo aberto contínuo, sem carregamento entre zones; instâncias limitadas a 40 jogadores para batalhas/PvP; design de seamlessness técnico desafiante |
| Guerra de castelos em escala | Alto | Castelos muito grandes e cercos com muitos jogadores exigem estratégia de servidor/replicação própria; cerco agendado, camadas/instâncias e teto de jogadores definidos antes do M4 |
| Reset do mundo frustrar jogadores | Médio | Fechar escopo do reset antes do M4; preservar histórico/ranking da guilda vencedora e recompensar participação no ciclo |
| Construção/extração sem propósito | Médio | Todo recurso e construção deve ter uso direto no craft, na economia ou no cerco; evitar sandbox decorativo |
| Rotinas de NPC complexas | Alto | Agenda/estado por NPC + simulação agregada/LOD longe do jogador; orçamento de NPCs por região; medir custo de CPU desde o M3 |
| Missões acopladas ao mundo real | Alto | Estado da missão no servidor ligado a eventos reais; começar pela cadeia âncora (construir casa) no M3; nada de quests genéricas de "mate X" |
| Mapa grande + construções de jogadores | Alto | World Partition/streaming; dimensionar o mapa já no M3; limites de construções por região e limpeza no reset |
| Grind baixo x economia | Médio | Calibrar fontes/sumidouros para população pequena; telemetria e ajuste sazonal; nunca usar timers artificiais como sumidouro |
| Escalonamento de instâncias | Médio | Mesma regra dos encontros (nunca escalar CA/DC); solo sempre viável; validar por `k` em testes headless |
| `RulesCore` acoplado ao UE | Alto | Módulo puro + testes headless desde o dia 1 |
| Licenciamento | Médio | Só SRD CC-BY, sem marcas, revisão jurídica |

---

## 14. Lista do "não fazer"

- Não fazer 12 classes no MVP.
- Mundo seamless contínuo **é objetivo** (um mapa grande, sem carregamento entre zones), exceto instâncias limitadas a 40 jogadores para batalhas/PvP.
- Não fazer editor de dungeons público.
- Não fazer servidores hospedados por jogadores.
- Não fazer PvP aberto global; PvP apenas em zonas designadas (frentes/frontiers) e cercos agendados; não usar karma/alinhamento como única proteção contra griefing.
- Não fazer full loot no lançamento.
- Não fazer personagem sem identidade de classe no M1 (build livre total/classless) nem abrir com 12 classes.
- Não depender de publisher ou marketing pago para aquisição; não abrir Early Access antes de save/rollback/segurança mínimos.
- Não dividir população pequena em vários servidores permanentes.
- Não fazer craft/construção decorativos nem casas reduzidas a fileiras de estações de craft.
- Não concentrar comunicação essencial só no Discord.
- Não fazer castelos pequenos ou instanciados por guilda: são ~7 no mundo aberto, disputados nas zonas de PvP.
- Não resetar o mundo sem a condição de vitória (uma guilda dominar todos os castelos).
- Não fazer cinemáticas de diálogo completas.
- Não fazer leilão global.
- Não fazer customização de rosto no MVP.
- Sobrevivência profunda (fome, sede, sono extensivos) não é foco central; systems leves de moodlets são bem-vindos para imersão sem complexificar o combate tático.
- Não fazer quest time-gated (esperar timer/dia de jogo) nem cooldown diário de missão.
- Não fazer grind estilo Albion (dias/semanas para um objetivo) nem construção com timer de horas/dias.
- Não fazer NPCs estáticos sem rotina nem NPC administrando castelo que já pertence a uma guilda.
- Não fazer mapa pequeno que não comporte os ~7 castelos, zonas de fronteira e cidades/castelos construídos por jogadores.
- Não fazer dungeon/boss com dificuldade fixa ignorando o número de jogadores na instância (e nunca escalar CA/DC).

---

## 15. Próximos passos sugeridos

1. Fechar o roster do M1 (4 classes: Guerreiro, Ranger, Mago, Clérigo).
2. Especificar as 6 habilidades iniciais de cada classe com números.
3. Definir o layout da arena do M0.
4. Montar o projeto UE5 e o módulo `RulesCore` com a suíte de testes.
5. Fechar os pontos em aberto da guerra de castelos (§6.4) antes do M4.
6. Definir o modelo de rotinas de NPC, o relógio do mundo e a cadeia de missão âncora (casa) antes do M3.
7. Definir as tabelas de escalonamento de dungeons, missões grandes e bosses por `k` antes do M4.
