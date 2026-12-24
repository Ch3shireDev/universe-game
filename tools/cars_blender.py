# Uruchamiany przez tools/fetch_cars.py wewnątrz Blendera: OBJ -> npz w metrach, przód w +x, koła na z = 0.
import bpy, sys, os, numpy as np
src, out = sys.argv[sys.argv.index("--") + 1:][:2]
for name, path, length in (("hatchback", "Hatchback/meshes/hatchback.obj", 4.05), ("prius", "Prius_Hybrid/meshes/Hybrid.obj", 4.50), ("suv", "SUV/meshes/suv.obj", 4.80)):
    bpy.ops.wm.read_factory_settings(use_empty=True); f = os.path.join(src, path); bpy.ops.wm.obj_import(filepath=f, forward_axis="Y", up_axis="Z"); V, tri = [], []
    dep = bpy.context.evaluated_depsgraph_get()
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        if "nterior" in o.name: continue
        for p in o.data.polygons: p.use_smooth = True
        o.data.use_auto_smooth = True; o.data.auto_smooth_angle = np.radians(42)
        if o.data.has_custom_normals: bpy.context.view_layer.objects.active = o; bpy.ops.mesh.customdata_custom_splitnormals_clear()
        w = o.modifiers.new("w", "WELD"); w.merge_threshold = 1e-4; b = o.modifiers.new("b", "BEVEL"); b.width = .018 * max(o.dimensions) / 4.3; b.segments = 2; b.limit_method = "ANGLE"; b.angle_limit = np.radians(24); b.harden_normals = True; b.loop_slide = True; o.modifiers.new("t", "TRIANGULATE"); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = e.to_mesh(); me.calc_normals_split(); uv = me.uv_layers.active.data; N = o.matrix_world.to_3x3().normalized()
        for p in me.polygons:
            m = o.data.materials[p.material_index].name.lower() if o.data.materials else ""
            if "interior" in m: continue
            for li in p.loop_indices: l = me.loops[li]; c = o.matrix_world @ me.vertices[l.vertex_index].co; n = N @ l.normal; u = uv[li].uv; V.append([c.x, c.y, c.z, n.x, n.y, n.z, u.x, 1 - u.y, 2. if "window" in m else float("wheel" in m)])
    V = np.array(V, np.float32); size = V[:, :3].max(0) - V[:, :3].min(0); long = int(np.argmax(size[:2])); P, M = V[:, :3].copy(), V[:, 3:6].copy()
    if long == 1: V[:, 0], V[:, 1], V[:, 3], V[:, 4] = P[:, 1], -P[:, 0], M[:, 1], -M[:, 0]
    k = length / size[:2].max(); V[:, :3] *= k; lo, hi = V[:, :3].min(0), V[:, :3].max(0); V[:, 0] -= (lo[0] + hi[0]) / 2; V[:, 1] -= (lo[1] + hi[1]) / 2; V[:, 2] -= lo[2]
    # Przód: maska jest niższa niż tył kabiny. Szyba i dach są bliżej tyłu.
    top = V[V[:, 2] > .8 * V[:, 2].max()][:, 0].mean()
    if top > 0: V[:, [0, 1, 3, 4]] *= -1
    np.savez(os.path.join(out, name + ".npz"), v=V); print("AUTO", name, len(V) // 3, "trójkątów", (hi - lo).round(2), "dach w", round(float(top), 2), "UV", V[:, 6:8].min(0).round(2), V[:, 6:8].max(0).round(2), flush=True)
