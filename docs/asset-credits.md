# Créditos e licenças de assets

> Registre aqui **todo** asset que não foi produzido internamente para o projeto
> (modelos, texturas, animações, áudio, fontes, ícones, packs, ferramentas com assets).
> Na dúvida sobre a licença, **não use** o asset até confirmar.

## Regras

1. Só entrar asset com licença compatível: **CC0**, **CC-BY** (com atribuição), licenças
   de marketplace que permitam uso em jogo comercial (Fab Standard, etc.) ou compra própria.
2. **Proibido**: assets extraídos de jogos, arte/texto de Baldur's Gate 3, D&D ou
   Wizards of the Coast, ou qualquer coisa sem licença clara.
3. Conteúdo do **SRD 5.1** é usado sob **CC-BY 4.0** — manter a atribuição exigida pela
   licença (ver seção abaixo).
4. Preencher **uma linha por asset** (ou por pack, com a lista de arquivos usados na coluna
   "Arquivos/Observações").
5. Guardar o recibo/print da licença em `SourceArt/Reference/Licencas/` quando aplicável.

## Registro de assets externos

| Data | Asset / arquivo | Tipo | Autor / Origem (URL) | Licença | Usado em | Observações |
| --- | --- | --- | --- | --- | --- | --- |
| 23/12/2026 | `SKM_Manny_Simple`, `MM_Idle`, `MM_Walk_InPlace`, `MM_Run_Fwd`, `MI_Manny_01/02` (plugin `MoverExamples` da engine UE 5.9, referenciados por caminho `/MoverExamples/...` em `BalduboxGridCharacter.cpp`) | Skeletal mesh + animações + materiais | Epic Games — conteúdo que acompanha a engine (não copiado para `Content/`) | Epic Content License (uso dentro de projetos UE; proibido redistribuir isolado) | Corpo animado do personagem de debug | Não está versionado no repo: vem da instalação da engine. Trocar por asset próprio/Mixamo no M1 |
| 23/12/2026 | `SourceArt/Textures/City/T_City_*` (11 conjuntos D/N/ORM) e `SourceArt/Textures/Characters/T_Char_*` (4 conjuntos D/N/ORM) | Texturas PBR | Produção interna — `Tools/Textures/gen_textures.py` | Própria do projeto | Cidade (ARENA-02) e bases de personagem | Procedurais, geradas por script; sem third-party |

## Atribuições obrigatórias no jogo

> Preencher conforme assets CC-BY forem adicionados. Esta seção (ou uma tela de
> créditos equivalente) deve aparecer no jogo.

### Sistemas d20 — SRD 5.1 (CC-BY 4.0)

This work includes material taken from the System Reference Document 5.1 ("SRD 5.1")
by Wizards of the Coast LLC and available at
<https://dnd.wizards.com/resources/systems-reference-document>. The SRD 5.1 is licensed
under the Creative Commons Attribution 4.0 International License available at
<https://creativecommons.org/licenses/by/4.0/legalcode>.

> Ajustar/traduzir quando a tela de créditos do jogo for criada, mantendo a atribuição
> exigida pela CC-BY 4.0.

### Outros assets CC-BY

_(adicionar abaixo quando houver)_
