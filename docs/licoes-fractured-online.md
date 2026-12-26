# Lições do Fractured Online para Baldubox

> **Objetivo:** entender por que o *Fractured Online* (depois renomeado *Fractured: Conquest*)
> não se firmou, separar o que foi **falha de execução/negócio** do que foi **escolha de design**,
> e transformar isso em decisões concretas para Baldubox — usando classes de D&D 5e e combate
> tático por turnos no estilo Baldur's Gate 3.
>
> **Base:** fontes públicas secundárias (principalmente Massively Overpowered e MMOS.com) e
> comunicados oficiais reproduzidos até dezembro de 2026. Não há acesso a dados internos da
> Dynamight/Happy Cauldron. Onde há leitura/interpretação, o texto deixa explícito.

---

## Conclusão prática

> **O Baldubox é parecido com o Fractured no sandbox, mas diferente no que mais importa:**
> **PvP consentido, classes claras, combate tático e um evento central que dá sentido ao mundo.**
>
> O maior aprendizado é não repetir a dispersão: **escopo pequeno, PvE forte como porta de
> entrada, PvP de fronteira bem delimitado, operação estável e comunicação pública desde o
> início.**

Essa é a frase-guia para qualquer decisão de design ou de roadmap: se uma feature aumentar a
dispersão, enfraquecer o PvE de entrada, misturar PvP com zonas seguras, diluir a identidade
das classes ou depender de operação frágil, ela está na direção do erro do Fractured — mesmo
que pareça "mais sandbox".

---

## 1. Resumo executivo

O Fractured não fracassou por um único motivo, e **não fracassou porque "sandbox é ruim"**.
A trajetória pública mostra uma combinação de fatores que se reforçaram:

1. **Negócio e lançamento conturbados:** Kickstarter em 2018, acordo com a Gamigo em 2021,
   Early Access em setembro de 2022 com pouca promoção, silêncio e retirada do ar em dezembro
   de 2022; volta em junho de 2023, novo Early Access em novembro de 2023, "full launch" em
   julho de 2024, F2P em novembro de 2024, corte de time e venda do estúdio em 2025, novo
   desligamento em junho de 2025 e rebrand para *Fractured: Conquest* em dezembro de 2025.
2. **Instabilidade técnica e operacional:** quedas, rollbacks, dupe de moeda, falha de disco e
   um hack administrativo que apagou todas as cidades construídas por jogadores em novembro de
   2023. Em um jogo cujo valor é "o mundo persiste", isso destrói confiança.
3. **PvP não consensual e griefing:** já em 2021 o estúdio dizia ter sido pego de surpresa por
   "player killing desenfreado" nos testes. O sistema de alinhamento/karma não resolveu; em
   2024 o próprio estúdio admitiu que não cumpriu a promessa de permitir opt-out total do PvP
   e que "só griefers estavam felizes" com o sistema. A correção veio tarde.
4. **Sandbox sem uma "montanha para escalar":** um analista que jogou em 2024 resumiu a
   experiência como um "paraíso de murderhobos", sem grandes objetivos, com craft rotineiro e
   casas/cidades que viravam fileiras de mesas de craft. Em 2025 o novo dono falava em PvP
   "estruturado e significativo" (GvG, território) e em corrigir a progressão horizontal.
5. **Identidade de personagem diluída:** o sistema sem classes, baseado em conhecimento e
   combinação livre de habilidades, era elogiado pela liberdade, mas o novo time em 2025 passou
   a reduzir o número de magias/habilidades justamente para "focar na identidade de classe".
6. **Fricção e progressão:** o novo time citou necessidade de suavizar a progressão para evitar
   burnout de novatos, remover fome/energia e repensar construção e PvP. Antes disso, o jogo
   já tinha adicionado taxas de craft e impostos de cidade e nerfado farm solo "rápido demais".
7. **Dependência de população:** um MMO sandbox de nicho, com poucos milhares de cópias
   vendidas, precisa de massa para PvP territorial, economia e cidades. Quando a população cai,
   o mundo fica vazio e o loop morre. Em 2024 o próprio estúdio alertou que um segundo servidor
   poderia deixar o primeiro subpopulado.

**A leitura para Baldubox:** o caminho de vocês já ataca vários desses pontos (PvP só na
fronteira, guerra de castelos como evento central, classes de D&D, baixo grind, escalonamento
por número de jogadores, NPCs com rotinas, reset por vitória). O risco não é "ser parecido com
Fractured"; é **subestimar a execução**: PvP seguro de verdade, estabilidade/segurança,
onboarding, comunicação e escopo pequeno o suficiente para o time entregar.

---

## 2. Linha do tempo pública (fatos)

