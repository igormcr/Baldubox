# Projeto: RPG tático sandbox em mundo aberto (MMO)

**Versão:** 1.0 — plano generalista especificado
**Gênero:** RPG tático por turnos, mundo aberto persistente, multiplayer
**Referências:** Baldur's Gate 3 (combate, câmera, UI), Dofus/Wakfu (turnos em MMO), Ultima Online / Eve Online (sandbox e economia), Neverwinter Nights (regras persistentes)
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

### Pilares

1. **Tática real** — posicionamento, altura, cobertura, superfícies, reações.
2. **Mundo que responde** — economia, crime, reputação, território, clima.
3. **Um personagem** — profundidade vertical em vez de gerenciar party.
4. **Regras auditáveis** — toda rolagem resolvida no servidor, determinística e logada.
5. **Sessões curtas e longas** — 20 minutos rende algo; 4 horas rende mais.

### Anti-pilares

- Sem party de 4 controlada.
- Sem servidores ou campanhas hospedadas por jogadores.
- Sem PvP aberto em todo o mundo.
- Sem combate em tempo real.
- Sem "action combat" ou esquiva manual.

---

## 2. Decisões travadas

| Item | Decisão |
|---|---|
| Modelo de combate | Bolhas táticas por turnos, grid de 1,5 m |
| Personagens por jogador | 1 (+ pet/familiar em classes específicas) |
| Segunda unidade em combate | Apenas Ranger (pet) e Mago (familiar/invocação) |
| Escalonamento de encontros | Dinâmico, por orçamento de XP, congelado na abertura |
| PvP | Consensual e por zona de fronteira |
| Mundo | Zonas de 64 jogadores, sem seamless global |
| Cenário | Fantasia medieval clássica |
| Direção de arte | Semi-realista no formato de BG3 |
| Motor | Unreal Engine 5 |
| Stack | Gratuita para desenvolvimento |

---

## 3. Combate

### 3.1 Fundamentos

| Item | Regra |
|---|---|
| Grid | Quadrados de 1,5 m, 8 direções |
| Iniciativa | d20 + mod. DES; desempate por DES |
| Turno do jogador | 40 s (60 s em solo), botão "Pronto" |
| Timeout | 2 turnos perdidos = ação automática (Esquivar) |
| Ações | 1 ação, 1 ação bônus, 1 reação, movimento |
| Reação | Janela de 5 s com prompt; auto-resposta configurável |
| Teto da bolha | 24 unidades |
| Raio da bolha | ~30 m |

### 3.2 Máquina de estados da bolha

```
idle → tensão → bolha aberta → rodadas → resolução → cooldown
```

- **tensão**: hostil detecta jogador; ícone de alerta; chance de evitar.
- **abertura**: participantes entram, orçamento de encontro é calculado e **congelado**.
- **rodadas**: ordem de iniciativa compartilhada.
- **resolução**: XP, loot por contribuição, condições persistentes.
- **cooldown**: 10 s antes de nova bolha no mesmo local.

### 3.3 Entrada e saída

- Entrada: 30 m + linha de visão.
- Entrar em bolha fechada: apenas por convite.
- Entrar em bolha aberta: permitido, recompensa reduzida (assistência).
- Sair: teste de fuga contestado (Atletismo vs. Percepção) ou ataque de oportunidade.
- PvP: exige flag de PvP ativa e estar em zona autorizada.

### 3.4 Reforços em vez de escalonamento retroativo

> **Regra dura:** inimigos já em campo nunca recebem buff silencioso.

Jogadores que entram depois geram **reforços anunciados**:
"O som do combate atrai mais goblins" → nova onda entra na rodada seguinte.

### 3.5 Superfícies, altura e cobertura (v1)

- Superfícies: fogo, água, gelo, graxa.
- Altura: +2 de dano por 3 m de queda; desvantagem em ataque à distância morro acima.
- Cobertura: meia cobertura (+2 CA), três quartos (+5 CA), total (não pode ser alvo direto).

### 3.6 Morte e consequências

| Situação | Regra |
|---|---|
| 0 HP | Caído, 3 death saves |
| Solo | 1 estabilização automática por descanso longo |
| Morte | Condição "Ferido" persistente (10 min de tempo real) |
| Ressurreição | Templo da cidade, custo em ouro crescente |
| Fuga | Recall para o último santuário, com custo e perda de loot da bolha |

### 3.7 Auto-resolve

Combate com diferença de CR muito acima do grupo é resolvido automaticamente,
com **log completo de dados** exibido. Preserva o sabor sem desperdiçar 15 minutos.

### 3.8 Escalonamento dinâmico — algoritmo

```
orçamento(k) = base_solo × k^0.9        (k = jogadores na abertura)
```

- `base_solo`: orçamento de XP do SRD para 1 personagem no nível do encontro.
- Alavancas, em ordem de preferência:
  1. Número de unidades.
  2. Lacaios de 1 HP (ameaça sem inflar a contagem de turnos).
  3. Template veterano (+HP, +dano, +1 ação).
  4. Multiplicador de HP (último recurso).
- **Nunca escalar** CA e DC.
- Teto: 24 unidades / 6 jogadores.

