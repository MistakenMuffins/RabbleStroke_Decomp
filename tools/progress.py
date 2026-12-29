"""Write docs/progress.html (interactive) and docs/progress.svg (for the README): a treemap
of every function, coloured by match status.

    python tools/split.py
    python -I tools/progress.py

Reads build/functions.json, which tools/split.py writes. The page holds only names, addresses and sizes: no game data.
It also keeps a file in the project folder that is named after the whole percentage (100.txt): that one is not for the repository.
"""
import json, sys
from datetime import date
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves this folder out
import need

ROOT = Path(__file__).resolve().parent.parent
GAME = "src/game/"                              # the game's own code. Only this is counted; a function without a source that isn't left out on purpose would count as missing
MAIN = "libraries in main.dol"
LIB = "libraries in vm.dol"
OWN_GROUP = 0x1000                              # a source file smaller than this goes into one group with the others: on its own it would be too thin to see
SMALL = "small files"
# Destructors with an empty body, and type information: the compiler writes all their code. In the total, and shown by themselves.
# By the name of the file, whatever folder of src/game it is in.
GENERATED = {int(line.split()[0], 16): line.split()[1] for line in (ROOT / "config/GLRE64/compiler_written.txt").read_text(encoding="utf-8").splitlines()
             if line[0] != "#"}  # d: destructor, t: type information
ASSEMBLY = "src/game/asm/"                      # functions that were hand-written assembly in the original and are assembly here: in the total, and shown by themselves, too
WHAT = "the game's own C and C++ code"


def percent(done, total):
    if done == total:
        return "100%"
    p = min(100 * done / total, 99.99)      # never rounded up to 100
    return f"{p:.3f}%" if 0 < p < 1 else f"{p:.2f}%"


def write_percent_file(done, total):
    """Keep one file in the project folder named after the whole percentage: 4.txt becomes 5.txt at 5%."""
    mark = "Rebel Strike decomp: "
    path = ROOT / f"{100 * done // total}.txt"
    ours = [f for f in ROOT.glob("*.txt") if f.stem.isdigit() and f.read_text(errors="replace").startswith(mark)]
    if path.exists() and path not in ours:
        print(f"{path.name} was not written by this script, so it is left alone")
        return
    if ours and path not in ours:
        ours[0].rename(path)
    path.write_text(f"{mark}{percent(done, total)} of {WHAT} matched\n", encoding="utf-8", newline="\n")


def main():
    need.files(need.FUNCTIONS)
    table = json.loads((ROOT / "build/functions.json").read_text())
    built = {}
    for f in table:
        built[f["source"]] = built.get(f["source"], 0) + f["size"]
    groups = {}
    for f in table:
        name, vram = f["name"], f["address"]
        # split.py marks the functions of config/GLRE64/left_out.txt, also where their sources are there: so the count of the game's own code is the same in every copy of the project
        left = f.get("left_out", False)
        lib = left or not (f["source"] or GAME).startswith(GAME)
        if lib:
            group = MAIN if f["program"] == "main" else LIB
        elif f["source"] and built[f["source"]] >= OWN_GROUP:
            group = Path(f["source"]).stem
        else:
            group = SMALL
        status = "left_out" if left else "generated" if f["source"] and vram in GENERATED else "assembly" if (f["source"] or "").startswith(ASSEMBLY) else "matched" if f["source"] else "asm"
        groups.setdefault(group, []).append({"n": name, "a": f"{vram:08X}", "s": f["size"], "t": status})

    game = [f for g in groups if g not in (MAIN, LIB) for f in groups[g]]
    kinds = ("matched", "generated", "assembly", "asm")
    tot = {k: sum(f["s"] for f in game if f["t"] == k) for k in kinds}
    cnt = {k: sum(1 for f in game if f["t"] == k) for k in kinds}
    all_bytes = sum(tot.values())
    done = all_bytes - tot["asm"]
    pct = percent(done, all_bytes)
    write_percent_file(done, all_bytes)
    share = {k: percent(tot[k], all_bytes) for k in kinds}
    lib = [f for g in (MAIN, LIB) for f in groups.get(g, [])]
    left = [f["s"] for f in lib if f["t"] == "left_out"]
    data = {
        "left": [len(left), sum(left)],
        "date": date.today().isoformat(), "pct": pct, "share": share,
        "bytes": tot, "count": cnt,
        "groups": [{"g": g, "lib": g in (MAIN, LIB), "f": groups[g]} for g in groups],
    }
    html = PAGE.replace("/*DATA*/", json.dumps(data, separators=(",", ":")))
    (ROOT / "docs" / "progress.html").write_text(html, encoding="utf-8", newline="\n")
    svg = make_svg(data, pct)
    (ROOT / "docs" / "progress.svg").write_text(svg, encoding="utf-8", newline="\n")
    named = sum(not f["n"].startswith("fn_") for f in game)
    print(f"{WHAT}: {pct} matched ({done:#x} of {all_bytes:#x} bytes), "
          f"{sum(cnt.values()) - cnt['asm']} of {sum(cnt.values())} functions; {named} named")
    print(f"C and C++: {cnt['matched']} functions, {tot['matched']} bytes ({share['matched']})")
    infos = sum(GENERATED.get(f["address"]) == "t" for f in table)
    print(f"written by the compiler: {cnt['generated'] - infos} destructors and {infos} type information functions, {tot['generated']} bytes "
          f"({percent(tot['generated'], all_bytes)})")
    print(f"hand-written assembly in the original and here: {cnt['assembly']} functions, {tot['assembly']} bytes ({percent(tot['assembly'], all_bytes)})")
    print(f"libraries with their source here: {len(lib) - len(left)} functions, {sum(f['s'] for f in lib) - sum(left)} bytes")
    print(f"left out on purpose, not counted: {len(left)} functions, {sum(left)} bytes (config/GLRE64/left_out.txt says which and why)")


