# Uruchamiany przez tools/fetch_people.py wewnątrz Blendera: FBX -> npz (siatki w czterech stopniach, szkielet, ruchy).
import bpy, re, sys, os, numpy as np
from mathutils import Matrix
src, out, jobs = sys.argv[sys.argv.index("--") + 1:][0:3]; jobs = jobs.split(",")
FLIP = Matrix.Rotation(np.pi, 4, "Z")                       # w grze postać patrzy w +y

def load(path):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=path)
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE"); fix = lambda n: re.sub(r"^Bip\d+", "Bip01", n)   # dzieci mają Bip02 itp.
    for b in arm.data.bones:
        if fix(b.name) != b.name: b.name = fix(b.name)
    for o in bpy.data.objects:
        if o.type == "MESH":
            for g in o.vertex_groups:
                if fix(g.name) != g.name: g.name = fix(g.name)
    return arm
def order(arm):                                              # najpierw ciało, potem palce, na końcu twarz: dalekie postacie liczą tylko początek
    rank = lambda n: 1 if "Finger" in n else 0 if any(k in n for k in ("Pelvis", "Spine", "Neck", "Head", "Clavicle", "UpperArm", "Forearm", "Hand", "Thigh", "Calf", "Foot", "Toe")) else 2
    b = [x for x in arm.data.bones if x.name.startswith("Bip01") and not x.name.endswith("Nub")]; seen, res = set(), []
    for r in (0, 1, 2):
        todo = [x for x in b if rank(x.name) == r]
        while todo:
            k = next(i for i, x in enumerate(todo) if x.parent is None or x.parent.name in seen); x = todo.pop(k); seen.add(x.name); res.append(x.name)
    return res
def rigid(m):                                                # bez skali: centymetry z Maksa na metry
    q = m.to_quaternion().normalized(); r = q.to_matrix().to_4x4(); r.translation = m.translation; return r

for job in jobs:
    kind, name = job.split(":"); arm = load(os.path.join(src, name + ".fbx"))
    if kind == "a":
        names = order(arm); rest = [rigid(FLIP @ arm.matrix_world @ arm.data.bones[n].matrix_local) for n in names]; parent = [names.index(arm.data.bones[n].parent.name) if arm.data.bones[n].parent and arm.data.bones[n].parent.name in names else -1 for n in names]
        data = dict(names=np.array(names), parent=np.array(parent, np.int32), rest=np.array([np.array(m) for m in rest], np.float32)); mesh = max((o for o in bpy.data.objects if o.type == "MESH"), key=lambda o: len(o.data.polygons) if "hipoly" in o.name else 0)
        for m in list(mesh.modifiers): mesh.modifiers.remove(m)
        world = FLIP @ mesh.matrix_world; full = len(mesh.data.polygons)
        for lod, want in enumerate((99999, 3200, 1300, 480)):
            o = mesh.copy(); o.data = mesh.data.copy(); bpy.context.collection.objects.link(o); mats = [m.name for m in o.data.materials]
            if want < full: d = o.modifiers.new("d", "DECIMATE"); d.ratio = want / full; d.use_collapse_triangulate = True
            t = o.modifiers.new("t", "TRIANGULATE"); dep = bpy.context.evaluated_depsgraph_get(); e = o.evaluated_get(dep); me = e.to_mesh(preserve_all_data_layers=True, depsgraph=dep); me.calc_normals_split(); uv = me.uv_layers.active.data
            groups = {g.index: g.name for g in o.vertex_groups}; key, V, I = {}, [], []; N = world.to_3x3().normalized()
            skins = []
            for v in me.vertices:                            # cztery najważniejsze kości; brakujące przechodzą na rodzica
                w = {}
                for g in v.groups:
                    n = groups.get(g.group)
                    while n and n not in names: b = arm.data.bones.get(n); n = b.parent.name if b and b.parent else None
                    if n and g.weight > 0: w[names.index(n)] = w.get(names.index(n), 0) + g.weight
                top = sorted(w.items(), key=lambda q: -q[1])[:4] or [(0, 1.)]; s = sum(q[1] for q in top); skins.append(([q[0] for q in top] + [0] * 4)[:4] + ([q[1] / s for q in top] + [0.] * 4)[:4])
            for p in sorted(me.polygons, key=lambda p: "opacity" in mats[p.material_index]):
                mat = mats[p.material_index]; m = 2 if "opacity" in mat else 1 if "head" in mat else 0
                for li in p.loop_indices:
                    l = me.loops[li]; u = uv[li].uv; n = N @ l.normal; k = (l.vertex_index, round(u.x, 4), round(u.y, 4), round(n.x, 2), round(n.y, 2), round(n.z, 2), m)
                    if k not in key: key[k] = len(V); c = world @ me.vertices[l.vertex_index].co; V.append([c.x, c.y, c.z, n.x, n.y, n.z, u.x, 1 - u.y, m] + skins[l.vertex_index])
                    I.append(key[k])
            data[f"v{lod}"] = np.array(V, np.float32); data[f"i{lod}"] = np.array(I, np.uint32); bpy.data.objects.remove(o)
        np.savez(os.path.join(out, name + ".npz"), **data); print("POSTAĆ", name, len(names), "kości", [len(data[f"i{l}"]) // 3 for l in range(4)], "wzrost %.2f" % data["v0"][:, 2].max(), flush=True)
    else:
        names = order(arm); act = max((a for a in bpy.data.actions if "Footsteps" not in a.name and "Helper" not in a.name), key=lambda a: len(a.fcurves)); a, b = map(int, act.frame_range); step = 2; frames = list(range(a, b + 1, step)); quat, root, helper = [], [], []; sc = bpy.context.scene; h = bpy.data.objects.get("MotionExtractionHelper")
        for f in frames:
            sc.frame_set(f); W = {n: rigid(FLIP @ arm.matrix_world @ arm.pose.bones[n].matrix) for n in names}; row = []
            for n in names:
                p = arm.pose.bones[n].parent; L = W[p.name].inverted() @ W[n] if p and p.name in W else W[n]; q = L.to_quaternion(); row.append([q.x, q.y, q.z, q.w])
            quat.append(row); root.append(list(W[names[0]].translation)); helper.append(list((FLIP @ h.matrix_world).translation) if h else [0, 0, 0])
        np.savez(os.path.join(out, name + ".npz"), names=np.array(names), quat=np.array(quat, np.float32), root=np.array(root, np.float32), helper=np.array(helper, np.float32), fps=np.float32(sc.render.fps / step)); r = np.array(root); g = np.array(helper)
        print("RUCH", name, len(frames), "klatek, miednica", r.min(0).round(2), r.max(0).round(2), "droga", (g[-1] - g[0]).round(2), "czas %.2f" % ((b - a) / sc.render.fps), flush=True)