| Jogadores | Composição típica |
|---|---|
| 1 | 2–3 inimigos de CR baixo, ou 1 chefe + 1 lacaio |
| 2 | 4–5 inimigos |
| 4 | 8–10 + 1 elite |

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

- Zonas independentes, 64 jogadores cada, com portões entre elas.
- **World Partition** dentro de cada zona.
- **Data Layers** para estados de mundo (evento ativo, facção dominante, estação).
- Instâncias separadas para dungeons e arenas.

### 6.2 Zona 1 — "Vale de Aldevar" (níveis 1–8)

| Local | Tipo | Função |
|---|---|---|
| Aldevar | Cidade | Hub social, leilão, templo, treino, moradia |
| Vila do Moinho | Vila | Primeiras quests, craft básico |
| Floresta de Urm | Wilderness | Coleta, emboscadas, pet raro |
| Mina Abandonada | Dungeon (instância) | Loot, chefe, progressão 3–5 |
| Ruínas de Kald | Dungeon aberta | PvP opcional, evento de mundo |
| Passo da Fronteira | Zona de fronteira | PvP por flag, guerra de facção |

### 6.3 Eventos de mundo (substituem o DM)

Disparados pelo servidor, com aviso prévio:

- Invasão de monstros a uma vila.
- Praga que reduz colheita e sobe preço de poções.
- Bloom de recurso raro em área de fronteira.
- Cerco de facção com janela agendada.

---

## 7. Sandbox

### 7.1 Economia

**Fontes:** coleta, craft, loot, recompensas de evento, comércio entre jogadores.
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

### 7.3 Moradia

- Lotes na cidade (seguros) e na fronteira (atacáveis).
- Construção modular: oficina, baú, estábulo, cama (descanso longo).
- Imposto periódico; inadimplência libera o lote.
- Permissões: visitante, cofre, oficial.

### 7.4 Facções e território

- 3 facções + neutros.
- Pontos de controle geram recurso; caravanas de suprimento podem ser interceptadas.
- **Guerra com janela agendada** (2 h, aviso de 24 h).
- Leis locais: impostos, PvP liberado ou não, preços.

### 7.5 Crime e reputação

| Elemento | Regra |
|---|---|
| Testemunhas | Roubo/morte vista por NPC ou jogador |
| Notoriedade | 0–5; guardas reagem por faixa |
| Prisão | Timer real ou fiança |
| Bens roubados | Marcados; precisam ser "lavados" |
| Reputação | Por facção e por cidade, separada da notoriedade |

---

## 8. UI / UX

### 8.1 HUD de combate

- Barra de ações com custo explícito: **ação / bônus / reação**.
- Indicador de **concentração** (com botão de cancelar).
- Slots de magia e recursos de classe.
- Condições como ícones com duração em turnos.
- Tooltip que **cita a regra**, não só o número.
- Frame do pet/familiar.
- Log de combate completo, exportável.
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

- Servidor dedicado headless por zona (sem render).
- Serviço de gateway: autenticação, sessão, transferência de zona.
- Persistência assíncrona; o servidor de zona nunca escreve direto no banco em combate.
- Turnos perdoam latência: 150 ms é irrelevante. É a maior vantagem técnica do projeto.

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
| **M2** | Servidor dedicado, 8 jogadores, persistência | 2–3 meses |
| **M3** | Zona 1 aberta, 64 jogadores, economia e moradia v1 | 4–6 meses |
| **M4** | Facções, PvP de fronteira, social completo | 4–6 meses |
| **M5** | Beta fechado, telemetria, balanceamento | 3–6 meses |

---

## 13. Riscos

| Risco | Impacto | Mitigação |
|---|---|---|
| Combate solo raso | Alto | Pet/familiar + economia de ações 5e + M0 como porteira |
| Custo de arte realista | Alto | Corpo-base modular, 1 rosto por raça, kits |
| Ritmo lento por turnos | Alto | Timer, "Pronto", auto-resolve, lacaios de 1 HP |
| Inflação econômica | Médio | Sumidouros desde o dia 1, telemetria, temporadas |
| Griefing em bolhas abertas | Médio | Bolha fechada, loot por contribuição, flag PvP |
| Escopo do mundo aberto | Alto | Zonas de 64, sem seamless global |
| `RulesCore` acoplado ao UE | Alto | Módulo puro + testes headless desde o dia 1 |
| Licenciamento | Médio | Só SRD CC-BY, sem marcas, revisão jurídica |

---

## 14. Lista do "não fazer"

- Não fazer 12 classes no MVP.
- Não fazer mundo seamless contínuo.
- Não fazer editor de dungeons público.
- Não fazer servidores hospedados por jogadores.
- Não fazer PvP aberto global.
- Não fazer cinemáticas de diálogo completas.
- Não fazer leilão global.
- Não fazer customização de rosto no MVP.

---

## 15. Próximos passos sugeridos

1. Fechar o roster do M1 (4 classes: Guerreiro, Ranger, Mago, Clérigo).
2. Especificar as 6 habilidades iniciais de cada classe com números.
3. Definir o layout da arena do M0.
4. Montar o projeto UE5 e o módulo `RulesCore` com a suíte de testes.