def squarify(vals, x, y, w, h):
    """Squarified treemap: vals sorted descending; returns (x, y, w, h) per value."""
    out, total = [], sum(vals)
    scale = w * h / total
    i = 0
    while i < len(vals):
        side = min(w, h)
        row, row_sum, best = [], 0.0, float("inf")
        while i + len(row) < len(vals):
            v = vals[i + len(row)] * scale
            t = row_sum + v
            worst = max(side * side * max(row + [v]) / (t * t), t * t / (side * side * min(row + [v])))
            if worst > best:
                break
            best, row, row_sum = worst, row + [v], t
        thick = row_sum / side
        off = 0.0
        for v in row:
            ln = v / thick
            out.append((x, y + off, thick, ln) if w >= h else (x + off, y, ln, thick))
            off += ln
        if w >= h:
            x, w = x + thick, w - thick
        else:
            y, h = y + thick, h - thick
        i += len(row)
    return out


SVG_COLOURS = {"matched": "#3fb950", "generated": "#1f6feb", "assembly": "#a371f7", "asm": "#30363d"}


def make_svg(data, pct):
    """A static treemap (game code only) that GitHub can show as an image in the README."""
    W, H, TOP = 1000, 616, 80
    b, c = data["bytes"], data["count"]
    total = sum(b.values())
    groups = [g for g in data["groups"] if not g["lib"]]
    groups.sort(key=lambda g: -sum(f["s"] for f in g["f"]))
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" '
           'font-family="system-ui, -apple-system, Segoe UI, sans-serif">',
           f'<rect width="{W}" height="{H}" fill="#0d1117"/>',
           f'<text x="12" y="26" fill="#e6edf3" font-size="18" font-weight="600">'
           f'Rebel Strike decomp: {pct} of {WHAT} matched</text>',
           f'<text x="12" y="46" fill="#8b949e" font-size="12">{sum(c.values()) - c["asm"]:,} of '
           f'{sum(c.values()):,} functions · {data["date"]} · '
           f'{data["share"]["matched"]} C and C++ (green), {data["share"]["generated"]} written by the compiler (blue), '
           f'{data["share"]["assembly"]} assembly in the original too (purple){"" if not b["asm"] else ", grey not started"}</text>',
           f'<text x="12" y="62" fill="#8b949e" font-size="12">Not counted and not shown: the libraries, of which {data["left"][0]:,} functions ({data["left"][1]:,} bytes) '
           'are left out on purpose</text>']
    bx = 12
    for k in ("matched", "generated", "assembly"):
        bw = (W - 24) * b[k] / total
        out.append(f'<rect x="{bx:.1f}" y="69" width="{bw:.1f}" height="6" fill="{SVG_COLOURS[k]}"/>')
        bx += bw
    out.append(f'<rect x="{bx:.1f}" y="69" width="{W - 12 - bx:.1f}" height="6" fill="#30363d"/>')
    rects = squarify([sum(f["s"] for f in g["f"]) for g in groups], 0, TOP, W, H - TOP)
    labels, frames = [], []
    paths = {k: [] for k in SVG_COLOURS}  # one path per colour: 18,600 separate boxes make a huge file
    for g, (x, y, w, h) in zip(groups, rects):
        fs = sorted(g["f"], key=lambda f: -f["s"])
        for f, (fx, fy, fw, fh) in zip(fs, squarify([f["s"] for f in fs], x + 1, y + 1, w - 2, h - 2)):
            paths[f["t"]].append(f"M{fx:.1f} {fy:.1f}h{fw:.1f}v{fh:.1f}h-{fw:.1f}z")
        frames.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="none" '
                   'stroke="#0d1117" stroke-width="2"/>')
        if w > 70 and h > 16:
            labels.append(f'<text x="{x + 4:.1f}" y="{y + 13:.1f}" fill="#fff" font-size="11" '
                          f'font-weight="600" stroke="#0d1117" stroke-width="3" paint-order="stroke">{g["g"]}</text>')
    for k in ("asm", "generated", "assembly", "matched"):
        out.append(f'<path fill="{SVG_COLOURS[k]}" stroke="#0d1117" stroke-width="0.5" d="{"".join(paths[k])}"/>')
    out += frames + labels
    out.append("</svg>\n")
    return "\n".join(out)


