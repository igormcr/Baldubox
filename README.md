# Baldubox

Projeto de um **RPG tático sandbox em mundo aberto (MMO)** feito em **Unreal Engine 5**, com combate por turnos inspirado em Baldur's Gate 3 e mundo persistente inspirado em Ultima Online / Eve Online, usando as regras do D&D 5e SRD 5.1 (CC-BY 4.0). O evento principal é uma **guerra de castelos PvP entre guildas** (~7 castelos muito grandes; quem domina todos reseta o mundo), sustentada por um sandbox de **construção de jogadores, extração de recursos e caça** (ref. Lineage 2, Guild Wars 2 WvW, Albion Online, New World). O mundo é habitado por **NPCs com rotinas complexas**, com **missões sem time-gate** ligadas a ações reais, **grind baixo** e conteúdo que escala pelo número de jogadores na instância.

> **Conclusão prática (lições do Fractured Online):** o Baldubox é parecido com o Fractured no sandbox, mas diferente no que mais importa — **PvP consentido, classes claras, combate tático e um evento central que dá sentido ao mundo**. O maior aprendizado é não repetir a dispersão: **escopo pequeno, PvE forte como porta de entrada, PvP de fronteira bem delimitado, operação estável e comunicação pública desde o início.** Detalhes em [Lições do Fractured Online](docs/licoes-fractured-online.md).

## Documentação

- [Plano do projeto](plano-rpg-sandbox-mmo.md) — visão geral, pilares, sistemas e arquitetura.
- [Roadmap de implementação](roadmap-implementacao.md) — etapas e marcos de desenvolvimento.
- [Lições do Fractured Online](docs/licoes-fractured-online.md) — post-mortem público, anti-padrões e decisões de design para Baldubox.
- [Direção de arte](docs/direcao-arte.md) — bíblia de arte, paleta, escala, nomenclatura e checklist de assets do M0.
- [Créditos e licenças de assets](docs/asset-credits.md) — registro de assets externos e atribuições obrigatórias.

## Estrutura do repositório

| Caminho | Descrição |
| --- | --- |
| `Baldubox.uproject` | Arquivo de projeto do Unreal Engine 5.9. |
| `Config/` | Configurações do projeto (Engine, Game, Input, Editor). |
| `Content/` | Assets do jogo: `Content/Baldubox/` (produção) e `Content/Developers/` (rascunhos). |
| `SourceArt/` | Arquivos-fonte de arte (Blender, PSD, texturas, exports FBX, áudio bruto) via Git LFS. |
| `Source/` | Módulos C++ `Baldubox` (jogo, depende de `RulesCore`) e `RulesCore` (regras puras) + targets. |
| `Tests/RulesCore/` | Testes Catch2 do `RulesCore`, compilados por CMake sem a UE. |
| `Tools/` | Scripts de apoio: `Tests-RulesCore.ps1` (configure + build + ctest) e `Build-Editor.ps1` (build do editor). |
| `docs/` | Spec numérica do M0, regras, lições do Fractured Online, direção de arte e créditos de assets. |
| `plano-rpg-sandbox-mmo.md` | Plano geral do jogo. |
| `roadmap-implementacao.md` | Roadmap de implementação. |

Pastas geradas pelo Unreal (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `Build/`) e o build standalone do `RulesCore` (`build-rulescore/`) não são versionadas.

## Git LFS

Assets binários do Unreal (`.uasset`, `.umap`, texturas, áudios, modelos, etc.) são armazenados via [Git LFS](https://git-lfs.com/). Antes de clonar/contribuir, instale o Git LFS:

```bash
git lfs install
```

## Como abrir

1. Instale o Unreal Engine 5.9.
2. Clone o repositório (com Git LFS instalado).
3. Abra `Baldubox.uproject`.
