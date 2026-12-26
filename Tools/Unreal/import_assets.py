"""Importa as texturas procedurais (SourceArt/Textures) para Content/Baldubox e cria os materiais
unlit-emissive usados pelos tiles da cidade e pela base de personagem.

Executar com o editor fechado:
  UnrealEditor-Cmd.exe Baldubox.uproject -run=pythonscript -script=Tools/Unreal/import_assets.py -unattended -nosplash

O que cria:
  /Game/Baldubox/Textures/City/T_City_*_{D,N,ORM}         (11 conjuntos)
  /Game/Baldubox/Textures/Characters/T_Char_*_{D,N,ORM}   (4 conjuntos)
  /Game/Baldubox/Materials/M_CityTile   (params: BaseTex, NormalTex, ORMTex, Tint, Brightness, LightDir, ShadeStrength, ShadeAmbient)
  /Game/Baldubox/Materials/M_CharBase   (params: BaseTex, ORMTex, Tint, Brightness, AOMin, AOScale)

O material e unlit (saida em Emissive Color): a iluminacao e calculada no proprio material
(normal map contra uma luz direcional fixa), entao o mapa aparece texturizado sem depender de luzes
ou exposicao do nivel. Reprova vel e sem estado: pode rodar de novo a vontade.
"""
from __future__ import annotations

import os

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..")).replace("\\", "/")
SRC_TEX = ROOT + "/SourceArt/Textures"
TEX_CITY = "/Game/Baldubox/Textures/City"
TEX_CHAR = "/Game/Baldubox/Textures/Characters"
MAT_DIR = "/Game/Baldubox/Materials"

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg: str) -> None:
    unreal.log("[BalduboxImport] " + msg)


def import_texture(src_path: str, dest_path: str, dest_name: str, suffix: str) -> None:
    task = unreal.AssetImportTask()
    task.filename = src_path
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = False
    AT.import_asset_tasks([task])

    asset = unreal.load_asset(f"{dest_path}/{dest_name}")
    if asset is None:
        raise RuntimeError(f"falhou importar {src_path}")

    if suffix == "_N":
        asset.set_editor_property("srgb", False)
        asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif suffix == "_ORM":
        asset.set_editor_property("srgb", False)
        asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    else:
        asset.set_editor_property("srgb", True)
        asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)

    EAL.save_loaded_asset(asset, only_if_is_dirty=False)


def import_folder(folder: str, dest_path: str) -> int:
    src_dir = os.path.join(SRC_TEX, folder)
    count = 0
    for fname in sorted(os.listdir(src_dir)):
        if not fname.endswith(".png") or fname.startswith("_"):
            continue
        name = fname[:-4]
        suffix = "_ORM" if name.endswith("_ORM") else name[-2:]
        import_texture(os.path.join(src_dir, fname), dest_path, name, suffix)
        count += 1
    log(f"importadas {count} texturas de {folder} -> {dest_path}")
    return count


def new_material(name: str):
    full = f"{MAT_DIR}/{name}"
    if EAL.does_asset_exist(full):
        EAL.delete_asset(full)
    mat = AT.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if mat is None:
        raise RuntimeError(f"falhou criar material {full}")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    return mat


def set_usage_flags(mat, instanced: bool = False, skeletal: bool = False) -> None:
    """Sem os usage flags a UE troca o material pelo Default Material em runtime (tudo preto)."""
    if instanced:
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    if skeletal:
        mat.set_editor_property("used_with_skeletal_mesh", True)


def node(mat, cls, x: int, y: int, **props):
    e = MEL.create_material_expression(mat, cls, x, y)
    if e is None:
        raise RuntimeError(f"falhou criar no {cls.__name__} em {mat.get_name()}")
    for k, v in props.items():
        e.set_editor_property(k, v)
    return e


def tex_param(mat, name: str, texture: str, sampler, x: int, y: int):
    tex = unreal.load_asset(f"{texture}.{texture.rsplit('/', 1)[-1]}")
    if tex is None:
        raise RuntimeError(f"textura ausente: {texture}")
    return node(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y,
                parameter_name=name, texture=tex, sampler_type=sampler)