| Quando | O que aconteceu | Lição imediata |
|---|---|---|
| 2018 | Kickstarter do Fractured pela Dynamight Studios. | Hype de crowdfunding não substitui lançamento estável nem marketing contínuo. |
| Jul/2021 | Estúdio admite "rampant player killing" nos testes alpha, mesmo pedindo que conflitos ficassem entre guildas/cidades; promete penalidades mais duras. | Pedir comportamento "na gentileza" não é design. PvP não consensual vira corrida armamentista. |
| Dez/2021 | Gamigo anuncia publicação; desenvolvedores prometem não mudar design nem monetização. | Depender de publisher não resolve distribuição se não há investimento real em aquisição. |
| 2022 | Beta fechado em meio à crise corporativa da Gamigo; sistema de alinhamento/karma para separar PvE e PvP; pedido de "game masters voluntários" não remunerados. | Governança e suporte fazem parte do produto; regras de PvP baseadas em karma são frágeis. |
| Set/2022 | Early Access com críticas mistas; depois, silêncio. | Early Access cedo demais queima a primeira impressão. |
| Dez/2022–Jun/2023 | Jogo some do site/launcher da Gamigo, sai do ar e volta só em junho de 2023; cerca de seis meses offline; a separação da publisher só é confirmada em abril de 2023. | Intervalo longo offline e comunicação opaca destroem retenção e confiança. |
| Nov/2023 | Relançamento em Early Access na Steam; dias depois, hack administrativo apaga todas as cidades de jogadores; depois, ~5.000 cópias vendidas e US$ 118 mil de receita bruta até 22/11. | Segurança de admin e backups testáveis são requisitos de produto, não detalhe de infraestrutura. |
| Jan/2024 | Dupe de moeda + falha de disco geram rollback de ~24h do mundo (casas/cidades) e mais rollbacks nos dias seguintes. | Em sandbox persistente, rollback é perda de confiança; precisa de plano claro e comunicação. |
| Jul/2024 | "Full launch" em 24/07 depois de reformular PvP para reduzir griefing; estúdio admite que o opt-out de PvP não funcionou e que "ninguém além dos griefers estava feliz". | A regra de PvP precisa ser simples, verificável e definida desde o início — não remendada após lançamento. |
| Out–Nov/2024 | Vira F2P e aposta em temporadas/dungeons para reter jogadores. | Preço não era a única barreira; o loop principal precisava ser convincente. |
| Jan/2025 | Estúdio admite que full launch e transição F2P ficaram "muito abaixo das expectativas"; demite 4 de 7 pessoas; os 3 restantes não recebiam salário. | Sem orçamento de marketing e com concorrência forte, um MMO de nicho precisa de foco extremo e custo baixíssimo. |
| Mar/2025 | Happy Cauldron Games (liderada por jogadores) compra o jogo e o time. | Reboot de comunidade pode dar sobrevida, mas não apaga histórico de instabilidade. |
| Mai/2025 | Novo time anuncia desligamento em 15/06/2025 e relançamento para o 1º trimestre de 2026, trocando rede/backend e revisando progressão, PvP, arquétipos, combate e visual. | "Realm Reborn" é caríssimo; evitar chegar nesse ponto. |
| Dez/2025 | Rebrand: *Fractured: Conquest* deixa de ser "sandbox MMO multiuso que também tem PvP" e vira um MMO de guerra PvP constante por facções, com classes/arquétipos. | O próprio novo dono concluiu que o posicionamento anterior era disperso demais. |
| 2026 | Playtests de alpha fechada; site oficial em dez/2026 anuncia playtest de 15–17/01/2027 com "seis classes de facção", War Wagon e minions de facção. | O mercado de PvP territorial segue vivo, mas a execução continua sendo a barreira. |

Fontes ao final. Datas e números acima foram extraídos das matérias listadas; alguns detalhes
sensíveis (motivos jurídicos da saída da Gamigo, causas exatas do hack etc.) não são públicos.

---

## 3. Os fatores de falha, um a um

### 3.1 Negócio, publisher e lançamento

**O que os fatos mostram:** o jogo foi Kickstarted em 2018, passou pela Gamigo em 2021, entrou
em Early Access em setembro de 2022 com pouquíssima promoção e depois ficou cerca de meio ano
fora do ar durante a separação. Em 2025 o próprio líder citou "quase nenhum orçamento de
marketing" e concorrência forte no outono como causas do desempenho abaixo do esperado.

**Por que machuca:** MMO vive de efeito de rede. Lançar cedo com pouca gente, sumir, voltar
com outro servidor e depois virar F2P significa pedir à mesma comunidade para recomeçar
várias vezes. Cada recomeço reduz a confiança de quem investiu tempo.

**Resposta para Baldubox:**

- Tratar o M0/M1 como validação do loop, **não** como "lançamento". Nada de Early Access
  público antes de o loop de 20 minutos e a retenção inicial estarem comprovados.
- Não desenhar o jogo dependendo de publisher, marketing pago ou grande influxo no dia 1.
  O plano já assume "jogo feito para pouquíssimas pessoas"; isso precisa valer também para o
  modelo de negócio e para o custo de servidor.
