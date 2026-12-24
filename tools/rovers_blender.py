# Uruchamiane przez Blendera z fetch_rovers.py: siatka i tekstury z pliku .blend -> .npz (trójkąty, normalne, uv, numer obrazu, barwy).
import bpy, sys, numpy as np
src, out = sys.argv[-2:]; bpy.ops.wm.open_mainfile(filepath=src); dg = bpy.context.evaluated_depsgraph_get(); T, N, U, I, C, images = [], [], [], [], [], []
def look(m):
    if m is None: return -1, (.5, .5, .5)
    c = tuple(m.diffuse_color[:3]); names = [n.image for n in m.node_tree.nodes if n.type == "TEX_IMAGE" and n.image] if m.use_nodes and m.node_tree else []
    if not names:                                                      # stare materiały bez węzłów: obraz o tej samej nazwie
        base = m.name.split(".")[0].removesuffix("_n"); names = [i for i in bpy.data.images if i.name.split(".")[0] == base]
    names = [i for i in names if i.size[0] > 0 and not i.name.split(".")[0].endswith("_n")]
    if not names: return -1, c
    if names[0] not in images: images.append(names[0])
    return images.index(names[0]), c
for o in bpy.context.scene.objects:
    if o.type != "MESH" or o.hide_render or any(k in o.name.lower() for k in ("shadow", "ground", "root")): continue
    e = o.evaluated_get(dg); m = e.to_mesh(); m.calc_loop_triangles(); m.calc_normals_split() if hasattr(m, "calc_normals_split") else None; n = len(m.loop_triangles)
    if not n: continue
    W = np.array(o.matrix_world)
    if abs(np.linalg.det(W[:3, :3])) < 1e-12: continue               # część zgnieciona do zera
    L = np.zeros(n * 3, int); m.loop_triangles.foreach_get("loops", L); V = np.zeros(n * 3, int); m.loop_triangles.foreach_get("vertices", V); mi = np.zeros(n, int); m.loop_triangles.foreach_get("material_index", mi)
    P = np.zeros(len(m.vertices) * 3); m.vertices.foreach_get("co", P); P = P.reshape(-1, 3) @ W[:3, :3].T + W[:3, 3]; Q = np.zeros(len(m.loops) * 3); m.loops.foreach_get("normal", Q); Q = Q.reshape(-1, 3) @ np.linalg.inv(W[:3, :3])
    uv = np.zeros(len(m.loops) * 2); m.uv_layers.active.data.foreach_get("uv", uv) if m.uv_layers.active else None; uv = uv.reshape(-1, 2); mats = [look(s.material) for s in o.material_slots] or [(-1, (.5, .5, .5))]; mi = np.minimum(mi, len(mats) - 1)
    T.append(P[V].reshape(-1, 3, 3)); N.append(Q[L].reshape(-1, 3, 3)); U.append(uv[L].reshape(-1, 3, 2)); I.append(np.array([mats[k][0] for k in mi])); C.append(np.array([mats[k][1] for k in mi]))
px = {}
for k, i in enumerate(images): a = np.array(i.pixels[:], np.float32).reshape(i.size[1], i.size[0], -1)[::-1, :, :3]; px[f"img{k}"] = (np.clip(a, 0, 1) * 255).astype(np.uint8)
np.savez(out, t=np.concatenate(T), n=np.concatenate(N), u=np.concatenate(U), i=np.concatenate(I), c=np.concatenate(C), **px)
