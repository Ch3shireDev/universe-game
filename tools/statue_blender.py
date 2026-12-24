# Uruchamiany przez tools/make_statue.py wewnątrz Blendera: Syrenka z Rynku według zdjęć. Ciało z Microsoft Rocketbox (MIT) ustawione w pozie,
# uda i ogon w łuskach oraz fale liczone wzorem, wszystko zlane w jedną bryłę (voxel remesh) i wygładzone.
import bpy, sys, math, numpy as np
from mathutils import Vector, Matrix, Quaternion
src, out, shot = (sys.argv[sys.argv.index("--") + 1:] + [""])[:3]
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=src); arm = next(o for o in bpy.data.objects if o.type == "ARMATURE"); body = next(o for o in bpy.data.objects if o.type == "MESH"); up = Vector((0, 0, 1))
W = lambda n: arm.matrix_world @ arm.pose.bones["Bip01 " + n].head
L = (W("L UpperArm") - W("R UpperArm")).normalized(); L.z = 0; L.normalize(); F = L.cross(up) if (W("L Toe0") - W("L Foot")).dot(L.cross(up)) > 0 else -L.cross(up)   # L: jej lewa strona, F: przód
D = lambda l, f, u: (L * l + F * f + up * u).normalized()
def turn(bone, q):   # obrót kości w osiach świata wokół jej początku
    p = arm.pose.bones["Bip01 " + bone]; m = arm.matrix_world @ p.matrix; h = m.translation.copy(); p.matrix = arm.matrix_world.inverted() @ (Matrix.Translation(h) @ q.to_matrix().to_4x4() @ Matrix.Translation(-h) @ m); bpy.context.view_layer.update()
def aim(bone, child, d): turn(bone, (W(child) - W(bone)).normalized().rotation_difference(d))
turn("Spine1", Quaternion(L, math.radians(-4))); turn("Spine2", Quaternion(up, math.radians(8)))
aim("R UpperArm", "R Forearm", D(-.96, .10, .10)); aim("R Forearm", "R Hand", D(.03, .12, 1)); aim("L UpperArm", "L Forearm", D(.62, .30, -.62)); aim("L Forearm", "L Hand", D(.05, .72, .66)); turn("Head", Quaternion(up, math.radians(38))); turn("Neck", Quaternion(up, math.radians(10)))
aim("L Thigh", "L Calf", D(.50, .62, -.72)); aim("R Thigh", "R Calf", D(-.50, .62, -.72))
def fist(side, axis):
    for f in range(5):
        for k, a in ((str(f), 42 if f else 20), (str(f) + "1", 80 if f else 30), (str(f) + "2", 62 if f else 30)):
            turn(f"{side} Finger{k}", Quaternion(axis, math.radians(a)))
