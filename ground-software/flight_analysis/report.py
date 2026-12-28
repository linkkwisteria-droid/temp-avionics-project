"""把分析結果寫成一個 HTML 檔。圖是內嵌的 SVG，不需要網路，也不必安裝套件。"""

from __future__ import annotations

import html
import json
import math
from pathlib import Path

from .analysis import Log, Result

W, H, LEFT, RIGHT, TOP, BOTTOM = 900, 230, 56, 16, 26, 26
MAX_POINTS = 1500  # 一趟飛行有上萬筆，畫面沒有那麼多像素


def _seconds(ms: int | None, launch: int | None) -> str:
    if ms is None:
        return "找不到"
    return f"{ms / 1000:.2f} s" if launch is None else f"T+{(ms - launch) / 1000:.2f} s"


def _number(value: float | None, unit: str, digits: int = 1) -> str:
    return "沒有資料" if value is None else f"{value:.{digits}f} {unit}"


def summary_rows(r: Result) -> list[tuple[str, str]]:
    place = "沒有定位" if r.landing_position is None else "{:.6f}, {:.6f}".format(*r.landing_position)
    return [
        ("最高高度", _number(r.apogee_m, "m")),
        ("最高點時間", _seconds(r.apogee_ms, r.launch_ms)),
        ("最大加速度", _number(r.max_accel_g, "g")),
        ("最大上升速度", _number(r.max_velocity_mps, "m/s")),
        ("推力結束", _seconds(r.burnout_ms, r.launch_ms)),
        ("平均下降速度", _number(r.descent_rate_mps, "m/s")),
        ("落地時間", _seconds(r.landing_ms, r.launch_ms)),
        ("落地位置", place),
        ("最低電池電壓", _number(r.min_battery_v, "V", 2)),
        ("資料筆數", f"{r.samples} 筆，{r.duration_s:.1f} 秒"),
    ]


def _ticks(low: float, high: float) -> list[float]:
    span = high - low
    step = 10 ** math.floor(math.log10(span / 4))
    step *= next(m for m in (1, 2, 5, 10) if span / (step * m) <= 5)
    first = math.ceil(low / step)
    return [k * step for k in range(first, math.floor(high / step) + 1)]


def _chart(title: str, xs: list[float], ys: list[float], marks: list[tuple[float, str]]) -> str:
    x0, x1 = xs[0], xs[-1]
    y0, y1 = min(0.0, *ys), max(0.0, *ys)
    pad = (y1 - y0) * 0.08 or 1.0
    y0, y1 = y0 - (pad if y0 < 0 else 0), y1 + pad

    def px(x: float) -> float:
        return LEFT + (x - x0) / (x1 - x0) * (W - LEFT - RIGHT)

    def py(y: float) -> float:
        return H - BOTTOM - (y - y0) / (y1 - y0) * (H - TOP - BOTTOM)

    parts = [f'<h2>{title}</h2><div class="plot"><svg viewBox="0 0 {W} {H}" role="img" aria-label="{title}隨時間變化">']
    for y in _ticks(y0, y1):
        kind = "axis" if y == 0 else "grid"
        parts.append(f'<line class="{kind}" x1="{LEFT}" x2="{W - RIGHT}" y1="{py(y):.1f}" y2="{py(y):.1f}"/>'
                     f'<text x="{LEFT - 8}" y="{py(y) + 4:.1f}" text-anchor="end">{y:g}</text>')
    for x in _ticks(x0, x1):
        parts.append(f'<text x="{px(x):.1f}" y="{H - 6}" text-anchor="middle">{x:g}</text>')
    last_end = -1.0
    for x, name in marks:
        # 起飛和推力結束常常很近，文字會疊在一起時往下移一行。
        row = 1 if px(x) < last_end else 0
        last_end = px(x) + 14 * len(name) + 8
        right = px(x) > W - 80
        parts.append(f'<line class="mark" x1="{px(x):.1f}" x2="{px(x):.1f}" y1="{TOP - 12}" y2="{H - BOTTOM}"/>'
                     f'<text x="{px(x) + (-5 if right else 5):.1f}" y="{TOP - 2 + 15 * row}"'
                     f'{" text-anchor=" + chr(34) + "end" + chr(34) if right else ""}>{name}</text>')
    points = " ".join(f"{px(x):.1f},{py(y):.1f}" for x, y in zip(xs, ys))
    parts.append(f'<polyline class="data" points="{points}"/><line class="cross" y1="{TOP}" y2="{H - BOTTOM}"/></svg></div>')
    return "".join(parts)


