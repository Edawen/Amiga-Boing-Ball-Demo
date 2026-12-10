# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
"""Rebuild the static Amiga Boing v0.2.0 scene.

Edward Teach Computing — Copyright © 2026 Edward Teach Computing.
All rights reserved.

The guarded entry point validates the active level and all required components
before changing project-owned assets. The ball remains static; animation,
gravity, and collision belong to v0.3.0.
"""

try:
    import unreal
except ModuleNotFoundError as error:
    if error.name != "unreal":
        raise
    unreal = None

from pathlib import Path
import runpy


LEVEL_PATH = "/Game/Boing/Maps/L_Boing"
GRID_MATERIAL_PATH = "/Game/Boing/Materials/M_RoomGrid"
BALL_MATERIAL_PATH = "/Game/Boing/Materials/M_BoingBall_Checkerboard"
BALL_MESH_PATH = "/Game/Boing/Meshes/SM_BoingBall_UV128"
ROOM_LABELS = ("Floor", "Ceiling", "BackWall", "LeftWall", "RightWall")
BALL_LABEL = "BoingBall"
GRID_DIVISIONS = 20.0
BALL_DIVISIONS = 12.0
BALL_DIAMETER_CM = 243.84


def validate_divisions(value):
    """Require positive even integer divisions for stable seams and poles."""
    integer = int(value)
    if integer != value or integer < 2 or integer % 2:
        raise ValueError("Checker divisions must be a positive even integer")
    return integer


def grid_spacing(room_dimension_cm=1219.2, divisions=20):
    """Return the physical spacing represented by one procedural grid cell."""
    if divisions <= 0:
        raise ValueError("Grid divisions must be positive")
    return room_dimension_cm / divisions


def grid_boundary_distance(uv, divisions=20):
    """Return normalized distance from a UV sample to the nearest cell edge."""
    if divisions <= 0:
        raise ValueError("Grid divisions must be positive")
    p = (float(uv[0]) * divisions, float(uv[1]) * divisions)
    f = (p[0] % 1.0, p[1] % 1.0)
    return min(f[0], 1.0 - f[0], f[1], 1.0 - f[1])


def checker_parity(longitude_index, latitude_index):
    """Return alternating cell parity with seam-safe integer arithmetic."""
    return (int(longitude_index) + int(latitude_index)) % 2


def require_asset(path):
    """Load a project asset and fail before dependent changes."""
    asset = unreal.load_asset(path)
    if not asset:
        raise RuntimeError("Required asset is missing: " + path)
    return asset


def actors_by_label():
    """Index actors and reject duplicate labels before any asset mutation."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    indexed = {}
    duplicates = []
    for actor in actors:
        label = actor.get_actor_label()
        if label in indexed:
            duplicates.append(label)
        indexed[label] = actor
    if duplicates:
        raise RuntimeError("Duplicate actor labels: " + ", ".join(sorted(set(duplicates))))
    return indexed


def require_component(actor, component_class, label):
    """Return a required component with an actionable error."""
    component = actor.get_component_by_class(component_class)
    if not component:
        raise RuntimeError(f"{label} is missing {component_class.__name__}")
    return component


def connect_or_fail(library, source, source_pin, target, target_pin):
    """Connect material graph nodes and fail if Unreal rejects the connection."""
    if not library.connect_material_expressions(source, source_pin, target, target_pin):
        raise RuntimeError(f"Material connection failed: {source_pin} -> {target_pin}")


def save_or_fail(path):
    """Persist a project asset and verify that Unreal reports success."""
    if not unreal.EditorAssetLibrary.save_asset(path):
        raise RuntimeError("Asset save failed: " + path)


def make_scalar(library, material, name, value, x, y):
    """Create a named scalar parameter for educational material inspection."""
    node = library.create_material_expression(material, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


def make_vector(library, material, name, color, x, y):
    """Create a named vector parameter with a configurable default color."""
    node = library.create_material_expression(material, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", color)
    return node


def build_grid_material(material):
    """Project a matte world-space grid at 60.96 cm intervals."""
    library = unreal.MaterialEditingLibrary
    library.delete_all_material_expressions(material)
    position = library.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -700, 0)
    normal = library.create_material_expression(material, unreal.MaterialExpressionPixelNormalWS, -700, 90)
    color = make_vector(library, material, "GridColor", unreal.LinearColor(0.15, 0.15, 0.15, 1), -700, 180)
    width = make_scalar(library, material, "GridLineWidth", 0.038, -700, 340)
    roughness = make_scalar(library, material, "Roughness", 0.95, -700, 440)
    specular = make_scalar(library, material, "Specular", 0.08, -700, 540)
    grid = library.create_material_expression(material, unreal.MaterialExpressionCustom, -350, 0)
    grid.set_editor_property("description", "20 divisions across 1219.2 cm = 60.96 cm")
    grid.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for name in ("Position", "Normal", "LineColor", "LineWidth"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", name)
        inputs.append(item)
    grid.set_editor_property("inputs", inputs)
    # World coordinates keep the spacing independent of cube UV packing.
    grid.set_editor_property("code", """