arm.pose.bones["Bip01 Head"].scale = (1.13, 1.13, 1.13); bpy.context.view_layer.update()
fist("R", (W("R Hand") - W("R Forearm")).normalized().cross(D(.2, 1, 0)).normalized() * -1); fist("L", (W("L Hand") - W("L Forearm")).normalized().cross(D(1, -.3, 0)).normalized())
hips, hand, shield, head = (W("L Thigh") + W("R Thigh")) / 2, W("R Finger2"), W("L Hand") * .45 + W("L Forearm") * .55, W("Head"); knee = {s: W(f"{s} Calf") for s in "LR"}; hip = {s: W(f"{s} Thigh") for s in "LR"}
names = {g.index: g.name for g in body.vertex_groups}; drop = [v.index for v in body.data.vertices if max(((g.weight, names[g.group]) for g in v.groups), default=(0, ""))[1].split(" ")[-1] in ("Calf", "Foot", "Toe0", "Toe0Nub")]
dep = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(body.evaluated_get(dep)); me.transform(body.matrix_world); me.materials.clear(); parts = [bpy.data.objects.new("cialo", me)]; bpy.context.collection.objects.link(parts[0])
import bmesh
bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[bm.verts[i] for i in drop], context="VERTS"); bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary], sides=0); bm.to_mesh(me); bm.free()
def add(name, v, f): m = bpy.data.meshes.new(name); m.from_pydata([tuple(p) for p in v], [], f); m.update(); o = bpy.data.objects.new(name, m); bpy.context.collection.objects.link(o); parts.append(o); return o
def grid(P, closed): n, m = P.shape[:2]; f = [(i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j) for i in range(n - 1) for j in range(m if closed else m - 1)]; return P.reshape(-1, 3), f
noise = lambda x, y, s=0: math.sin(x * 1.9 + s + 1.7 * math.sin(y * 1.3 + s)) * .5 + math.sin(y * 3.1 - x * 2.3 + s * 2) * .3 + math.sin(x * 6.7 + y * 5.1 + s) * .2
def limb(name, pts, rad, around, rows, depth, n=150, m=96):   # rura wzdłuż krzywej z łuskami zachodzącymi jak dachówki
    p = [Vector(q) for q in pts]; P = np.zeros((n + 2, m, 3)); a = None
    def cr(t): i = min(int(t), len(p) - 2); u = t - i; q = [p[max(i - 1, 0)], p[i], p[i + 1], p[min(i + 2, len(p) - 1)]]; r = [rad[max(i - 1, 0)], rad[i], rad[i + 1], rad[min(i + 2, len(p) - 1)]]; w = (-.5 * u + u * u - .5 * u ** 3, 1 - 2.5 * u * u + 1.5 * u ** 3, .5 * u + 2 * u * u - 1.5 * u ** 3, -.5 * u * u + .5 * u ** 3); return sum((q[k] * w[k] for k in range(4)), Vector()), max(sum(r[k] * w[k] for k in range(4)), .004)
    for i in range(n):
        t = i / (n - 1) * (len(p) - 1); c, r = cr(t); d = (cr(min(t + .02, len(p) - 1.0001))[0] - cr(max(t - .02, 0))[0]).normalized(); a = (a - d * a.dot(d)).normalized() if a else d.orthogonal().normalized(); b = d.cross(a)
        for j in range(m):
            s = j / m; v = i / (n - 1) * rows; row = math.floor(v); x = (s * around + .5 * (row & 1)) % 1 - .5; y = v - row; tip = max(0, 1 - abs(x) * 2) ** .55; k = depth * (.10 + .90 * y) if y < .20 + .78 * tip else depth * .06; e = r + k; P[i + 1, j] = c + (a * math.cos(s * 2 * math.pi) + b * math.sin(s * 2 * math.pi)) * e
    P[0] = P[1].mean(0); P[-1] = P[-2].mean(0); return add(name, *grid(P, True))
z0 = min(knee["L"].z, knee["R"].z) - .36; O = Vector((hips.x, hips.y, z0)); at = lambda l, f, u: O + L * l + F * f + up * u
for s, k in (("L", 1), ("R", -1)):
    d = (knee[s] - hip[s]).normalized(); limb("udo" + s, [hip[s] + d * .13, hip[s] + d * .26, knee[s] - d * .02, knee[s] + d * .04 - up * .10, knee[s] - F * .06 - up * .30], [.080, .104, .112, .112, .15], 9, 7.5, .034, 220, 144)
limb("ogon", [at(-.02, -.08, .40), at(-.16, -.26, .30), at(-.40, -.34, .30), at(-.52, -.16, .46), at(-.42, .02, .62), at(-.33, -.08, .70), at(-.36, -.24, .66)], [.13, .135, .125, .108, .085, .058, .030], 10, 21, .030, 320, 144)
fin = at(-.36, -.24, .66); P = np.zeros((14, 28, 3))
for i in range(14):
    for j in range(28): u, v = i / 13, j / 27 * 2 - 1; q = fin + (up * (.03 + .15 * u) + L * (v * .13 * (.3 + u) - .06 * u) + F * (-.12 * u + .03 * math.sin(v * 14) * u)); P[i, j] = q