- Um único mundo/shard enquanto a população for pequena. Não dividir a comunidade em
  "servidor novo" e "servidor antigo" antes de haver massa crítica.
- Comunicação pública contínua (devlog, changelog, roadmap curto) desde o primeiro playtest.
  Não concentrar tudo em Discord; Discord não é indexável, não retém histórico e não substitui
  site/Steam/YouTube.

### 3.2 Estabilidade técnica, segurança e confiança

**O que os fatos mostram:** em novembro de 2023 um hack na conta de admin apagou todas as
cidades de jogadores; em janeiro de 2024 um dupe de ouro e uma falha de disco geraram rollback
de cerca de 24h do mundo e mais rollbacks em seguida; o jogo também sofreu DDoS em 2024.

**Por que machuca:** em um sandbox, casa, cidade, baú e território **são** o progresso do
jogador. Um rollback não apaga "uns minutos"; apaga semanas de planejamento coletivo. O hack
administrativo mostrou que o poder de um único funcionário podia destruir o mundo inteiro.

**Resposta para Baldubox (entra no roadmap como requisito, não como "hardening no fim"):**

- Estado do mundo e das construções **100% no servidor**; cliente só pede e renderiza. O
  plano já determina isso para regras (`RulesCore`), e vale igualmente para casas, castelos,
  NPCs e economia.
- Contas administrativas separadas das contas de jogo, com **menor privilégio**, 2FA e
  auditoria de todo comando destrutivo. Nenhum comando de "apagar todas as cidades" deve ser
  possível por uma única sessão sem confirmação dupla e registro.
- Backups automáticos frequentes + **teste de restauração** periodicamente (backup que nunca
  foi restaurado não é backup). Definir RPO/RTO antes do M2.
- Livro-razão de economia/dupes desde cedo: logs de criação/destruição de item e moeda,
  detecção de anomalias, capacidade de rollback **por entidade** em vez de "mundo inteiro"
  sempre que possível.
- Runbook de incidente e política de rollback pública e simples: o que volta, o que não volta,
  quanto tempo leva, como pedir compensação. Comunicação em até horas, não dias.
- Plano de DDoS/rate limit e limites de conexão desde o primeiro servidor dedicado (M2).

### 3.3 PvP não consensual, griefing e regras remendadas

**O que os fatos mostram:** em 2021 o estúdio já falava em PK "desenfreado" nos testes. Em
2022 o sistema de alinhamento/karma permitia que jogadores "Evil" matassem e saqueassem
livremente, enquanto "Good" ganhava recompensa por caçá-los. Em 2024 o estúdio admitiu que
não cumpriu a promessa de permitir opt-out total do PvP e que o sistema existente só agradava
griefers; a correção moveu PvP para zonas "lawless" com drops melhores, deixando personagens
"good" impossíveis de serem atacados.

**Por que machuca:** PvP de alta stakes só funciona quando a vítima tem **agência** sobre o
risco. Karma/alignment é uma regra de intenção; o jogador que quer jogar PvE não quer ser
"conteúdo" de quem quer PvP. Quando o jogo tenta agradar os dois públicos com a mesma regra,
perde os dois: o PvE sai, o PvP fica sem presas e o mundo esvazia.

**Resposta para Baldubox:**

- A decisão do plano está correta e deve ser tratada como **regra dura, não ajustável**:
  **PvP só em zonas de fronteira designadas** e em **guerra com janela agendada**. Cidades,
  zonas iniciais, rotas seguras e instâncias PvE não são lugares de PvP não consensual.
- Não usar karma/alinhamento como principal mecanismo de proteção. Reputação, crime e
  notoriedade (§7.6) são camadas de consequência **dentro** das zonas de PvP, não substitutas
  de consentimento.
- **Sem full loot no lançamento.** A morte já tem consequência no plano: condição "Ferido",
  ressurreição com custo crescente, perda do loot do combate na fuga (§3.6). Isso preserva
  tensão sem transformar uma derrota em recomeço total.
- Marcar claramente no mapa/UI: "zona segura", "fronteira — PvP liberado", "cerco agendado".
  O jogador precisa saber onde o risco começa antes de entrar.
- Testar griefing de propósito nos playtests: camper de entrada de zona, spawn kill, alt
  account, bloqueio de passagem com construções, "policiamento" de guilda grande em zona
  pequena. Se o teste mostrar que dá para expulsar PvE players da fronteira, a regra precisa
  mudar antes de escalar.
- O evento principal (guerra de castelos) já é PvP opcional e agendado. Isso é uma vantagem
  enorme sobre o modelo de PvP global do Fractured; proteger essa vantagem é mais importante
  do que "aprofundar" PvP aberto.

### 3.4 Falta de objetivo central e loops fracos