PAGE = r"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Rebel Strike decomp progress</title>
<style>
  :root { --matched:#3fb950; --generated:#1f6feb; --assembly:#a371f7; --asm:#30363d; --left:#9e6a03; --bg:#0d1117; --fg:#e6edf3; --dim:#8b949e; }
  * { box-sizing: border-box; }
  body { margin:0; background:var(--bg); color:var(--fg); font:14px/1.4 system-ui, sans-serif; }
  header { padding:16px 20px 8px; }
  h1 { font-size:20px; margin:0 0 4px; }
  .sub { color:var(--dim); }
  .bar { display:flex; height:14px; border-radius:7px; overflow:hidden; margin:10px 0 6px; background:var(--asm); max-width:900px; }
  .bar div { height:100%; }
  .legend { display:flex; gap:18px; flex-wrap:wrap; color:var(--dim); font-size:13px; }
  .legend span::before { content:""; display:inline-block; width:10px; height:10px; border-radius:2px; margin-right:6px; background:var(--c); vertical-align:-1px; }
  label { color:var(--dim); font-size:13px; cursor:pointer; }
  #map { position:relative; margin:8px 20px 20px; height:calc(100vh - 150px); min-height:420px; }
  .grp { position:absolute; border:1px solid var(--bg); overflow:hidden; }
  .grp > b { position:absolute; left:3px; top:1px; font-size:11px; font-weight:600; color:#fff; text-shadow:0 0 3px #000, 0 0 3px #000; pointer-events:none; z-index:1; white-space:nowrap; }
  .fn { position:absolute; border:1px solid rgba(13,17,23,.55); }
  .fn:hover { outline:2px solid #fff; z-index:2; }
  .matched { background:var(--matched); } .generated { background:var(--generated); } .assembly { background:var(--assembly); }
  .asm { background:var(--asm); } .left_out { background:var(--left); }
  #tip { position:fixed; pointer-events:none; background:#161b22; border:1px solid #30363d; border-radius:6px; padding:6px 9px; font-size:12px; display:none; z-index:9; white-space:nowrap; }
</style>
</head>
<body>
<header>
  <h1>Rebel Strike decomp: <span id="pct"></span> of the game's own C and C++ code matched</h1>
  <div class="sub" id="sub"></div>
  <div class="bar" id="bar"></div>
  <div class="legend">
    <span style="--c:var(--matched)">C and C++ <i id="s0"></i></span>
    <span style="--c:var(--generated)">written by the compiler (destructors, type information) <i id="s1"></i></span>
    <span style="--c:var(--assembly)">hand-written assembly in the original, assembly here too <i id="s2"></i></span>
    <span style="--c:#484f58">not started</span>
    <span style="--c:var(--left)">not counted: left out on purpose <i id="left"></i></span>
    <label><input type="checkbox" id="showlib"> show the libraries</label>
  </div>
</header>
<div id="map"></div>
<div id="tip"></div>
<script>
const D = /*DATA*/;
const fmt = n => n.toLocaleString("en-US");
const B = D.bytes, C = D.count, total = B.matched + B.generated + B.assembly + B.asm;
document.getElementById("pct").textContent = D.pct;
["matched", "generated", "assembly"].forEach((k, i) => document.getElementById("s" + i).textContent = D.share[k]);
document.getElementById("sub").textContent =
  `${fmt(C.matched + C.generated + C.assembly)} of ${fmt(C.matched + C.generated + C.assembly + C.asm)} functions matched · ` +
  `${fmt(total - B.asm)} of ${fmt(total)} bytes · updated ${D.date}`;
document.getElementById("left").textContent = `(${fmt(D.left[0])} functions, ${fmt(D.left[1])} bytes: the libraries of other companies, and what may not be the game's own)`;
document.getElementById("bar").innerHTML = ["matched", "generated", "assembly"].map(k =>
  `<div class="${k}" style="width:${100 * B[k] / total}%"></div>`).join("");

// Squarified treemap: lays out sizes (descending) inside a rect, returns [x, y, w, h] per item.
function squarify(items, x, y, w, h) {
  const out = new Array(items.length), sum = items.reduce((a, b) => a + b.v, 0);
  const scale = w * h / sum;
  let i = 0;
  while (i < items.length) {
    const side = Math.min(w, h);
    let row = [], rowSum = 0, best = Infinity;
    while (i + row.length < items.length) {
      const v = items[i + row.length].v * scale, s = rowSum + v;
      const mx = Math.max(v, ...row.map(r => r)), mn = Math.min(v, ...row.map(r => r));
      const worst = Math.max(side * side * mx / (s * s), s * s / (side * side * mn));
      if (worst > best) break;
      best = worst; row.push(v); rowSum = s;
    }
    const thick = rowSum / side;
    let off = 0;
    row.forEach((v, k) => {
      const len = v / thick;
      out[i + k] = w >= h ? [x, y + off, thick, len] : [x + off, y, len, thick];
      off += len;
    });
    if (w >= h) { x += thick; w -= thick; } else { y += thick; h -= thick; }
    i += row.length;
  }
  return out;
}

const map = document.getElementById("map"), tip = document.getElementById("tip");
const label = { matched: "C and C++", generated: "written by the compiler", assembly: "hand-written assembly in the original", asm: "not started", left_out: "left out on purpose" };
function draw() {
  const lib = document.getElementById("showlib").checked;
  const groups = D.groups.filter(g => lib || !g.lib)
    .map(g => ({ g, v: g.f.reduce((a, f) => a + f.s, 0) })).sort((a, b) => b.v - a.v);
  const W = map.clientWidth, H = map.clientHeight;
  let html = "";
  squarify(groups, 0, 0, W, H).forEach(([x, y, w, h], gi) => {
    const g = groups[gi].g, fs = g.f.map((f, i) => ({ v: f.s, i })).sort((a, b) => b.v - a.v);
    html += `<div class="grp" style="left:${x}px;top:${y}px;width:${w}px;height:${h}px">`;
    if (w > 40 && h > 14) html += `<b>${g.g}</b>`;
    squarify(fs, 0, 0, w - 2, h - 2).forEach(([fx, fy, fw, fh], k) => {
      const f = g.f[fs[k].i];
      html += `<div class="fn ${f.t}" data-g="${gi}" data-f="${fs[k].i}" style="left:${fx}px;top:${fy}px;width:${fw}px;height:${fh}px"></div>`;
    });
    html += "</div>";
  });
  map.innerHTML = html;
  map.onmousemove = e => {
    const el = e.target.closest(".fn");
    if (!el) { tip.style.display = "none"; return; }
    const g = groups[el.dataset.g].g, f = g.f[el.dataset.f];
    tip.innerHTML = `<b>${f.n}</b><br>0x${f.a} · ${fmt(f.s)} bytes<br>${g.g} · ${label[f.t]}`;
    tip.style.display = "block";
    tip.style.left = Math.min(e.clientX + 14, innerWidth - tip.offsetWidth - 8) + "px";
    tip.style.top = Math.min(e.clientY + 14, innerHeight - tip.offsetHeight - 8) + "px";
  };
  map.onmouseleave = () => tip.style.display = "none";
}
document.getElementById("showlib").onchange = draw;
addEventListener("resize", draw);
draw();
</script>
</body>
</html>
"""

if __name__ == "__main__":
    main()
