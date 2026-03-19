"""
OrbitJump Asset Import Script for Unreal Engine 5.7
Run via: UnrealEditor-Cmd.exe <project> -run=pythonscript -script=<this_file>
Or paste into UE5 Python console.

This script imports all staged raw assets (FBX, OBJ, PNG, TIF, WAV, etc.)
into the Unreal project as proper .uasset files.
"""

import unreal
import os
import json

# === Configuration ===
PROJECT_CONTENT = "C:/Users/TPOTMedXR/Documents/UE5/OrbitJump_UE5/Content"

# Asset type mappings: source subfolder -> UE content path
MESH_DIRS = {
    "Meshes/Asteroid": "/Game/Meshes/Asteroid",
    "Meshes/Planets": "/Game/Meshes/Planets",
    "Meshes/PixelPlanets": "/Game/Meshes/PixelPlanets",
    "Meshes/Rocks": "/Game/Meshes/Rocks",
    "Meshes/Ships": "/Game/Meshes/Ships",
    "Meshes/Explosives": "/Game/Meshes/Explosives",
    "Meshes/Shield": "/Game/Meshes/Shield",
    "Meshes/Environment": "/Game/Meshes/Environment",
    "Meshes/Effects": "/Game/Meshes/Effects",
    "Meshes/BlackHole": "/Game/Meshes/BlackHole",
}

TEXTURE_DIRS = {
    "Textures/Asteroid": "/Game/Textures/Asteroid",
    "Textures/Planets": "/Game/Textures/Planets",
    "Textures/PixelPlanets": "/Game/Textures/PixelPlanets",
    "Textures/Rocks": "/Game/Textures/Rocks",
    "Textures/Ships": "/Game/Textures/Ships",
    "Textures/Explosives": "/Game/Textures/Explosives",
    "Textures/Shield": "/Game/Textures/Shield",
    "Textures/BlackHole": "/Game/Textures/BlackHole",
    "Textures/Skybox": "/Game/Textures/Skybox",
    "Textures/Effects": "/Game/Textures/Effects",
    "Textures/UI": "/Game/Textures/UI",
}

AUDIO_DIRS = {
    "Audio/SFX": "/Game/Audio/SFX",
    "Audio/Music": "/Game/Audio/Music",
}

FONT_DIRS = {
    "Fonts": "/Game/Fonts",
}

# === Import Tasks ===
import_results = {"success": [], "failed": [], "skipped": []}


def get_files_in_dir(dir_path, extensions):
    """Get all files with given extensions in a directory."""
    results = []
    full_path = os.path.join(PROJECT_CONTENT, dir_path)
    if not os.path.exists(full_path):
        return results
    for f in os.listdir(full_path):
        ext = os.path.splitext(f)[1].lower()
        if ext in extensions:
            results.append(os.path.join(full_path, f))
    return results


def import_static_meshes():
    """Import FBX and OBJ files as Static Meshes."""
    unreal.log("=== Importing Static Meshes ===")

    task_factory = unreal.FbxImportUI()
    task_factory.import_mesh = True
    task_factory.import_textures = True
    task_factory.import_materials = True
    task_factory.import_as_skeletal = False
    task_factory.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    task_factory.static_mesh_import_data.combine_meshes = True
    task_factory.static_mesh_import_data.generate_lightmap_u_vs = True
    task_factory.static_mesh_import_data.auto_generate_collision = True

    for source_dir, dest_path in MESH_DIRS.items():
        fbx_files = get_files_in_dir(source_dir, [".fbx"])
        obj_files = get_files_in_dir(source_dir, [".obj"])

        for filepath in fbx_files + obj_files:
            filename = os.path.splitext(os.path.basename(filepath))[0]
            # Clean filename for UE5 (remove spaces, special chars)
            clean_name = filename.replace(" ", "_").replace("(", "").replace(")", "").replace("+", "_")
            asset_path = f"{dest_path}/{clean_name}"

            try:
                task = unreal.AssetImportTask()
                task.filename = filepath
                task.destination_path = dest_path
                task.destination_name = clean_name
                task.replace_existing = True
                task.automated = True
                task.save = True

                # Set FBX options
                task.options = task_factory

                unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

                if task.imported_object_paths:
                    import_results["success"].append({
                        "source": filepath,
                        "target": asset_path,
                        "type": "StaticMesh"
                    })
                    unreal.log(f"  OK: {clean_name}")
                else:
                    import_results["failed"].append({
                        "source": filepath,
                        "target": asset_path,
                        "error": "No objects imported"
                    })
                    unreal.log_warning(f"  FAIL: {clean_name}")
            except Exception as e:
                import_results["failed"].append({
                    "source": filepath,
                    "target": asset_path,
                    "error": str(e)
                })
                unreal.log_error(f"  ERROR: {clean_name}: {e}")