**O que os fatos mostram:** o analista do Massively OP (set/2024) não foi vítima de PvP, teve
um PvE "perfeitamente bom" e ainda assim ficou ambivalente: "não estava vivendo um mundo, e
sim um paraíso de murderhobos"; não havia "grandes montanhas para escalar"; o craft era
"tão entediante quanto o de um survival qualquer" (clicar mesa, receita, esperar); as cidades
eram pilhas de mesas de craft. Em 2025 o novo dono listou como prioridade PvP "estruturado e
significativo" e corrigir a progressão horizontal. Em dezembro de 2025, o rebrand para
*Fractured: Conquest* deixou de ser "sandbox multiuso que também tem PvP" para ser "guerra
PvP constante por facções".

**Por que machuca:** sandbox não é objetivo. "Faça o que quiser" só funciona quando existe uma
disputa que dá sentido às escolhas. Sem um evento central, construção, craft e economia viram
fins em si mesmos e o jogador perde o porquê de continuar.

**Resposta para Baldubox:**

- A **guerra de castelos** já é o evento principal (§6.4). Regra de ouro: todo sistema do
  sandbox — extração, craft, construção, caravanas, caça, NPCs, economia — precisa ter uso
  direto no cerco ou na defesa. Se um recurso não serve para nada no mundo, é decoração.
- O jogador precisa enxergar a "montanha": mesmo solo, deve conseguir contribuir para o esforço
  de guilda/facção (entregar suprimento, construir defesa, treinar NPC, abrir rota). O analista
  do Fractured elogiou a liberdade debuild, mas não tinha um objetivo maior; em Baldubox o
  objetivo maior é o castelo.
- Construção de jogador não pode virar "fileira de mesas de craft". Cada construção deve ter
  função clara (moradia, oficina, defesa, armazém, ponto de comércio) e consequência no mundo
  (NPC muda de rotina, caravana muda de rota, cerco ganha ponto de apoio).
- Cuidado com o reset: ele é a conclusão da montanha (§6.4), não uma punição. O escopo do que
  reseta precisa estar fechado e comunicado antes do M4.

### 3.5 Identidade de classe e complexidade

**O que os fatos mostram:** o Fractured apostou em progressão por conhecimento e combinação
livre de habilidades, sem classes fixas. A liberdade foi elogiada, mas o novo time em 2025
disse que reduziria o número de magias/habilidades para "focar melhor na identidade de
personagem e de classe"; também anunciou um sistema de arquétipos/classes com pilares de
"identidade do personagem" e "diversidade de arquétipos". O site de 2026 já fala em "seis
classes de facção".

**Por que machuca:** liberdade total de build é ótima para veteranos e péssima para novatos:
o jogador não entende qual é o papel dele, o grupo não sabe o que esperar e o balanceamento
fica difícil. Identidade de classe é uma promessa de fantasia ("sou o mago", "sou o clérigo")
que precisa ser legível em segundos.

**Resposta para Baldubox:**

- As **4 classes do M1 (Guerreiro, Ranger, Mago, Clérigo)** são uma vantagem competitiva:
  todo mundo que já jogou RPG entende o papel de cada uma. Não abrir mão disso para virar
  "classless" ou "monte sua habilidade" no lançamento.
- Manter o princípio de compensação (§4.1): **não cortar** Action Surge, Cunning Action,
  Spiritual Weapon etc. para "balancear". A economia de ações do 5e é justamente o que dá
  identidade e profundidade tática a cada classe.
- Adiar subclasses e classes extras (Ladino é stretch no plano; 12 classes é anti-padrão
  declarado no §14). Cada classe nova multiplica UI, animação, balanceamento e testes.
- Identidade também é **visual e de UI**: ícone, cor, postura, efeitos e painel de ações devem
  deixar claro o papel da classe mesmo para quem nunca jogou D&D.
- O maior risco do D&D 5e não é falta de conteúdo, é **sobrecarga**: muitas condições, magias
  e reações. O plano já pede painel de leitura, sugestões legais e "por que não posso usar
  isso?" (§8.1); isso precisa existir no M1, não só no M4. No M0, testar se um novato entende
  ação/ação bônus/reacção em uma sessão de 20 minutos.

### 3.6 Progressão, grind e fricção

**O que os fatos mostram:** o novo dono em 2025 disse que a progressão seria suavizada para
evitar burnout de novatos e atender jogo mais casual; fome e energia seriam removidas porque
deixavam jogadores presos com debuffs; em 2023 o jogo nerfou farm solo "rápido demais"; em
2022 adicionou taxas de craft e impostos de cidade. Nada disso é intrinsecamente errado, mas
o conjunto mostra um jogo que oscilava entre punir e facilitar, sem um ritmo estável.

**Por que machuca:** em jogo de população pequena, cada minuto de fricção artificial (fome,
energia, timer de construção, taxa que come o lucro, grind longo) é um motivo para o jogador
sair. O público que topa MMO sandbox com baixa população não é infinito.

**Resposta para Baldubox:**