STYLE = """
:root{--page:#f9f9f9;--surface:#ffffff;--ink:#191919;--ink2:#666666;--grid:#e7e7e7;--axis:#c2c2c2;--data:#257de0}
@media(prefers-color-scheme:dark){:root{--page:#0b0b0b;--surface:#191919;--ink:#efefef;--ink2:#9c9c9c;--grid:#303030;--axis:#474747;--data:#338ced}}
body{margin:0 auto;max-width:960px;padding:24px 16px;background:var(--page);color:var(--ink);font:16px/1.6 system-ui,"Noto Sans TC",sans-serif}
h1{font-size:24px;margin:0 0 4px}h2{font-size:16px;margin:24px 0 4px}.sub{color:var(--ink2);margin:0 0 16px}
.note{border:1px solid var(--axis);background:var(--surface);padding:8px 12px;margin:8px 0;border-radius:6px}
table{border-collapse:collapse;width:100%;background:var(--surface)}th,td{text-align:left;padding:6px 12px;border-bottom:1px solid var(--grid);font-weight:400}
th{color:var(--ink2)}td{font-variant-numeric:tabular-nums}.plot{position:relative;background:var(--surface);border-radius:6px}
svg{display:block;width:100%;height:auto}svg text{fill:var(--ink2);font-size:12px}.grid{stroke:var(--grid)}.axis{stroke:var(--axis)}
.mark{stroke:var(--axis);stroke-dasharray:3 3}.data{fill:none;stroke:var(--data);stroke-width:2;stroke-linejoin:round}
.cross{stroke:var(--ink2);visibility:hidden}#tip{min-height:1.6em;color:var(--ink2);position:sticky;top:0;background:var(--page);padding:4px 0;font-variant-numeric:tabular-nums}
"""

# 滑鼠移到任一張圖，三張圖同時標出同一個時間。
SCRIPT = """
const D=JSON.parse(document.getElementById("data").textContent),S=[...document.querySelectorAll("svg")],T=document.getElementById("tip");
const L=%d,R=%d,W=%d,first=T.textContent;
S.forEach(s=>{s.addEventListener("pointermove",e=>{const b=s.getBoundingClientRect(),x=(e.clientX-b.left)/b.width*W;
const t=D.t[0]+(x-L)/(W-L-R)*(D.t[D.t.length-1]-D.t[0]);let i=D.t.findIndex(v=>v>=t);if(i<0)i=D.t.length-1;
const p=L+(D.t[i]-D.t[0])/(D.t[D.t.length-1]-D.t[0])*(W-L-R);
S.forEach(q=>{const c=q.querySelector(".cross");c.setAttribute("x1",p);c.setAttribute("x2",p);c.style.visibility="visible"});
T.textContent=`${D.t[i].toFixed(2)} s　`+D.s.map(q=>`${q.n} ${q.v[i].toFixed(1)} ${q.u}`).join("　")});
s.addEventListener("pointerleave",()=>{S.forEach(q=>q.querySelector(".cross").style.visibility="hidden");T.textContent=first})});
""" % (LEFT, RIGHT, W)


def write_report(name: str, log: Log, r: Result, path: Path, simulated: bool = False) -> None:
    origin = r.launch_ms if r.launch_ms is not None else log.rows[0].time_ms
    # 只畫起飛前 5 秒到落地後 5 秒，發射架上的長時間等待沒有必要畫。
    begin = origin - 5000 if r.launch_ms is not None else log.rows[0].time_ms
    end = r.landing_ms + 5000 if r.landing_ms is not None else log.rows[-1].time_ms
    index = [i for i, row in enumerate(log.rows) if begin <= row.time_ms <= end]
    size = max(math.ceil(len(index) / MAX_POINTS), 1)
    groups = [index[i : i + size] for i in range(0, len(index), size)]
    xs = [(log.rows[g[0]].time_ms - origin) / 1000 for g in groups]
    # 每組留下絕對值最大的加速度：直接跳著取樣會把短暫的尖峰漏掉。
    accel = [max((log.rows[i].accel_g for i in g), key=abs) for g in groups]
    series = [("沿箭身加速度", "g", accel)]
    if r.altitude:
        series = [("高度", "m", [r.altitude[g[0]] for g in groups]),
                  ("垂直速度", "m/s", [r.velocity[g[0]] for g in groups]), *series]
    marks = [((ms - origin) / 1000, label) for ms, label in (
        (r.launch_ms, "起飛"), (r.burnout_ms, "推力結束"), (r.apogee_ms, "最高點"), (r.landing_ms, "落地"))
        if ms is not None]
    data = json.dumps({"t": xs, "s": [{"n": n, "u": u, "v": [round(v, 2) for v in vs]} for n, u, vs in series]})
    notes = [*(["這是模擬資料，不是真實飛行。"] if simulated else []), *r.warnings]
    states = "".join(
        f"<tr><th>{s}</th><td>{_seconds(ms, r.launch_ms)}</td></tr>" for s, ms in r.onboard.items())
    body = "".join([
        f"<h1>飛行分析：{html.escape(name)}</h1>",
        '<p class="sub">時間以分析找到的起飛為 0。高度由氣壓換算，沒有修正氣溫與開傘氣壓擾動。</p>',
        *(f'<p class="note">{html.escape(n)}</p>' for n in notes),
        "<table>", *(f"<tr><th>{a}</th><td>{html.escape(b)}</td></tr>" for a, b in summary_rows(r)), "</table>",
        '<div id="tip" aria-live="off">把滑鼠移到圖上，可以看同一時間的數值。橫軸是秒。</div>',
        *(_chart(f"{n}（{u}）", xs, vs, marks) for n, u, vs in series),
        f"<h2>機上判斷的階段</h2><table>{states}</table>",
    ])
    path.write_text(
        '<!doctype html><html lang="zh-Hant"><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        f"<title>飛行分析 {html.escape(name)}</title><style>{STYLE}</style>{body}"
        f'<script type="application/json" id="data">{data}</script><script>{SCRIPT}</script></html>',
        encoding="utf-8", newline="\n")