def import_textures():
    """Import image files as Texture2D assets."""
    unreal.log("=== Importing Textures ===")

    tex_extensions = [".png", ".tif", ".tiff", ".exr", ".tga", ".jpg", ".jpeg"]

    for source_dir, dest_path in TEXTURE_DIRS.items():
        files = get_files_in_dir(source_dir, tex_extensions)

        for filepath in files:
            filename = os.path.splitext(os.path.basename(filepath))[0]
            clean_name = filename.replace(" ", "_").replace("(", "").replace(")", "")

            # Detect texture role from filename
            lower_name = clean_name.lower()

            try:
                task = unreal.AssetImportTask()
                task.filename = filepath
                task.destination_path = dest_path
                task.destination_name = clean_name
                task.replace_existing = True
                task.automated = True
                task.save = True

                unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

                if task.imported_object_paths:
                    imported_path = task.imported_object_paths[0]

                    # Post-import: set texture properties based on naming
                    tex = unreal.EditorAssetLibrary.load_asset(imported_path)
                    if tex and isinstance(tex, unreal.Texture2D):
                        if "normal" in lower_name or "bump" in lower_name:
                            tex.compression_settings = unreal.TextureCompressionSettings.TC_NORMALMAP
                            tex.srgb = False
                        elif "metallic" in lower_name or "roughness" in lower_name or "orm" in lower_name:
                            tex.compression_settings = unreal.TextureCompressionSettings.TC_MASKS
                            tex.srgb = False
                        elif "hdr" in lower_name or filepath.lower().endswith(".exr"):
                            tex.compression_settings = unreal.TextureCompressionSettings.TC_HDR
                            tex.srgb = False
                        # Default: sRGB for color/diffuse/albedo textures

                    import_results["success"].append({
                        "source": filepath,
                        "target": f"{dest_path}/{clean_name}",
                        "type": "Texture2D"
                    })
                    unreal.log(f"  OK: {clean_name}")
                else:
                    import_results["failed"].append({
                        "source": filepath,
                        "target": f"{dest_path}/{clean_name}",
                        "error": "No objects imported"
                    })
            except Exception as e:
                import_results["failed"].append({
                    "source": filepath,
                    "target": f"{dest_path}/{clean_name}",
                    "error": str(e)
                })
                unreal.log_error(f"  ERROR: {clean_name}: {e}")


def import_audio():
    """Import WAV files as SoundWave assets."""
    unreal.log("=== Importing Audio ===")

    for source_dir, dest_path in AUDIO_DIRS.items():
        files = get_files_in_dir(source_dir, [".wav"])

        for filepath in files:
            filename = os.path.splitext(os.path.basename(filepath))[0]
            clean_name = filename.replace(" ", "_").replace("-", "_")

            try:
                task = unreal.AssetImportTask()
                task.filename = filepath
                task.destination_path = dest_path
                task.destination_name = clean_name
                task.replace_existing = True
                task.automated = True
                task.save = True

                unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

                if task.imported_object_paths:
                    import_results["success"].append({
                        "source": filepath,
                        "target": f"{dest_path}/{clean_name}",
                        "type": "SoundWave"
                    })
                    unreal.log(f"  OK: {clean_name}")
                else:
                    import_results["failed"].append({
                        "source": filepath,
                        "target": f"{dest_path}/{clean_name}",
                        "error": "No objects imported"
                    })
            except Exception as e:
                import_results["failed"].append({
                    "source": filepath,
                    "target": f"{dest_path}/{clean_name}",
                    "error": str(e)
                })


def import_fonts():
    """Import TTF files as Font assets."""
    unreal.log("=== Importing Fonts ===")

    for source_dir, dest_path in FONT_DIRS.items():
        files = get_files_in_dir(source_dir, [".ttf", ".otf"])

        for filepath in files:
            filename = os.path.splitext(os.path.basename(filepath))[0]

            try:
                task = unreal.AssetImportTask()
                task.filename = filepath
                task.destination_path = dest_path
                task.destination_name = filename
                task.replace_existing = True
                task.automated = True
                task.save = True

                unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

                if task.imported_object_paths:
                    import_results["success"].append({
                        "source": filepath,
                        "target": f"{dest_path}/{filename}",
                        "type": "Font"
                    })
                else:
                    import_results["failed"].append({
                        "source": filepath,
                        "target": f"{dest_path}/{filename}",
                        "error": "No objects imported"
                    })
            except Exception as e:
                import_results["failed"].append({
                    "source": filepath,
                    "target": f"{dest_path}/{filename}",
                    "error": str(e)
                })