- Aplicar §7.7 como teste de design: **minutos ou horas, não dias/semanas**; construção ativa
  em poucos minutos; nenhuma quest com time-gate; solo viável.
- Cuidado com impostos/taxas: em cidade de jogador eles fazem sentido, mas precisam ser
  transparentes e calibráveis. Em castelo administrado por NPC, serviços essenciais devem ser
  baratos/acessíveis para não punir população pequena.
- Não criar "sumidouros" que dependam de tempo de espera. Sumidouros saudáveis: reparo,
  ressurreição, respec, viagem, moradia, leilão local (§7.1). Tempo de espera não é sumidouro,
  é atrito.
- Não copiar fome/energia/sono como sistemas centrais. O plano já prevê só "moodlets leves"
  para imersão (§14); manter assim.
- Progressão horizontal (cosmético, títulos, receitas, variações) é bem-vinda desde que não
  vire grind obrigatório para competir no cerco.

### 3.7 Craft e construção sem expressão

**O que os fatos mostram:** o analista de 2024 viu craft como "survival genérico" e cidades
como quadrados de mesas de craft; já o novo time em 2025 prometeu construção modular e
decoração, além de reformular crafting e moradia. Ou seja: o problema não era ter craft ou
casa, era **o craft/casa não gerar decisão nem expressão**.

**Por que machuca:** se todo mundo constrói a mesma caixa funcional, construção deixa de ser
identidade e vira imposto. Se o craft é só "clicar e esperar", ele não é atividade, é timer.

**Resposta para Baldubox:**

- Construção modular, mas com **pequeno conjunto de peças no início** (parede, piso, porta,
  telhado, bancada, baú, cama, defensivo). O jogador expressa identidade sem exigir 500
  assets no M3.
- Construção **ativa**: quem tem materiais participa da obra e vê a casa aparecer em minutos
  (§6.7, §7.7). Sem "fila de construção" escondida.
- Craft com decisão: escolha de materiais, qualidade, encantamento ou especialização da
  oficina — não apenas "receita X = item Y".
- Primeira cadeia âncora (ajudar NPC a construir casa, rotina dele mudar) é o teste perfeito
  de que o sandbox é vivo, não decorativo. Se essa cadeia não for divertida sozinha, o
  problema é o loop, não a falta de features.

### 3.8 População pequena e dependência de massa

**O que os fatos mostram:** ~5.000 cópias vendidas até nov/2023; em 2024 o estúdio alertou que
o novo servidor Elysium poderia esvaziar o Genesis; em 2025 o time era de 3 pessoas não
remuneradas. Ainda assim, o jogo dependia de guildas, cidades e PvP territorial para gerar
conteúdo.

**Por que machuca:** conteúdo que só existe com 50+ jogadores online é conteúdo que não existe
em população pequena. Se o mapa precisa de gente para parecer vivo, o jogo parece morto
exatamente quando mais precisa reter quem ficou.

**Resposta para Baldubox:**

- O plano já foi desenhado para isso: **NPCs com rotinas e administração de castelos neutros**,
  **escalonamento por `k`** e **solo viável** (§3.9, §6.5, §6.6, §7.7). Reforçar isso como
  identidade do jogo: "Baldubox funciona com 1 pessoa; fica melhor com 4; o cerco é o auge".
- Castelos neutros precisam ser **funcionais e interessantes** como base PvE/coop, não apenas
  "casca esperando guilda". NPCs administrando serviços, guardas, eventos e rotinas mantêm o
  mundo vivo mesmo sem players.
- Não depender de "50 jogadores para tomar um castelo". O cerco precisa ser viável para um
  grupo pequeno com suprimentos e estratégia (NPCs/defesas escalam ou podem ser sabotados).
  O ponto em aberto do teto de 40 por instância precisa ser resolvido **a favor do grupo
  pequeno**, não de batalhas de centenas que nunca vão acontecer.
- Uma única shard/mundo no lançamento; instâncias são para dungeons e batalhas, não para
  dividir a população permanentemente.
- Temporadas/reset com vitória preservam ranking e história — bom para população pequena,
  porque cada ciclo tem começo, meio e fim.

### 3.9 Onboarding, retenção e comunicação

**O que os fatos mostram:** o jogo teve tutorial island, PvE sandbox, trials, patch de
qualidade de vida, F2P e temporadas, mas a sensação de quem testou em 2024 era de um jogo
"fine, mas sem paixão"; os trials dos deuses chegaram a bugar. O estúdio também foi criticado
por comunicar decisões importantes só no Discord; a volta em 2023 e o reboot de 2025 tiveram
comunicação opaca ou tardia.

**Por que machuca:** o jogador decide em 30–60 minutos se volta amanhã. Se a primeira sessão
for "mate bichos, clique na mesa de craft, veja uma cidade quadrada", o jogo perdeu. E se as
comunicações importantes ficam num canal que não é público nem permanente, a comunidade não
confia.

**Resposta para Baldubox:**