float3 p = Position / 60.96;
float3 f = frac(p);
float3 edge = min(f, 1.0 - f);
float3 aa = max(0.5 * fwidth(p), 0.0001);
float3 lines = (1.0 - smoothstep(LineWidth - aa, LineWidth + aa, edge))
             * (1.0 - step(0.5, abs(Normal)));
return lerp(float3(0.78, 0.78, 0.78), LineColor,
            max(lines.x, max(lines.y, lines.z)));
""")
    connect_or_fail(library, position, "", grid, "Position")
    connect_or_fail(library, normal, "", grid, "Normal")
    connect_or_fail(library, color, "", grid, "LineColor")
    connect_or_fail(library, width, "", grid, "LineWidth")
    if not library.connect_material_property(grid, "", unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("Grid output connection failed")
    if not library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError("Grid roughness connection failed")
    if not library.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR):
        raise RuntimeError("Grid specular connection failed")
    library.recompile_material(material)
    save_or_fail(GRID_MATERIAL_PATH)


def build_checkerboard_material(material):
    """Build a seam-safe object-relative spherical checkerboard from UVs.

    Unreal sphere UVs provide longitude in U and pole-to-pole latitude in V.
    The default 12 longitude cells and six latitude bands alternate. The
    shader rounds overrides to an even longitude count from 2 to 64. Signed
    per-axis waves vanish at edges so their product gives a half-color blend.
    """
    library = unreal.MaterialEditingLibrary
    library.delete_all_material_expressions(material)
    uv = library.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -800, 0)
    red = make_vector(library, material, "RedColor", unreal.LinearColor(0.38, 0.006, 0.008, 1), -800, 170)
    white = make_vector(library, material, "WhiteColor", unreal.LinearColor(0.92, 0.92, 0.88, 1), -800, 340)
    divisions = make_scalar(library, material, "CheckerDivisions", validate_divisions(BALL_DIVISIONS), -800, 510)
    specular = make_scalar(library, material, "Specular", 0.12, -800, 850)
    roughness = make_scalar(library, material, "Roughness", 0.58, -800, 680)
    checker = library.create_material_expression(material, unreal.MaterialExpressionCustom, -400, 0)
    checker.set_editor_property("description", "Object-relative red and white spherical checkerboard")
    checker.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for name in ("UV", "RedColor", "WhiteColor", "Divisions"):
        item = unreal.CustomInput()
        item.set_editor_property("input_name", name)
        inputs.append(item)
    checker.set_editor_property("inputs", inputs)
    checker.set_editor_property("code", """