o = add("pletwa", *grid(P, False)); m = o.modifiers.new("s", "SOLIDIFY"); m.thickness = .03
# Fale: kopiec, którego grzbiety spływają od ud ku rogom płyty.
P = np.zeros((90, 150, 3))
for i in range(90):
    for j in range(150):
        a, q = j / 150 * 2 * math.pi, i / 89; edge = min(1 / max(abs(math.cos(a)), 1e-3), 1 / max(abs(math.sin(a)), 1e-3)); r = q * (.80 + .16 * (edge - 1)) * min(edge, 1.30); x, y = math.cos(a) * r, math.sin(a) * r
        h = .56 * max(0, 1 - q) ** 1.7 + .075 * q * (1 - q) * 4 * (.5 + .5 * math.sin(a * 7 + 5 * q + 1.5 * math.sin(a * 3))) + .030 * noise(x * 7, y * 7, 1) + .016 * noise(x * 17, y * 15, 4) + .05 * math.exp(-((q - .80) / .09) ** 2) * (.4 + .6 * math.sin(a * 11 + 2)) ; P[i, j] = at(x * .80, y * .80, max(h, .0) - (.10 if i == 89 else 0))
add("fale", *grid(P, True)); b = [at(x * .78, y * .78, z) for z in (-.16, .02) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; add("spod", b, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)])
# Tarcza na lewym przedramieniu: wypukła, z rantem i guzem.
nrm = D(.90, .32, -.28); e1 = nrm.orthogonal().normalized(); e2 = nrm.cross(e1); c = shield + nrm * .062; prof = [(0, .075), (.05, .072), (.065, .045), (.12, .040), (.20, .026), (.255, .010), (.27, .020), (.295, .020), (.30, -.008), (.28, -.020), (.15, .008), (0, .018)]
add("tarcza", *grid(np.array([[c + (e1 * math.cos(j / 64 * 2 * math.pi) + e2 * math.sin(j / 64 * 2 * math.pi)) * max(r, 1e-4) + nrm * h for j in range(64)] for r, h in prof]), True))
# Włosy: fale nad czołem i węzeł z tyłu głowy.
back = -(Quaternion(up, math.radians(48)) @ F); top = head + up * .115
for k in range(26): a = k * 2.4; r = .062 * math.sqrt(k / 26); c = top + back * .115 - up * .03 + back * (.045 * math.cos(k)) + back.cross(up) * (r * math.cos(a)) + up * (r * math.sin(a) - .02); limb(f"wezel{k}", [c, c + back * .02 - up * .02, c + back * .015 - up * .055], [.017, .021, .010], 3, 3, .003)
side = back.cross(up)
for k in range(15):
    a = (k / 14 - .5) * 2.5; b0 = top - back * .055 + side * math.sin(a) * .075 + up * (.045 * math.cos(a)); limb(f"pasmo{k}", [b0, top + side * math.sin(a) * .092 + up * (.075 * math.cos(a) + .006), top + back * .075 + side * math.sin(a) * .060 + up * .030 * math.cos(a)], [.013, .017, .013], 3, 5, .003)
