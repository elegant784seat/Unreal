"""Create the materials and import the generated textures and audio in Unreal."""
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
tools = u.AssetToolsHelpers.get_asset_tools()
library = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary


def get_or_create(name, folder, cls, factory):
    path = f"{folder}/{name}"
    return library.load_asset(path) if library.does_asset_exist(path) else tools.create_asset(name, folder, cls, factory())


def import_file(name, folder, extension):
    path = f"{folder}/{name}"
    if library.does_asset_exist(path):
        return library.load_asset(path)
    task = u.AssetImportTask()
    for key, value in {
        "filename": str(project / "Build" / "Generated" / (name + extension)),
        "destination_path": folder, "automated": True, "save": True,
    }.items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    return library.load_asset(path)


def expression(material, cls, x, y, **settings):
    node = edit.create_material_expression(material, cls, x, y)
    for key, value in settings.items():
        node.set_editor_property(key, value)
    return node


def material(name, texture=None):
    path = f"/Game/Art/{name}"
    if library.does_asset_exist(path):
        return library.load_asset(path)
    item = tools.create_asset(name, "/Game/Art", u.Material, u.MaterialFactoryNew())
    tint = expression(item, u.MaterialExpressionVectorParameter, -690, 50,
                      parameter_name="Tint", default_value=u.LinearColor(0.35, 0.42, 0.5, 1))
    power = expression(item, u.MaterialExpressionScalarParameter, -680, 258,
                       parameter_name="Power", default_value=0.0)
    emission = expression(item, u.MaterialExpressionMultiply, -280, 240)
    edit.connect_material_expressions(tint, "", emission, "A")
    edit.connect_material_expressions(power, "", emission, "B")
    edit.connect_material_property(emission, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    if texture:
        sample = expression(item, u.MaterialExpressionTextureSample, -480, -285, texture=texture)
        coords = expression(item, u.MaterialExpressionWorldPosition, -1040, -290)
        xy = expression(item, u.MaterialExpressionComponentMask, -845, -286, r=True, g=True)
        scale = expression(item, u.MaterialExpressionDivide, -645, -287, const_b=1150.0)
        edit.connect_material_expressions(coords, "", xy, "Input")
        edit.connect_material_expressions(xy, "", scale, "A")
        edit.connect_material_expressions(scale, "", sample, "UVs")
        colour = expression(item, u.MaterialExpressionMultiply, -220, -168)
        edit.connect_material_expressions(sample, "RGB", colour, "A")
        edit.connect_material_expressions(tint, "", colour, "B")
        edit.connect_material_property(colour, "", u.MaterialProperty.MP_BASE_COLOR)
        rough = expression(item, u.MaterialExpressionConstant, -250, -20, r=0.86)
        edit.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
    elif name == "M_SpellLight":
        item.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    edit.recompile_material(item)
    library.save_loaded_asset(item)
    return item


def instance(name, parent, rgb, power=0.0):
    item = get_or_create(name, "/Game/Art", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew)
    edit.set_material_instance_parent(item, parent)
    edit.set_material_instance_vector_parameter_value(item, "Tint", u.LinearColor(*rgb, 1))
    edit.set_material_instance_scalar_parameter_value(item, "Power", power)
    library.save_loaded_asset(item)


court = material("M_Paving", import_file("T_Courtyard", "/Game/Art", ".png"))
stone = material("M_Stone", import_file("T_Basalt", "/Game/Art", ".png"))
magic = material("M_SpellLight")
instance("MI_Courtyard", court, (0.35, 0.39, 0.46))
instance("MI_Basalt", stone, (0.21, 0.26, 0.34))
instance("MI_StoneEdge", stone, (0.36, 0.42, 0.48))
instance("MI_Seal", magic, (0.13, 0.65, 0.65), 0.65)
instance("MI_Brazier", magic, (1.0, 0.34, 0.07), 5.2)

for name in ("S_FireCast", "S_FireHit", "S_Frost", "S_Roar"):
    asset = import_file(name, "/Game/Audio", ".wav")
    settings = u.SoundAttenuationSettings()
    settings.set_editor_property("falloff_distance", 1950.0 if name == "S_Roar" else 1350.0)
    settings.set_editor_property("attenuation_shape_extents", u.Vector(175, 0, 0))
    attenuation = get_or_create("SA_Roar" if name == "S_Roar" else "SA_Spell",
                                "/Game/Audio", u.SoundAttenuation, u.SoundAttenuationFactory)
    attenuation.set_editor_property("attenuation", settings)
    asset.set_editor_property("attenuation_settings", attenuation)
    library.save_loaded_asset(attenuation)
    library.save_loaded_asset(asset)
