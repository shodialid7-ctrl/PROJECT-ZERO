"""PROJECT ZERO modular lab. Run only in background, see Docs/Art_Bible.md."""
import sys
from pathlib import Path

import bpy
from mathutils import Vector

# Coordinates in cm. The face with the service markings points towards -Y.
# Each tuple describes material, centre XYZ and full dimensions XYZ.
PALETTE = {
    "Concrete": ((0.21, 0.24, 0.23), 0.0, 0.85),
    "Enamel": ((0.39, 0.49, 0.46), 0.3, 0.38),
    "Steel": ((0.082, 0.107, 0.121), 0.72, 0.40),
    "Rubber": ((0.018, 0.025, 0.027), 0.0, 0.78),
    "Amber": ((0.94, 0.31, 0.038), 0.12, 0.42),
    "Diffuser": ((0.68, 0.89, 0.93), 0.0, 0.26),
}


def modules():
    wall = [("Concrete", 0, 1.5, 160, 400, 17, 320)]
    for x in range(-150, 151, 100):
        wall += [("Enamel", x, -8, 158, 94, 2, 230),
                 ("Steel", x, -8, 298, 94, 2, 30),
                 ("Rubber", x, -8.5, 16, 94, 3, 20)]
    for x in (-198, -100, 0, 100, 198):
        wall.append(("Steel", x, -8.5, 160, 4, 3, 320))
    wall.append(("Amber", -150, -9.5, 196, 94, 1, 4))
    for x in (-177, -169, -161):
        wall.append(("Steel", x, -9.5, 206, 4, 1, 12))
    yield "Wall", wall, [(0, 0, 160, 400, 20, 320)], (-400, 0, 0)

    floor = [("Rubber", 0, 0, -9, 400, 400, 14)]
    for x in (-100, 100):
        for y in (-100, 100):
            floor.append(("Steel", x, y, -1, 198, 198, 2))
    yield "Deck", floor, [(0, 0, -8, 400, 400, 16)], (-400, -210, 0)

    frame = [("Steel", 0, 1, 280, 400, 18, 80),
             ("Enamel", 0, -9, 281, 234, 2, 46)]
    colliders = [(0, 0, 280, 400, 20, 80)]
    for sign in (-1, 1):
        frame += [("Concrete", sign*150, 1, 120, 100, 18, 240),
                  ("Enamel", sign*161, -9, 120, 76, 2, 236),
                  ("Steel", sign*105, -9, 120, 10, 2, 240)]
        for z in (30, 100, 170):
            frame.append(("Amber", sign*116, -9, z, 6, 2, 40))
        colliders.append((sign*150, 0, 120, 100, 20, 240))
    yield "Frame", frame, colliders, (0, 0, 0)

    door = [("Steel", 0, 1, 120, 200, 12, 240)]
    for x in (-49, 49):
        door += [("Enamel", x, -5.5, 120, 90, 1, 204),
                 ("Amber", x, -6.5, 158, 90, 1, 8)]
    for z in (101, 118, 135):
        door.append(("Rubber", -22, -6.5, z, 28, 1, 6))
    yield "Shutter", door, [(0, 0, 120, 200, 14, 240)], (0, 0, 0)

    lamp = [("Steel", 0, 0, -2, 160, 34, 4),
            ("Rubber", 0, 0, -5, 154, 30, 2),
            ("Diffuser", 0, 0, -7.5, 150, 22, 3)]
    for x in (-70, 0, 70):
        lamp.append(("Steel", x, 0, -9.5, 4, 28, 1))
    yield "Lamp", lamp, [(0, 0, -5, 160, 34, 10)], (-400, -210, 320)

    generator = [("Steel", 0, 0, 6, 180, 100, 12),
                 ("Steel", 0, 0, 158, 180, 100, 12),
                 ("Enamel", 0, 0, 82, 174, 82, 140),
                 ("Rubber", -28, -42, 82, 106, 2, 108),
                 ("Steel", 55, -44, 109, 46, 6, 66),
                 ("Diffuser", 55, -48, 124, 34, 2, 18),
                 ("Amber", 55, -48.5, 94, 18, 3, 22)]
    for z in range(38, 130, 10):
        generator.append(("Steel", -28, -45, z, 100, 4, 4))
    for x in (-87, 87):
        for y in (-45, 45):
            generator.append(("Amber", x, y, 82, 6, 8, 140))
    yield "Generator", generator, [(0, 0, 82, 180, 100, 164)], (-490, -130, 0)