bpy.ops.object.select_all(action="DESELECT"); [o.select_set(True) for o in parts]; bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.convert(target="MESH"); bpy.ops.object.join(); body2 = bpy.context.view_layer.objects.active
m = body2.modifiers.new("r", "REMESH"); m.mode = "VOXEL"; m.voxel_size = .0068; m = body2.modifiers.new("s", "SMOOTH"); m.factor = .4; m.iterations = 1; full = len(body2.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.polygons); m = body2.modifiers.new("d", "DECIMATE"); m.ratio = 62000 / (full * 2)
# Szabla osobno, bo cienkiego ostrza siatka przestrzenna nie utrzyma: lekko zakrzywiona, z jelcem i kabłąkiem.
g = D(.97, .16, .02); flat = up; w = g.cross(flat).normalized(); base = hand + (W("R Hand") - hand) * .12; secs = []
for i in range(25): t = i / 24; c = base + g * (.075 + .74 * t) + up * (-.045 * t * t + .02 * math.sin(t * 3)); h = .024 * (1 - .15 * t) * (1 if t < .82 else max(.05, (1 - t) / .18)); secs.append([c + up * h, c + w * .0055, c - up * h, c - w * .0055])
sabre = add("szabla", *grid(np.array(secs), True)); parts.pop(); grip = limb("rekojesc", [base - g * .095, base, base + g * .075], [.016, .013, .015], 6, 8, .002, 24, 14); parts.pop(); guard = limb("jelec", [base + g * .072 - up * .075, base + g * .078, base + g * .072 + up * .062], [.012, .010, .012], 4, 4, .001, 12, 10); parts.pop(); knuckle = limb("kablak", [base + g * .072 - up * .070, base + F * .035 - up * .070 + g * .01, base - g * .095 - up * .015], [.007, .007, .007], 4, 4, .001, 12, 8); parts.pop()
V, N = [], []; dep = bpy.context.evaluated_depsgraph_get()
for o in (body2, sabre, grip, guard, knuckle):
    e = o.evaluated_get(dep); me = e.to_mesh(); [setattr(p, "use_smooth", True) for p in me.polygons]
    if o == sabre: me.use_auto_smooth = True; me.auto_smooth_angle = .7
    me.calc_normals_split(); me.calc_loop_triangles()
    for t in me.loop_triangles:
        for k, li in enumerate(t.loops): V.append(me.vertices[me.loops[li].vertex_index].co.copy()); N.append(Vector(t.split_normals[k]) if o != body2 else me.vertices[me.loops[li].vertex_index].normal.copy())
M = np.array([[tuple(F), tuple(L), tuple(up)]]).reshape(3, 3); V = (np.array([tuple(v - at(0, 0, -.16)) for v in V]) @ M.T) * 1.22; N = np.array([tuple(n) for n in N]) @ M.T; np.savez(out, v=V.astype(np.float32), n=N.astype(np.float32)); print("POMNIK", len(V) // 3, "trójkątów, siatka", full, V.min(0).round(2), V.max(0).round(2), flush=True)
if shot:   # podgląd z dwóch stron, jak na zdjęciach
    m2 = bpy.data.materials.new("braz"); m2.use_nodes = True; p = m2.node_tree.nodes["Principled BSDF"]; p.inputs["Base Color"].default_value = (.16, .085, .04, 1); p.inputs["Metallic"].default_value = .7; p.inputs["Roughness"].default_value = .42
    for o in bpy.data.objects:
        if o.type == "MESH" and o in (body2, sabre, grip, guard, knuckle): o.data.materials.clear(); o.data.materials.append(m2); [setattr(q, "use_smooth", True) for q in o.data.polygons]
        elif o.type == "MESH": o.hide_render = True
    sc = bpy.context.scene; w2 = bpy.data.worlds.new("w"); sc.world = w2; w2.use_nodes = True; w2.node_tree.nodes["Background"].inputs[0].default_value = (.75, .85, 1, 1); s = bpy.data.objects.new("s", bpy.data.lights.new("s", "SUN")); s.data.energy = 4; s.rotation_euler = (F * -.6 + L * .5 + up).to_track_quat("Z", "Y").to_euler() if False else (F * .8 + L * .7 + up * 1.2).to_track_quat("Z", "Y").to_euler(); bpy.context.collection.objects.link(s); cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); bpy.context.collection.objects.link(cam); sc.camera = cam; sc.render.engine = "CYCLES"; sc.cycles.samples = 40; sc.cycles.use_denoising = False; sc.render.resolution_x, sc.render.resolution_y = 700, 900; c = at(0, 0, .72); cam.data.lens = 50
    for k, (l, f) in enumerate(((.15, 1), (-.9, .75), (1, -.2), (-.5, -1))): cam.location = c + (L * l + F * f).normalized() * 3.4 - up * .35; cam.rotation_euler = (cam.location - c).to_track_quat("Z", "Y").to_euler(); sc.render.filepath = f"{shot}{k}.png"; bpy.ops.render.render(write_still=True)