def create_materials():
    """Create basic UE5 materials for known asset groups."""
    unreal.log("=== Creating Materials ===")

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary

    # Material definitions: name -> {textures, properties}
    material_defs = [
        {
            "name": "M_Asteroid",
            "path": "/Game/Materials/Asteroid",
            "base_color": "/Game/Textures/Asteroid/Meshy_AI_Asteroid_Voyager_0106092234_texture",
            "normal": "/Game/Textures/Asteroid/Meshy_AI_Asteroid_Voyager_0106092234_texture_normal",
            "metallic": "/Game/Textures/Asteroid/Meshy_AI_Asteroid_Voyager_0106092234_texture_metallic",
            "roughness": "/Game/Textures/Asteroid/Meshy_AI_Asteroid_Voyager_0106092234_texture_roughness",
        },
        {
            "name": "M_StylizedRock",
            "path": "/Game/Materials/Rocks",
            "base_color": "/Game/Textures/Rocks/JC_StylizedRocks_basecolor",
            "normal": "/Game/Textures/Rocks/JC_StylizedRocks_normal",
        },
        {
            "name": "M_Shield",
            "path": "/Game/Materials/Shield",
            "base_color": "/Game/Textures/Shield/ShieldDiffuse",
            "normal": "/Game/Textures/Shield/ShieldBump",
        },
        {
            "name": "M_Explosives",
            "path": "/Game/Materials/Explosives",
            "base_color": "/Game/Textures/Explosives/ExplosivesDiffuse",
            "normal": "/Game/Textures/Explosives/ExplosivesNormals",
        },
    ]

    for mat_def in material_defs:
        try:
            # Create material asset
            mat_factory = unreal.MaterialFactoryNew()
            mat = asset_tools.create_asset(
                mat_def["name"],
                mat_def["path"],
                unreal.Material,
                mat_factory
            )

            if not mat:
                continue

            # Create texture sample nodes and connect them
            if "base_color" in mat_def:
                tex = unreal.EditorAssetLibrary.load_asset(mat_def["base_color"])
                if tex:
                    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 0)
                    node.texture = tex
                    mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

            if "normal" in mat_def:
                tex = unreal.EditorAssetLibrary.load_asset(mat_def["normal"])
                if tex:
                    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 200)
                    node.texture = tex
                    node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
                    mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_NORMAL)

            if "metallic" in mat_def:
                tex = unreal.EditorAssetLibrary.load_asset(mat_def["metallic"])
                if tex:
                    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 400)
                    node.texture = tex
                    mel.connect_material_property(node, "R", unreal.MaterialProperty.MP_METALLIC)

            if "roughness" in mat_def:
                tex = unreal.EditorAssetLibrary.load_asset(mat_def["roughness"])
                if tex:
                    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 600)
                    node.texture = tex
                    mel.connect_material_property(node, "R", unreal.MaterialProperty.MP_ROUGHNESS)

            # Compile and save
            unreal.MaterialEditingLibrary.recompile_material(mat)
            unreal.EditorAssetLibrary.save_asset(f"{mat_def['path']}/{mat_def['name']}")

            import_results["success"].append({
                "source": "generated",
                "target": f"{mat_def['path']}/{mat_def['name']}",
                "type": "Material"
            })
            unreal.log(f"  OK: {mat_def['name']}")

        except Exception as e:
            import_results["failed"].append({
                "source": "generated",
                "target": f"{mat_def['path']}/{mat_def['name']}",
                "error": str(e)
            })
            unreal.log_error(f"  ERROR: {mat_def['name']}: {e}")

    # Create per-planet materials for PixelPlanets (each has its own texture)
    pixel_planet_textures = [
        "GG-0001", "GG-0002", "NL-0001", "RP-0002",
        "SE-0002", "SE-0003", "SE-0005", "SE-0006", "SE-0009"
    ]

    for pp_name in pixel_planet_textures:
        try:
            clean = pp_name.replace("-", "_")
            mat = asset_tools.create_asset(
                f"M_{clean}",
                "/Game/Materials/PixelPlanets",
                unreal.Material,
                unreal.MaterialFactoryNew()
            )
            if mat:
                mat.set_editor_property("two_sided", True)

                tex = unreal.EditorAssetLibrary.load_asset(f"/Game/Textures/PixelPlanets/{pp_name}")
                if tex:
                    node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 0)
                    node.texture = tex
                    mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
                    mel.connect_material_property(node, "A", unreal.MaterialProperty.MP_OPACITY)

                mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
                mel.recompile_material(mat)
                unreal.EditorAssetLibrary.save_asset(f"/Game/Materials/PixelPlanets/M_{clean}")

                import_results["success"].append({
                    "source": "generated",
                    "target": f"/Game/Materials/PixelPlanets/M_{clean}",
                    "type": "Material"
                })
        except Exception as e:
            unreal.log_error(f"  ERROR: M_{clean}: {e}")