- Primeira sessão deve terminar com uma **mudança visível no mundo**: uma casa construída, um
  NPC que mudou de rotina, uma ponte que abriu, um suprimento entregue. A cadeia âncora do
  ferreiro/casa (§6.7) é o veículo natural.
- Onboarding ensina o **loop**, não só os controles: uma rodada de combate, uma coleta, um
  craft, uma construção curta. O M0 já prova o loop de combate; o M3 prova o loop de mundo.
- PvE de qualidade é a porta de entrada; a fronteira é o "endgame" opcional. Quem nunca quer
  PvP precisa ter dezenas de horas de objetivo (castelos neutros, NPCs, caça, craft,
  construção, eventos PvE).
- Comunicação: changelog público, devlog no site/Steam/YouTube, roadmap curto e honesto,
  política de reset e rollback explicada. Discord é canal de conversa, não único repositório
  de verdade.
- Nada de prometer "vai ter X no lançamento" e remover depois. O histórico do Fractured é de
  promessas adiadas e refeitas; confiança é o ativo mais escasso de um MMO indie.

---

## 4. O que Baldubox já faz diferente (e por que é vantagem)

| Fraqueza do Fractured | Escolha de Baldubox | Por que ajuda | O que ainda pode dar errado |
|---|---|---|---|
| PvP não consensual e griefing | PvP só na fronteira + guerra agendada (§6.4, §7.5) | PvE player progride sem medo; PvP tem objetivo e risco consentido | Fronteira virar "terra de ninguém" com guilda grande expulsando pequenos; testar limites |
| Sandbox sem objetivo central | Guerra de castelos é o evento principal; reset por vitória (§6.4) | Dá "montanha" e sentido a craft, construção, caravanas e economia | Cerco exigir massa que não existe; teto de 40 vs castelos enormes é ponto aberto |
| Classes diluídas / muitas habilidades | 4 classes D&D no M1, subclasses depois; ação/bônus/reacção claras (§4, §8.1) | Fantasia legível, papéis claros, profundidade tática sem 12 classes | Sobrecarga de regras para novato; UI precisa reduzir complexidade, não escondê-la |
| Combate em tempo real e ping-dependente | Combate por turnos 5e/BG3, sem necessidade de reflexo | Acessível, tático, funciona bem com latência e com 40 players em instância | Turno lento; timer/Pronto/auto-resolve precisam estar no M0/M1 |
| População pequena mata o mundo | NPCs com rotinas, castelos neutros administrados por NPC, solo viável, scaling por `k` | Mundo vivo e funcional com poucos jogadores; sem "esperar 50 pessoas" | Custo de CPU/implementação de rotinas; validar LOD/agregação desde M3 |
| Grind, fome/energia, timers | Baixo grind, construção em minutos, sem time-gate, sem fome/energia como sistema central (§7.7) | Respeita tempo do jogador e população pequena | Economia sem sumidouros; inflação; calibrar com telemetria |
| Craft/housing decorativos | Construção com função real no mundo e no cerco; cadeia âncora da casa | Cada construção muda o mundo e serve à guerra | Escopo de assets; segurar vontade de fazer 500 decorações no M3 |
| Instabilidade/segurança | Servidor autoritativo, `RulesCore` determinístico e auditável (já no plano) | Base técnica correta para não perder confiança | Backups, 2FA, menor privilégio e rollback por entidade **não estão garantidos só por ter RulesCore** |
| Publisher dependente / comunicação opaca | Projeto independente, documentação pública no repositório | Controle da narrativa e do roadmap | Ainda precisa de canal público real (devlog/Steam) e disciplina de escopo |

---

## 5. O que NÃO copiar do Fractured (anti-padrões)

- **Classless no lançamento** com dezenas de habilidades livres: liberdade vira paralisia e
  dificulta balanceamento. Manter 4 classes fortes primeiro.
- **PvP global com karma/alinhamento como band-aid:** "Evil pode tudo, Good caça Evil" não
  protege quem quer PvE. PvP só na fronteira e em cerco agendado.
- **Full loot / punição total na morte:** em população pequena, uma morte devastadora faz o
  jogador deslogar para sempre. Manter consequências leves do §3.6.
- **Sandbox sem evento central:** "faça o que quiser" não é proposta de valor. A guerra de
  castelos é a proposta.
- **Casas/cidades como fileiras de mesas de craft:** construção precisa ser legível e ter
  função no mundo/cerco, não só moeda de troca.
- **Fome, sede, energia e timers longos como "conteúdo":** fricção não é profundidade.
- **Early Access antes de estabilidade mínima:** não abrir para público pagante enquanto save,
  rollback e segurança não estiverem maduros.
- **Depender de publisher/marketing pago para aquisição:** o jogo tem que fazer sentido
  comercial com poucas pessoas.
- **Dividir a população em servidores antes de haver massa:** um mundo só; instâncias não são
  servidores permanentes.