float bands = clamp(floor(Divisions * 0.5 + 0.5), 1.0, 32.0);
float2 p = UV * float2(2.0 * bands, bands);
float2 f = frac(p);
float2 aa = max(min(0.5 * fwidth(p), 0.5), 0.0001);
float2 distanceToEdge = min(f, 1.0 - f);
float2 signOfCell = 1.0 - 2.0 * frac(0.5 * floor(p)) * 2.0;
float2 wave = signOfCell * smoothstep(0.0, aa, distanceToEdge);
return lerp(RedColor, WhiteColor, 0.5 - 0.5 * wave.x * wave.y);
""")
    connect_or_fail(library, uv, "", checker, "UV")
    connect_or_fail(library, red, "", checker, "RedColor")
    connect_or_fail(library, white, "", checker, "WhiteColor")
    connect_or_fail(library, divisions, "", checker, "Divisions")
    if not library.connect_material_property(checker, "", unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("Checkerboard base-color connection failed")
    if not library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError("Checkerboard roughness connection failed")
    if not library.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR):
        raise RuntimeError("Checkerboard specular connection failed")
    library.recompile_material(material)
    save_or_fail(BALL_MATERIAL_PATH)


def configure_scene(actors, grid_material, ball_material, ball_mesh):
    """Assign mesh, materials, lighting and camera settings to Boing actors."""
    for label in ROOM_LABELS:
        mesh = require_component(actors[label], unreal.StaticMeshComponent, label)
        mesh.set_material(0, grid_material)
    old = actors.get("TemporarySphere")
    ball = actors.get(BALL_LABEL) or old
    if not ball:
        raise RuntimeError("Missing TemporarySphere/BoingBall actor")
    if old and ball is old:
        old.set_actor_label(BALL_LABEL)
    mesh = require_component(ball, unreal.StaticMeshComponent, BALL_LABEL)
    mesh.set_editor_property("static_mesh", ball_mesh)
    mesh.set_material(0, ball_material)
    mesh.set_simulate_physics(False)
    ball.set_actor_enable_collision(False)
    ball.set_actor_location(unreal.Vector(0, 0, 400), False, True)
    diameter = 2.0 * ball_mesh.get_bounds().sphere_radius
    scale = BALL_DIAMETER_CM / diameter
    ball.set_actor_scale3d(unreal.Vector(scale, scale, scale))
    for label, intensity, width, height in (("KeyAreaLight", 5600.0, 700.0, 600.0), ("FillAreaLight", 3600.0, 800.0, 650.0)):
        light = require_component(actors[label], unreal.RectLightComponent, label)
        light.set_editor_property("intensity", intensity)
        light.set_editor_property("attenuation_radius", 2800.0)
        light.set_editor_property("source_width", width)
        light.set_editor_property("source_height", height)
        light.set_editor_property("light_color", unreal.Color(255, 255, 255, 255))
        light.set_editor_property("cast_shadows", label == "KeyAreaLight")
    sky = require_component(actors["SkyLight"], unreal.SkyLightComponent, "SkyLight")
    sky.set_editor_property("intensity", 0.9)
    fill = actors["FillAreaLight"]
    fill.set_actor_location(unreal.Vector(0, -520, 800), False, True)
    fill.set_actor_rotation(unreal.Rotator(pitch=-12, yaw=90, roll=0), True)
    volume = actors["BoingPostProcess"]
    settings = volume.get_editor_property("settings")
    for name, value in (
        ("vignette_intensity", 0.0),
        ("film_grain_intensity", 0.0),
        ("lumen_final_gather_quality", 3.0),
        ("lumen_scene_lighting_quality", 2.0),
    ):
        settings.set_editor_property("override_" + name, True)
        settings.set_editor_property(name, value)
    volume.set_editor_property("settings", settings)
    camera = actors["BoingCamera"]
    camera.set_editor_property("auto_activate_for_player", unreal.AutoReceiveInput.PLAYER0)
    component = require_component(camera, unreal.CineCameraComponent, "BoingCamera")
    component.set_editor_property("current_focal_length", 18.0)
    component.set_editor_property("constrain_aspect_ratio", True)
    component.set_editor_property("aspect_ratio", 16.0 / 9.0)


def reconstruct_empty_level():
    """Populate an explicitly selected, empty Boing map with the required assets.

    Use a disposable project copy. The map must already exist at LEVEL_PATH.
    Engine cubes supply the room, and the procedural importer supplies the ball.
    """
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_path_name().split(".")[0] != LEVEL_PATH:
        raise RuntimeError("Refusing to edit another level: " + world.get_path_name())
    existing = actors_by_label()
    allowed = (unreal.WorldSettings, unreal.LevelScriptActor)
    if any(not isinstance(actor, allowed) for actor in existing.values()):
        raise RuntimeError("Reconstruction requires an empty Boing map")
    cube = require_asset("/Engine/BasicShapes/Cube")
    if not isinstance(cube, unreal.StaticMesh):
        raise RuntimeError("Reconstruction requires a valid Engine cube mesh")
    library = unreal.EditorAssetLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    for path, kind in ((GRID_MATERIAL_PATH, unreal.Material),
                       (BALL_MATERIAL_PATH, unreal.Material), (BALL_MESH_PATH, unreal.StaticMesh)):
        if library.does_asset_exist(path) and not isinstance(require_asset(path), kind):
            raise RuntimeError("Unexpected asset type at " + path)
    for path in (GRID_MATERIAL_PATH, BALL_MATERIAL_PATH):
        if not library.does_asset_exist(path):
            directory, name = path.rsplit("/", 1)
            if not asset_tools.create_asset(name, directory, unreal.Material, unreal.MaterialFactoryNew()):
                raise RuntimeError("Unable to create " + path)
    if not library.does_asset_exist(BALL_MESH_PATH):
        project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
        importer = runpy.run_path(str(project / "tools" / "import_boing_sphere.py"))
        importer["import_sphere"](BALL_MESH_PATH)

    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    def spawn(label, actor_class, location, pitch=0, yaw=0):
        """Spawn and label one actor in the guarded active map."""
        actor = subsystem.spawn_actor_from_class(
            actor_class, unreal.Vector(*location), unreal.Rotator(pitch=pitch, yaw=yaw, roll=0)
        )
        if not actor:
            raise RuntimeError("Unable to spawn " + label)
        actor.set_actor_label(label)
        return actor

    half = 609.6
    side = 2 * half / 100
    thin = 0.02
    for label, location, scale in (
        ("Floor", (0, 0, -1), (side, side, thin)),
        ("Ceiling", (0, 0, 2 * half + 1), (side, side, thin)),
        ("BackWall", (0, half + 1, half), (side, thin, side)),
        ("LeftWall", (-half - 1, 0, half), (thin, side, side)),
        ("RightWall", (half + 1, 0, half), (thin, side, side)),
    ):
        actor = spawn(label, unreal.StaticMeshActor, location)
        require_component(actor, unreal.StaticMeshComponent, label).set_static_mesh(cube)
        actor.set_actor_scale3d(unreal.Vector(*scale))
    spawn(BALL_LABEL, unreal.StaticMeshActor, (0, 0, 400))
    spawn("BoingCamera", unreal.CineCameraActor, (0, -1300, 650), -6, 90)
    spawn("BoingPlayerStart", unreal.PlayerStart, (0, -1300, 650), -6, 90)
    spawn("KeyAreaLight", unreal.RectLight, (0, -240, 1010), -35, 90)
    spawn("FillAreaLight", unreal.RectLight, (0, -520, 800), -12, 90)
    spawn("SkyLight", unreal.SkyLight, (0, 0, 900))
    volume = spawn("BoingPostProcess", unreal.PostProcessVolume, (0, 0, 0))
    volume.set_editor_property("unbound", True)
    main()
    if not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level():
        raise RuntimeError("Unable to save reconstructed Boing level")


def main():
    """Guard level scope, validate dependencies, then rebuild Boing content."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if world.get_path_name().split(".")[0] != LEVEL_PATH:
        raise RuntimeError("Refusing to edit another level: " + world.get_path_name())
    actors = actors_by_label()
    required = set(ROOM_LABELS) | {"KeyAreaLight", "FillAreaLight", "SkyLight", "BoingCamera", "BoingPostProcess"}
    missing = required - set(actors)
    if missing:
        raise RuntimeError("Missing scene actors: " + ", ".join(sorted(missing)))
    ball = actors.get(BALL_LABEL) or actors.get("TemporarySphere")
    if ball is None:
        raise RuntimeError("Missing BoingBall or TemporarySphere")
    require_component(ball, unreal.StaticMeshComponent, BALL_LABEL)
    for label in ROOM_LABELS:
        component = require_component(actors[label], unreal.StaticMeshComponent, label)
        if component.get_editor_property("static_mesh") is None:
            raise RuntimeError("Missing room mesh: " + label)
    for label in ("KeyAreaLight", "FillAreaLight"):
        require_component(actors[label], unreal.RectLightComponent, label)
    require_component(actors["SkyLight"], unreal.SkyLightComponent, "SkyLight")
    require_component(actors["BoingCamera"], unreal.CineCameraComponent, "BoingCamera")
    if not isinstance(actors["BoingPostProcess"], unreal.PostProcessVolume):
        raise RuntimeError("BoingPostProcess must be a PostProcessVolume")
    grid = require_asset(GRID_MATERIAL_PATH)
    checker = require_asset(BALL_MATERIAL_PATH)
    mesh = require_asset(BALL_MESH_PATH)
    if not isinstance(grid, unreal.Material) or not isinstance(checker, unreal.Material):
        raise RuntimeError("Expected editable base materials")
    if not isinstance(mesh, unreal.StaticMesh) or mesh.get_bounds().sphere_radius <= 0:
        raise RuntimeError("Expected a nonempty ball static mesh")
    build_grid_material(grid)
    build_checkerboard_material(checker)
    configure_scene(actors, grid, checker, mesh)
    print("Configured", LEVEL_PATH, "for v0.2.0")


if __name__ == "__main__":
    main()