def connect(a, a_out: str, b, b_in: str) -> None:
    if not MEL.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"falhou conectar {a.get_name()}.{a_out} -> {b.get_name()}.{b_in}")


def build_city_material() -> None:
    mat = new_material("M_CityTile")
    set_usage_flags(mat, instanced=True)

    base = tex_param(mat, "BaseTex", f"{TEX_CITY}/T_City_Street_D",
                     unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -1400, -300)
    norm = tex_param(mat, "NormalTex", f"{TEX_CITY}/T_City_Street_N",
                     unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, -1400, 0)
    orm = tex_param(mat, "ORMTex", f"{TEX_CITY}/T_City_Street_ORM",
                    unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -1400, 300)

    tint = node(mat, unreal.MaterialExpressionVectorParameter, -1400, 600,
                parameter_name="Tint", default_value=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    light = node(mat, unreal.MaterialExpressionVectorParameter, -1400, 800,
                 parameter_name="LightDir", default_value=unreal.LinearColor(-0.42, -0.52, 0.74, 1.0))

    # normal map: [0,1] -> [-1,1] e dot com a luz (tangent space, normal DirectX)
    two = node(mat, unreal.MaterialExpressionConstant3Vector, -1150, 100,
               constant=unreal.LinearColor(2.0, 2.0, 2.0, 1.0))
    minus_one = node(mat, unreal.MaterialExpressionConstant3Vector, -1000, 200,
                     constant=unreal.LinearColor(-1.0, -1.0, -1.0, 1.0))
    unpack = node(mat, unreal.MaterialExpressionMultiply, -950, 20)
    connect(norm, "RGB", unpack, "A")
    connect(two, "", unpack, "B")
    signed = node(mat, unreal.MaterialExpressionAdd, -800, 120)
    connect(unpack, "", signed, "A")
    connect(minus_one, "", signed, "B")
    dot = node(mat, unreal.MaterialExpressionDotProduct, -650, 150)
    connect(signed, "", dot, "A")
    connect(light, "", dot, "B")
    sat = node(mat, unreal.MaterialExpressionClamp, -500, 150)
    connect(dot, "", sat, "Input")

    shade_strength = node(mat, unreal.MaterialExpressionScalarParameter, -500, 280,
                          parameter_name="ShadeStrength", default_value=0.55)
    shade_ambient = node(mat, unreal.MaterialExpressionScalarParameter, -350, 380,
                         parameter_name="ShadeAmbient", default_value=0.62)
    shade_mul = node(mat, unreal.MaterialExpressionMultiply, -320, 200)
    connect(sat, "", shade_mul, "A")
    connect(shade_strength, "", shade_mul, "B")
    shade = node(mat, unreal.MaterialExpressionAdd, -180, 260)
    connect(shade_mul, "", shade, "A")
    connect(shade_ambient, "", shade, "B")

    # cor final: Base * Tint * AO * shade * Brightness
    bright = node(mat, unreal.MaterialExpressionScalarParameter, -180, 560,
                  parameter_name="Brightness", default_value=1.0)
    base_tint = node(mat, unreal.MaterialExpressionMultiply, -600, 460)
    connect(base, "RGB", base_tint, "A")
    connect(tint, "", base_tint, "B")
    with_ao = node(mat, unreal.MaterialExpressionMultiply, -420, 460)
    connect(base_tint, "", with_ao, "A")
    connect(orm, "R", with_ao, "B")
    with_shade = node(mat, unreal.MaterialExpressionMultiply, -240, 420)
    connect(with_ao, "", with_shade, "A")
    connect(shade, "", with_shade, "B")
    lit = node(mat, unreal.MaterialExpressionMultiply, -200, 420)
    connect(with_shade, "", lit, "A")
    connect(bright, "", lit, "B")

    # faces verticais dos blocos (normal Z = 0) mais escuras que o topo (Z = 1)
    up = node(mat, unreal.MaterialExpressionConstant3Vector, -950, 760,
              constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    vnorm = node(mat, unreal.MaterialExpressionVertexNormalWS, -1150, 760)
    up_dot = node(mat, unreal.MaterialExpressionDotProduct, -780, 780)
    connect(vnorm, "", up_dot, "A")
    connect(up, "", up_dot, "B")
    side_scale = node(mat, unreal.MaterialExpressionScalarParameter, -780, 920,
                      parameter_name="SideShadeScale", default_value=0.42)
    side_min = node(mat, unreal.MaterialExpressionScalarParameter, -580, 1020,
                    parameter_name="SideShadeMin", default_value=0.58)
    side_mul = node(mat, unreal.MaterialExpressionMultiply, -560, 820)
    connect(up_dot, "", side_mul, "A")
    connect(side_scale, "", side_mul, "B")
    side_shade = node(mat, unreal.MaterialExpressionAdd, -400, 880)
    connect(side_mul, "", side_shade, "A")
    connect(side_min, "", side_shade, "B")
    final = node(mat, unreal.MaterialExpressionMultiply, -60, 520)
    connect(lit, "", final, "A")
    connect(side_shade, "", final, "B")

    if not MEL.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("falhou conectar Emissive Color")
    MEL.recompile_material(mat)
    MEL.layout_material_expressions(mat)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat, only_if_is_dirty=False)
    log("material M_CityTile criado")


def build_char_material() -> None:
    mat = new_material("M_CharBase")
    set_usage_flags(mat, skeletal=True)
    base = tex_param(mat, "BaseTex", f"{TEX_CHAR}/T_Char_Cloth_D",
                     unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -1100, -150)
    orm = tex_param(mat, "ORMTex", f"{TEX_CHAR}/T_Char_Cloth_ORM",
                    unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -1100, 150)
    tint = node(mat, unreal.MaterialExpressionVectorParameter, -1100, 400,
                parameter_name="Tint", default_value=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    bright = node(mat, unreal.MaterialExpressionScalarParameter, -400, 500,
                  parameter_name="Brightness", default_value=1.0)
    ao_scale = node(mat, unreal.MaterialExpressionScalarParameter, -700, 260,
                    parameter_name="AOScale", default_value=0.6)
    ao_min = node(mat, unreal.MaterialExpressionScalarParameter, -700, 380,
                  parameter_name="AOMin", default_value=0.4)

    ao_mul = node(mat, unreal.MaterialExpressionMultiply, -520, 200)
    connect(orm, "R", ao_mul, "A")
    connect(ao_scale, "", ao_mul, "B")
    ao_term = node(mat, unreal.MaterialExpressionAdd, -380, 240)
    connect(ao_mul, "", ao_term, "A")
    connect(ao_min, "", ao_term, "B")

    base_tint = node(mat, unreal.MaterialExpressionMultiply, -700, 20)
    connect(base, "RGB", base_tint, "A")
    connect(tint, "", base_tint, "B")
    with_ao = node(mat, unreal.MaterialExpressionMultiply, -520, 40)
    connect(base_tint, "", with_ao, "A")
    connect(ao_term, "", with_ao, "B")
    final = node(mat, unreal.MaterialExpressionMultiply, -200, 100)
    connect(with_ao, "", final, "A")
    connect(bright, "", final, "B")

    if not MEL.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("falhou conectar Emissive Color (char)")
    MEL.recompile_material(mat)
    MEL.layout_material_expressions(mat)
    MEL.recompile_material(mat)
    EAL.save_loaded_asset(mat, only_if_is_dirty=False)
    log("material M_CharBase criado")


def main() -> None:
    import_folder("City", TEX_CITY)
    import_folder("Characters", TEX_CHAR)
    build_city_material()
    build_char_material()
    log("concluido")


try:
    main()
except Exception as exc:  # noqa: BLE001
    unreal.log_error("[BalduboxImport] ERRO: " + str(exc))
    raise