- **Comunicar decisões importantes só em Discord:** devlog público e changelog versionado.
- **Reboot/rebrand como plano A:** o Fractured só chegou a *Conquest* depois de anos de
  instabilidade e perda de confiança; melhor acertar o escopo agora.

---

## 6. Onde o D&D 5e / BG3 entra como diferencial (não como salvação)

O combate por turnos com classes de D&D é o principal diferenciador de Baldubox em relação ao
Fractured (que era action/click-to-move em tempo real, com builds abertas). Ele ajuda em:

1. **Identidade imediata:** "Guerreiro", "Mago", "Clérigo", "Ranger" são arquétipos que o
   jogador entende antes de ler a skill. Isso ataca diretamente a fraqueza de identidade que
   o próprio novo time do Fractured tentou corrigir em 2025.
2. **Trabalho em grupo legível:** tanque, dano, controle, suporte e cura têm papéis claros;
   o grupo sabe o que esperar. Em PvP de cerco, isso vira composição tática em vez de "quem
   tem mais gente".
3. **Baixa exigência de reflexo:** jogadores mais velhos, casuais ou com latência alta
   conseguem competir. É um público que os MMOs de ação ignoram.
4. **Escala em instância:** 40 jogadores em turnos exigem servidor autoritativo e timer, mas
   não exigem netcode de twitch. Combina com o teto de 40 e com o escalonamento por `k`.
5. **Profundidade gratuita via SRD:** o conteúdo mecânico já existe e é testável; o custo está
   em UI, animação e balanceamento, não em inventar um sistema novo.

**Cuidados:**

- Turn-based MMO é nicho. O M0 precisa provar que o loop de 20 minutos é divertido **antes**
  de qualquer promessa de MMO. Se o M0 não vingar, nenhuma guerra de castelos salva.
- Não transformar D&D em planilha: painel de leitura, sugestões de jogada e "por que não
  posso usar isso?" (§8.1) são parte do produto, não "qualidade de vida".
- Cuidado com "classe = build livre": subclasses e multiclasse podem vir depois, como
  opção, mas a identidade base precisa ser forte primeiro.
- Balancear para solo e para grupo: o pet/familiar e a economia de ações do 5e sustentam o
  solo; o escalonamento por `k` sustenta o grupo. Não cortar habilidades icônicas para
  "balancear" (§4.1).

---

## 7. Reforços recomendados ao plano

1. **PvP:** manter PvP exclusivamente em zonas de fronteira e cercos agendados; zonas seguras
   invioláveis; sem karma como única defesa; sem full loot; testar griefing em playtest antes
   do M4.
2. **Evento central:** auditoria de propósito — todo recurso, construção, NPC e rota deve ter
   uso no cerco/defesa/economia de guilda. Se não tiver, cortar ou adiar.
3. **Classes:** 4 classes no M1; subclasses e Ladino só depois de o loop base estar validado;
   UI de combate acessível desde o M1.
4. **População:** um mundo/shard; castelos neutros funcionais via NPCs; solo e grupos pequenos
   viáveis; teto de 40 resolvido a favor de encontros pequenos e escaláveis.
5. **Reset:** escopo fechado e comunicado antes do M4; ranking/histórico preservados;
   recompensa de participação no ciclo; nunca wipe punitivo.
6. **Operação/segurança:** backups com restauração testada, admin com menor privilégio/2FA,
   auditoria de comandos destrutivos, rollback por entidade, plano de DDoS, política pública
   de incidente/rollback. Colocar isso no M2 e no M5, não deixar só para o fim.
7. **Comunicação:** devlog público + changelog + roadmap curto desde o primeiro playtest;
   não depender só de Discord.
8. **Onboarding:** primeira sessão termina com mudança real no mundo (casa/NPC/ponte/entrega);
   PvE de qualidade como porta de entrada; fronteira como endgame opcional.
9. **Escopo:** M0 é só o loop de combate de 20 minutos. Não puxar castelos, construção livre
   ou extração para M0/M1 (o roadmap já reforça isso).

---

## 8. Checklist "anti-Fractured" por marco

| Marco | Pergunta de saída |
|---|---|
| **M0** | O loop de 20 min é divertido sozinho? Dá para explicar ação/bônus/reacção a um novato em 5 min? A classe parece a classe? |
| **M1** | Nova pessoa joga a primeira hora sem manual? Combate solo e em grupo de 4 funcionam sem HP sponge? UI explica por que uma ação está bloqueada? |
| **M2** | Servidor aguenta queda e reconexão? Backup restaura o mundo? Admin não consegue apagar tudo sozinho? Há livro-razão de economia? |
| **M3** | Jogador constrói uma casa em minutos e vê um NPC mudar de rotina? Tudo funciona com 1–4 pessoas? Zero quest com time-gate? Craft tem decisão? |
| **M4** | PvE player consegue jogar 100% sem PvP fora da fronteira? Cerco é agendado e compreensível? Castelo neutro é funcional? Reset preserva ranking e é explicado? |
| **M5** | Há plano público de rollback/incidente? Comunicação não depende só de Discord? Teste de griefing passou? População de teste consegue sustentar um ciclo sem zerg? |

