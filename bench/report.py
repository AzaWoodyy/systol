"""Prints the README's tables from the results and writes the chart: report.py RESULTS CHART.html

A tie is a tie: one median inside the range of the other app, or medians closer than what the setting moves by
itself. That is 5 % within one session. Between sessions the same old build moved by up to 17 % while opening and
idle, and by 41 % while playing, hence 20 and 50 %.
"""
import base64, html, json, pathlib, re, statistics, sys
here = pathlib.Path(__file__).resolve().parent
LAUNCH = [("window on screen", "launches", "window_ms", 1, "ms", 0), ("calm after", "launches", "calm_ms", .001, "s", 2),
          ("processor time to open", "launches", "cpu_s", 1, "s", 2), ("memory after opening", "launches", "mem", 1, "MB", 0)]
IDLE = [("processor, idle", "idle", "cpu%", 1, "%", 2), ("memory, idle", "idle", "mem", 1, "MB", 0)]
PLAY = [("processor, playing", "play", "cpu%", 1, "%", 2), ("memory, playing", "play", "mem", 1, "MB", 0), ("power, playing", "play", "mW", 1, "mW", 1)]
# Title, the other app, and rows of (metric, our name, their name, how close is a tie), named as run.sh wrote them.
PANELS = [
    ("Next to Spotify's app", "Spotify", [(m, "Then", "Spotify", 1.05) for m in LAUNCH + IDLE + PLAY],
     "Both with their player, in the same hour. Systol was a few fixes older here than below."),
    ("Next to Spotifast", "Spotifast", [(m, "Alone", "Spotifast", 1.2) for m in LAUNCH + IDLE] + [(m, "Systol", "Spotifast", 1.5) for m in PLAY],
     "Opening and idle: neither app had its player. Playing: both had it, but Spotifast was measured a day earlier, on 24 December."),
    ("Next to an earlier Systol", "earlier", [(m, "Systol", "Before", 1.05) for m in LAUNCH + IDLE + PLAY],
     "Both with the player. The sound comes from Spotify's Soloist, which takes nearly all of the processor time while playing."),
]

def read(folder):
    seen = {}
    for file in sorted(pathlib.Path(folder).glob("*.txt")):
        for line in file.read_text().splitlines():
            if line.startswith("#") or not line.strip(): continue
            what, _, app = line.split()[:3]
            for key, value in re.findall(r"(\S+?)=(-?[\d.]+)(?=\s|$)", line): seen.setdefault((what, key, app), []).append(float(value))
    return seen

def compare(seen, metric, ours, theirs, close):
    label, what, key, scale, unit, digits = metric
    a, b = ([v * scale for v in seen[what, key, app]] for app in (ours, theirs))
    x, y = statistics.median(a), statistics.median(b)
    tie = max(x, y) < min(x, y) * close or min(b) <= x <= max(b) or min(a) <= y <= max(a)
    return dict(label=label, unit=unit, digits=digits, a=a, b=b, x=x, y=y, tie=tie)

def verdict(r):
    times = max(r["x"], r["y"]) / min(r["x"], r["y"])
    return "tie" if r["tie"] else f"{times:.{0 if times >= 10 else 1}f}× {'less' if r['x'] < r['y'] else 'more'}"

def table(title, other, rows, note):
    cell = lambda v, m, r: f"{m:.{r['digits']}f} {r['unit']} ({min(v):.{r['digits']}f}–{max(v):.{r['digits']}f}, n={len(v)})"
    print(f"**{title}.** {note}\n\n| | Systol | {other[0].upper() + other[1:]} | |\n|---|---|---|---|")
    for r in rows: print(f"| {r['label'][0].upper() + r['label'][1:]} | {cell(r['a'], r['x'], r)} | {cell(r['b'], r['y'], r)} | {verdict(r)} |")
    print()

def main(results, chart, panels=PANELS):
    seen = read(results)
    panels = [(title, other, [compare(seen, *r) for r in rows], note) for title, other, rows, note in panels]
    for p in panels: table(*p)
    font = lambda name: base64.b64encode((here.parent / "fonts" / f"{name}.woff2").read_bytes()).decode()
    page = (here / "chart.tpl.html").read_text().replace("@@BODY", font("openmono-kinky-400-no-gap")).replace("@@HEAD", font("openmono-cond-500"))
    show = lambda v, r: f"{v:.{r['digits']}f} {r['unit']}"
    out = ""
    for title, other, rows, note in panels:
        out += f'<h2>{html.escape(title)}</h2><div class="r hd"><span></span><span class="k"><i>Systol</i><span>{other} (100 %)</span></span><span></span><span>Systol</span><span>{other}</span></div>'
        for r in rows:
            word = verdict(r)
            out += f'<div class="r{" t" if r["tie"] else ""}"><b>{r["label"]}</b><canvas data-part="{1 if r["tie"] else r["x"] / r["y"]}"></canvas><em{"" if word.endswith("less") else " class=m"}>{word}</em><b>{show(r["x"], r)}</b><span>{show(r["y"], r)}</span></div>'
        out += f"<p>{html.escape(note)}</p>"
    pathlib.Path(chart).write_text(page.replace("@@ROWS", out))

if __name__ == "__main__": main(sys.argv[1], sys.argv[2])