def create_orbit_ring_material():
    """Create a material for orbit ring visualization."""
    try:
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
        mel = unreal.MaterialEditingLibrary

        mat = asset_tools.create_asset(
            "M_OrbitRing",
            "/Game/Materials/Effects",
            unreal.Material,
            unreal.MaterialFactoryNew()
        )
        if mat:
            mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
            mat.set_editor_property("two_sided", True)

            # Emissive color parameter
            param = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -400, 0)
            param.set_editor_property("parameter_name", "OrbitColor")
            param.set_editor_property("default_value", unreal.LinearColor(0, 1, 1, 1))  # Cyan
            mel.connect_material_property(param, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

            # Opacity parameter
            opacity = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, 200)
            opacity.set_editor_property("parameter_name", "Opacity")
            opacity.set_editor_property("default_value", 0.6)
            mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)

            mel.recompile_material(mat)
            unreal.EditorAssetLibrary.save_asset("/Game/Materials/Effects/M_OrbitRing")
            unreal.log("  OK: M_OrbitRing")
    except Exception as e:
        unreal.log_error(f"  ERROR: M_OrbitRing: {e}")


def create_black_hole_material():
    """Create a stylized black hole material."""
    try:
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
        mel = unreal.MaterialEditingLibrary

        mat = asset_tools.create_asset(
            "M_BlackHole",
            "/Game/Materials/BlackHole",
            unreal.Material,
            unreal.MaterialFactoryNew()
        )
        if mat:
            mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
            mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

            # Fresnel for glow effect
            fresnel = mel.create_material_expression(mat, unreal.MaterialExpressionFresnel, -600, 0)

            # HDR color multiplier
            color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -800, 0)
            color.set_editor_property("parameter_name", "CoreColor")
            color.set_editor_property("default_value", unreal.LinearColor(3.17, 1.93, 7.65, 1.0))

            multiply = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, 0)
            mel.connect_material_expressions(fresnel, "", multiply, "A")
            mel.connect_material_expressions(color, "", multiply, "B")
            mel.connect_material_property(multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

            mel.recompile_material(mat)
            unreal.EditorAssetLibrary.save_asset("/Game/Materials/BlackHole/M_BlackHole")
            unreal.log("  OK: M_BlackHole")
    except Exception as e:
        unreal.log_error(f"  ERROR: M_BlackHole: {e}")


def create_skybox_material():
    """Create a skybox material from the space photo."""
    try:
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
        mel = unreal.MaterialEditingLibrary

        mat = asset_tools.create_asset(
            "M_SpaceSkybox",
            "/Game/Materials/Skybox",
            unreal.Material,
            unreal.MaterialFactoryNew()
        )
        if mat:
            mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_SURFACE)
            mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
            mat.set_editor_property("two_sided", True)

            tex = unreal.EditorAssetLibrary.load_asset("/Game/Textures/Skybox/dario_bronnimann_hNQwIirOseE_unsplash")
            if tex:
                node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 0)
                node.texture = tex
                mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

            mel.recompile_material(mat)
            unreal.EditorAssetLibrary.save_asset("/Game/Materials/Skybox/M_SpaceSkybox")
            unreal.log("  OK: M_SpaceSkybox")
    except Exception as e:
        unreal.log_error(f"  ERROR: M_SpaceSkybox: {e}")


def save_import_report():
    """Save import results to a JSON file."""
    report_path = os.path.join(
        "C:/Users/TPOTMedXR/Documents/UE5/OrbitJump_UE5/Tools",
        "import_report.json"
    )
    os.makedirs(os.path.dirname(report_path), exist_ok=True)

    with open(report_path, "w") as f:
        json.dump(import_results, f, indent=2)

    unreal.log(f"\n=== Import Report ===")
    unreal.log(f"Success: {len(import_results['success'])}")
    unreal.log(f"Failed:  {len(import_results['failed'])}")
    unreal.log(f"Skipped: {len(import_results['skipped'])}")
    unreal.log(f"Report saved to: {report_path}")


def save_all_dirty_packages():
    """Save all modified packages."""
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(
        True,   # bSaveMapPackages
        True    # bSaveContentPackages
    )


# === Main Execution ===
def main():
    unreal.log("=" * 60)
    unreal.log("OrbitJump Asset Import Pipeline")
    unreal.log("=" * 60)

    import_static_meshes()
    import_textures()
    import_audio()
    import_fonts()

    # Create materials
    create_materials()
    create_orbit_ring_material()
    create_black_hole_material()
    create_skybox_material()

    # Save everything
    save_all_dirty_packages()
    save_import_report()

    unreal.log("=" * 60)
    unreal.log("Import pipeline complete!")
    unreal.log("=" * 60)


if __name__ == "__main__":
    main()
# Also run if loaded as a module
main()