---

## 9. O que observar no *Fractured: Conquest* (2026–2027)

O novo Fractured virou um MMO de **guerra PvP constante por facções**, com classes/arquétipos,
construção modular e foco em território. Isso é interessante para Baldubox por dois motivos:

- **Validação parcial:** o novo time chegou, por outro caminho, a "evento central + classes +
  construção com propósito" — as mesmas direções que Baldubox já tomou. Sandbox sem foco era
  o problema, não o sandbox em si.
- **Alerta:** o novo jogo aposta em PvP constante e combate em tempo real, modelo diferente do
  Baldubox (PvP opcional na fronteira + turnos táticos). Não copiar o modelo dele; observar
  como ele resolve onboarding, griefing, população pequena, estabilidade e monetização.

Perguntas para acompanhar nos playtests de 2026–2027: as classes têm identidade real? O PvP
por facção evita griefing? Existe caminho PvE para quem não quer guerra constante? O servidor
aguenta 24h de playtest sem rollback? A construção é funcional ou decorativa? A economia faz
sentido com poucos jogadores?

---

## 10. Limites desta análise

- As fontes são majoritariamente jornalismo de MMO (Massively Overpowered/MMOS.com) e
  comunicados reproduzidos; não há acesso a métricas internas, contratos ou diagnóstico oficial
  completo.
- "Fracasso" aqui significa **desempenho comercial e de retenção muito abaixo do esperado**,
  não ausência de qualidades: o jogo teve fãs, reviews recentes positivas em certos momentos
  e liberdade de build elogiada. O reboot de 2025–2026 ainda está em andamento.
- O caso Fractured **não prova** que sandbox, PvP territorial ou MMO indie não funcionam, nem
  que um MMO por turnos com D&D 5e vai funcionar. Ele mostra padrões de execução e de design
  que aumentam muito o risco.
- A decisão final deve vir dos playtests de Baldubox (M0 em diante) e de telemetria própria,
  não de comparação com um caso isolado.

---

## 11. Fontes

- Massively Overpowered — cobertura do Fractured/Fractured Online (2021–2026), incluindo:
  - *PvP sandbox Fractured is blindsided by 'rampant' player killing in alpha tests* (17/07/2021)
  - *Fractured Online explains its alignment system for players to segment PvE and PvP play* (01/03/2022)
  - *Gamigo-published Fractured wants players to volunteer to work as unpaid game masters* (24/03/2022)
  - *Vague Patch Notes: Fractured Online deserved better, even if you think it looked bad* (19/01/2023)
  - *Fractured is on track for a March return after hasty backtrack from early access and Gamigo mess* (03/02/2023)
  - *Fractured Online suffers a nasty admin hack that sees every player city in the game wiped out* (19/11/2023)
  - *Fractured Online sold 5000 copies, devs post short-term update roadmap and more stats* (24/11/2023)
  - *Fractured Online's duping and hard drive downtime turns into 24-hour rollback* (16/01/2024)
  - *Fractured Online plans summer launch, new server, and a major PvP ruleset revamp* (04/06/2024)
  - *Fractured has overhauled its PvP to reduce griefing ahead of next week's formal launch* (18/07/2024)
  - *Choose My Adventure: Fractured Online offers a perfectly good PvE sandbox, so why am I not in love?* (03/09/2024)
  - *Fractured is going free-to-play as it revamps its content model around seasons* (16/10/2024)
  - *Fractured admits that it has 'performed way below expectations,' scales back team to just three devs* (03/01/2025)
  - *Fractured's new owner outlines plans for comms and changes to combat, building, PvP, and progression* (18/03/2025)
  - *Fractured Online's new studio talks plans for combat, monetization, and wider design vision* (09/04/2025)
  - *Fractured Online takes a deep-dive into its new class system's archetypes, skills, and gear* (30/04/2025)
  - *Fractured Online is going offline until 2026 for yet another reboot* (16/05/2025)
  - *Fractured Conquest is the new title replacing Fractured Online with a largely different focus* (12/12/2025)
  - *Fractured Conquest schedules a September 3 playtest after cutting the July one short* (24/08/2026)
- MMOS.com — cobertura de 2024 (trial gratuito, DDoS, atualização de engine, etc.).
- Site oficial `fracturedonline.com` — página inicial, notícias e FAQ acessados em dezembro de 2026 (playtest de 15–17/01/2027, seis classes de facção, War Wagon, minions).

> **Como usar este documento:** ele é referência de design e de risco. As decisões já travadas
> no plano (`plano-rpg-sandbox-mmo.md`) têm prioridade; se alguma recomendação aqui conflitar
> com uma decisão travada, o conflito deve ser resolvido explicitamente no plano, não por
> omissão.