def material(label):
    name = "M_Zero_" + label
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    color, metal, rough = PALETTE[label]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    mat.diffuse_color = (*color, 1.0)
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = mat.diffuse_color
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = rough
    if label == "Diffuser":
        shader.inputs["Emission Color"].default_value = mat.diffuse_color
        shader.inputs["Emission Strength"].default_value = 2.5
    return mat


def make_mesh(name, boxes, collision=False):
    vertices, faces, slots = [], [], []
    for label, x, y, z, w, d, h in boxes:
        base = len(vertices)
        vertices.extend(((x + a*w/2)/100, (y + b*d/2)/100, (z + c*h/2)/100)
                        for c in (-1, 1) for a, b in ((-1,-1), (1,-1), (1,1), (-1,1)))
        for quad in ((3,2,1,0), (4,5,6,7), (0,1,5,4), (1,2,6,5), (2,3,7,6), (3,0,4,7)):
            faces.append(tuple(base + i for i in quad))
        if label not in slots:
            slots.append(label)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.select_set(True)
    if collision:
        obj.display_type = 'WIRE'
        obj.hide_render = True
        return obj
    for label in slots:
        mesh.materials.append(material(label))
    for poly in mesh.polygons:
        poly.material_index = slots.index(boxes[poly.index // 6][0])
    bpy.context.view_layer.objects.active = obj
    bevel = obj.modifiers.new("Edge wear", "BEVEL")
    bevel.width = 0.002
    bevel.segments = 1
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(island_margin=0.004, scale_to_bounds=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    return obj


def bounds(obj):
    points = [obj.matrix_world @ Vector(p) for p in obj.bound_box]
    return [fn(axis) for axis in zip(*points) for fn in (min, max)]


def verify(file, expected, slots):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(file), use_anim=False, use_image_search=False)
    meshes = {o.name: o for o in bpy.context.scene.objects if o.type == "MESH"}
    if set(meshes) != set(expected):
        raise ValueError(f"{file.name}: unexpected FBX mesh names {list(meshes)}")
    for name, box in expected.items():
        if max(abs(a-b) for a, b in zip(box, bounds(meshes[name]))) > 0.0001:
            raise ValueError(f"{name}: transform or size changed in FBX")
    data = meshes[file.stem].data
    if not data.uv_layers or set(data.materials.keys()) != slots:
        raise ValueError(f"{file.name}: missing UV or material")
    uv = data.uv_layers.active.data
    if not data.loop_triangles or any(not -0.00001 <= v <= 1.00001 for p in uv for v in p.uv):
        raise ValueError(f"{file.name}: empty mesh or UV outside the atlas")
    for tri in data.loop_triangles:
        a, b, c = (uv[i].uv for i in tri.loops)
        if tri.area <= 0 or abs((b-a).cross(c-a)) < 1e-13:
            raise ValueError(f"{file.name}: collapsed triangle in mesh or UV")
    print(f"PASS {file.name}: {len(data.loop_triangles)} triangles, UBX={len(meshes)-1}, UV and materials")


def main():
    if not bpy.app.background or "--" not in sys.argv or len(sys.argv[sys.argv.index("--")+1:]) != 1:
        raise RuntimeError("Usage: blender -b --factory-startup --python-exit-code 1 --python ArtSource/GenerateKit.py -- OUTPUT")
    out = Path(sys.argv[-1]).resolve()
    if out.is_relative_to(Path(__file__).resolve().parents[1]):
        raise ValueError("Use an output directory outside the repository")
    out.mkdir(parents=True, exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = 'METRIC'
    jobs = []
    for label, parts, boxes, position in modules():
        name = "SM_Zero_" + label
        bpy.ops.object.select_all(action='DESELECT')
        model = make_mesh(name, parts)
        group = [model]
        for i, box in enumerate(boxes):
            group.append(make_mesh(f"UBX_{name}_{i:02d}", [(None, *box)], collision=True))
        bpy.context.view_layer.update()
        file = out / (name + ".fbx")
        jobs.append((file, {o.name: bounds(o) for o in group}, set(model.data.materials.keys())))
        bpy.ops.export_scene.fbx(filepath=str(file), use_selection=True, object_types={'MESH'},
                                 axis_forward='-Y', axis_up='Z', apply_unit_scale=True,
                                 apply_scale_options='FBX_SCALE_UNITS', use_triangles=True, bake_anim=False)
        # The assembled .blend is for inspection only. Every FBX was written at the origin.
        for obj in group:
            obj.location = Vector(position) / 100
            if obj != model:
                obj.hide_set(True)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / "ZeroKit.blend"))
    for job in jobs:
        verify(*job)
    print(f"PASS {len(jobs)} Blender FBX round trips")


if __name__ == "__main__":
    main()
