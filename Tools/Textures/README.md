# Texturas procedurais (cidade + base de personagem)

Ferramentas Python que geram os mapas PBR e a vista texturizada do mapa da cidade.
Tudo e **procedural e deterministico** (mesma seed = mesmos arquivos), sem dependencia de assets externos.

## Dependencias

```powershell
pip install numpy pillow
# ou instale num diretorio qualquer e rode com PYTHONPATH apontando para ele
```

## Scripts

| Script | O que faz | Saida |
| --- | --- | --- |
| `gen_textures.py` | Gera 11 conjuntos PBR da cidade + 4 texturas-base de personagem | `SourceArt/Textures/City/T_*.png`, `SourceArt/Textures/Characters/T_*.png` |
| `render_city_map.py` | Renderiza `KCityRows` (Grid.cpp, ARENA-02, 80×80) com as texturas: luz suave, bisel/sombra das pecas altas, brilho dos braseiros | `SourceArt/Reference/city_map_textured.png` (2560×2560 no padrao) |
| `make_previews.py` | Folhas de contato de albedo/normal/ORM para revisao | `SourceArt/Textures/_preview_*.png` |

```powershell
python Tools/Textures/gen_textures.py            # --size 512 (padrao) | --only City_ | --only Char_
python Tools/Textures/render_city_map.py         # --tile-px 32 (padrao) | --out caminho
python Tools/Textures/make_previews.py
```

## Convencoes dos mapas (docs/direcao-arte.md §4.1)

- `_D` — Base Color, sRGB.
- `_N` — Normal, linear, **DirectX** (verde para baixo).
- `_ORM` — linear, **R = AO, G = Roughness, B = Metallic**.

Todos sao **tileaveis** (periodicos) nas duas direcoes.

## Conjuntos gerados (512×512)

### Cidade (`SourceArt/Textures/City/`)

| Nome | Uso no grid (`ETile`) | Descricao |
| --- | --- | --- |
| `City_Street` | `.` Floor | Paralelepipedos irregulares cinza-oliva, junta escura, umidade e musgo |
| `City_Plaza` | `1` Level1 | Lajes grandes de calcario claro com musgo/trincas nas juntas |
| `City_Keep` | `2` Level2, `P`, `=` | Silhares grandes de calcario claro (torre, torres da muralha, muretas) |
| `City_Wall` | `#` do anel da muralha e paredes das casas | Alvenaria cinza-oliva em fiada alternada |
| `City_Roof` | legado (não usado no mapa atual; `#` das casas usa `City_Wall` com tint claro) | Telhado de ardosia com musgo |
| `City_Forest` | `T` Tree | Copa de floresta vista de cima (camadas de folhagem) |
| `City_Wood` | `s` Stairs, `w` WoodFloor, `d` Door, `b` Bed, `t` Table, `c` Chair | Tabuas de carvalho; tintas distintas por tile no `LookForTile` |
| `City_Water` | `~` Water | Agua profunda com ondulacao e reflexos |
| `City_Ice` | `i` Ice | Gelo ciano com placas e trincas |
| `City_Grease` | `o` Grease | Pocao oleosa oliva quase preta com redemoinhos e bolhas |
| `City_Fire` | `*` Fire | Brasas: carvao rachado com nucleos quentes (emissivo na cidade) |

### Personagens (`SourceArt/Textures/Characters/`)

Texturas-base **tileaveis** (para partes modulares / tintura de material), nao um atlas de UV:

| Nome | Uso | Descricao |
| --- | --- | --- |
| `Char_Skin` | Pele base | Tom neutro, manchas sutis, poros |
| `Char_Cloth` | Tecido (tabardo, capa, tunicas) | Linho com trama/urdidura; claro para tingir por material |
| `Char_Leather` | Couro (ranger: gibao, botas, coldre) | Couro marrom-avermelhado gasto com grao e riscos |
| `Char_Mail` | Cota de malha (guerreiro) | Aneis de aco entrelacados; metalico (B do ORM = 1) |

> O manequim/animacoes `MM_Idle`, `MM_Walk_InPlace` e `MM_Run_Fwd` vem do plugin **MoverExamples** da engine
> (`/MoverExamples/Characters/Mannequins/...`, conteudo Epic), registrado em `docs/asset-credits.md`.
