# Baldubox

Projeto de um **RPG tático sandbox em mundo aberto (MMO)** feito em **Unreal Engine 5**, com combate por turnos inspirado em Baldur's Gate 3 e mundo persistente inspirado em Ultima Online / Eve Online, usando as regras do D&D 5e SRD 5.1 (CC-BY 4.0).

## Documentação

- [Plano do projeto](plano-rpg-sandbox-mmo.md) — visão geral, pilares, sistemas e arquitetura.
- [Roadmap de implementação](roadmap-implementacao.md) — etapas e marcos de desenvolvimento.

## Estrutura do repositório

| Caminho | Descrição |
| --- | --- |
| `Baldubox.uproject` | Arquivo de projeto do Unreal Engine 5.9. |
| `Config/` | Configurações do projeto (Engine, Game, Input, Editor). |
| `Content/` | Assets do jogo (mapas, blueprints, etc.). |
| `plano-rpg-sandbox-mmo.md` | Plano geral do jogo. |
| `roadmap-implementacao.md` | Roadmap de implementação. |

Pastas geradas pelo Unreal (`Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `Build/`) não são versionadas.

## Git LFS

Assets binários do Unreal (`.uasset`, `.umap`, texturas, áudios, modelos, etc.) são armazenados via [Git LFS](https://git-lfs.com/). Antes de clonar/contribuir, instale o Git LFS:

```bash
git lfs install
```

## Como abrir

1. Instale o Unreal Engine 5.9.
2. Clone o repositório (com Git LFS instalado).
3. Abra `Baldubox.uproject`.
