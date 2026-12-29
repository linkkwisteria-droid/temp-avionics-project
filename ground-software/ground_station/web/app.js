"use strict";
const $ = (id) => document.getElementById(id);
const PHASES = {BOOT: "開機", SELF_TEST: "自檢", CONFIG: "設定", PAD: "待發射", BOOST: "推進", COAST: "滑行", DESCENT: "下降", LANDED: "落地"};
const MODES = {AUTO: "自動", MANUAL: "手動", HOLD: "停住"};
const SETTINGS = [
  ["distance_m", "地面站到發射架距離", "m", 1],
  ["bearing_deg", "發射架方位角（北 0、東 90）", "度", 1],
  ["height_m", "地面站比發射架高", "m", 0.5],
  ["pan_trim_deg", "左右微調", "度", 0.5],
  ["tilt_trim_deg", "上下微調", "度", 0.5],
  ["link_lost_s", "幾秒沒資料就警報", "秒", 1],
  ["battery_low_v", "電池警報電壓", "V", 0.05],
];
const number = (v, digits = 0) => (v === null || v === undefined ? "--" : v.toFixed(digits));

for (const [key, name] of Object.entries(PHASES)) {
  const li = document.createElement("li");
  li.id = "phase-" + key;
  li.textContent = name;
  $("phases").append(li);
}

function say(text) {
  $("message").textContent = text;
  clearTimeout(say.timer);
  say.timer = setTimeout(() => ($("message").textContent = ""), 4000);
}

async function command(name, value) {
  try {
    const r = await fetch("api/command", {
      method: "POST", headers: {"Content-Type": "application/json"}, body: JSON.stringify({name, value}),
    });
    const body = await r.json();
    if (!r.ok) say(body.error);
    return r.ok;
  } catch {
    say("地面站程式沒有回應");
    return false;
  }
}
for (const b of document.querySelectorAll("[data-command]")) {
  b.addEventListener("click", () => command(b.dataset.command, b.dataset.value));
}

// ---- 設定表單：只在第一次收到狀態時填入，避免蓋掉正在輸入的數字 ----
let formReady = false;
function buildForm(settings) {
  for (const [key, name, unit, step] of SETTINGS) {
    const label = document.createElement("label");
    const text = document.createElement("span");
    const small = document.createElement("small");
    small.textContent = ` ${unit}`;
    text.append(name, small);
    const input = document.createElement("input");
    Object.assign(input, {type: "number", name: key, step: "any", required: true, value: settings[key]});
    input.dataset.step = step;
    label.append(text, input);
    $("settings").append(label);
  }
  const save = document.createElement("button");
  save.textContent = "儲存設定";
  $("settings").append(save);
  formReady = true;
}
$("settings").addEventListener("submit", async (e) => {
  e.preventDefault();
  const values = {};
  for (const [key] of SETTINGS) values[key] = $("settings").elements[key].valueAsNumber;
  if (await command("settings", values)) say("設定已儲存");
});

// ---- 高度圖 ----
const NS = "http://www.w3.org/2000/svg";
function el(parent, tag, attributes, text) {
  const node = document.createElementNS(NS, tag);
  for (const [k, v] of Object.entries(attributes)) node.setAttribute(k, v);
  if (text !== undefined) node.textContent = text;
  parent.append(node);
  return node;
}
let points = [];
let hover = null;
const M = {l: 44, r: 12, t: 10, b: 24};
function niceStep(range, count) {
  const raw = range / count, p = 10 ** Math.floor(Math.log10(raw));
  return [1, 2, 5, 10].map((k) => k * p).find((s) => s >= raw);
}
function scales() {
  const w = $("plot").clientWidth, h = $("plot").clientHeight;
  const t0 = points[0][0], t1 = Math.max(points[points.length - 1][0], t0 + 10);
  const top = Math.max(20, ...points.map((p) => p[1])) * 1.05;
  const x = (t) => M.l + ((t - t0) / (t1 - t0)) * (w - M.l - M.r);
  const y = (a) => h - M.b - (Math.max(a, 0) / top) * (h - M.t - M.b);
  return {w, h, t0, t1, top, x, y};
}
function drawPlot() {
  const svg = $("plot");
  svg.replaceChildren();
  $("tip").hidden = true;
  if (!points.length) {
    el(svg, "text", {x: 44, y: 40}, "等待資料");
    return;
  }
  const s = scales();
  const ys = niceStep(s.top, 4), xs = niceStep(s.t1 - s.t0, 6);
  for (let v = 0; v <= s.top; v += ys) {
    el(svg, "line", {x1: M.l, x2: s.w - M.r, y1: s.y(v), y2: s.y(v), stroke: "#2a2f35"});
    el(svg, "text", {x: M.l - 6, y: s.y(v) + 4, "text-anchor": "end"}, v);
  }
  for (let t = Math.ceil(s.t0 / xs) * xs; t <= s.t1; t += xs) {
    el(svg, "text", {x: s.x(t), y: s.h - 6, "text-anchor": "middle"}, `${Math.round(t)} s`);
  }
  el(svg, "polyline", {points: points.map((p) => `${s.x(p[0]).toFixed(1)},${s.y(p[1]).toFixed(1)}`).join(" "),
    fill: "none", stroke: "#4aa3ff", "stroke-width": 2, "stroke-linejoin": "round"});
  if (hover === null) return;
  const time = s.t0 + ((hover - M.l) / (s.w - M.l - M.r)) * (s.t1 - s.t0);
  const p = points.reduce((a, b) => (Math.abs(b[0] - time) < Math.abs(a[0] - time) ? b : a));
  el(svg, "line", {x1: s.x(p[0]), x2: s.x(p[0]), y1: M.t, y2: s.h - M.b, stroke: "#7d8894"});
  el(svg, "circle", {cx: s.x(p[0]), cy: s.y(p[1]), r: 4, fill: "#4aa3ff", stroke: "#14171b", "stroke-width": 2});
  const tip = $("tip");
  tip.textContent = `${p[0].toFixed(0)} s　${p[1].toFixed(1)} m　${p[2].toFixed(1)} m/s`;
  tip.hidden = false;
  tip.style.left = `${Math.min(s.x(p[0]) + 20, s.w - tip.offsetWidth)}px`;
  tip.style.top = "44px";
}
$("plot").addEventListener("pointermove", (e) => { hover = e.offsetX; drawPlot(); });
$("plot").addEventListener("pointerleave", () => { hover = null; drawPlot(); });
$("plot").addEventListener("keydown", (e) => {
  if (e.key !== "ArrowLeft" && e.key !== "ArrowRight") return;
  e.preventDefault();
  hover = (hover ?? $("plot").clientWidth / 2) + (e.key === "ArrowLeft" ? -12 : 12);
  hover = Math.min(Math.max(hover, M.l), $("plot").clientWidth - M.r);
  drawPlot();
});
$("plot").addEventListener("blur", () => { hover = null; drawPlot(); });
addEventListener("resize", drawPlot);

// ---- 雲台：實線 = 雲台現在的角度，空心三角 = 電腦算出的目標 ----
function dial(svg, cx, cy, r, from, to, toScreen, now, target, label) {
  svg.replaceChildren();
  const at = (deg, radius) => {
    const a = toScreen(deg) * Math.PI / 180;
    return [cx + radius * Math.cos(a), cy - radius * Math.sin(a)];
  };
  const [x1, y1] = at(from, r), [x2, y2] = at(to, r);
  el(svg, "path", {d: `M${x1} ${y1}A${r} ${r} 0 0 ${toScreen(from) > toScreen(to) ? 1 : 0} ${x2} ${y2}`, fill: "none", stroke: "#4a525b", "stroke-width": 2});
  if (target !== null) {
    const t = Math.min(Math.max(target, from), to);
    const [tx, ty] = at(t, r);
    el(svg, "circle", {cx: tx, cy: ty, r: 6, fill: "#14171b", stroke: "#4aa3ff", "stroke-width": 2});
  }
  if (now !== null) {
    const [nx, ny] = at(now, r - 8);
    el(svg, "line", {x1: cx, y1: cy, x2: nx, y2: ny, stroke: "#d7dee6", "stroke-width": 3, "stroke-linecap": "round"});
  }
  el(svg, "text", {x: label[0], y: label[1]}, now === null ? "--" : `${now.toFixed(0)}°`);
}
function drawGimbal(s) {
  const g = s.gimbal, a = s.aim, trim = s.settings;
  dial($("pan"), 100, 95, 80, -90, 90, (d) => 90 - d, g ? g.pan : null, a ? a.pan_deg + trim.pan_trim_deg : null, [100, 114]);
  dial($("tilt"), 14, 95, 80, 0, 90, (d) => d, g ? g.tilt : null, a ? a.tilt_deg + trim.tilt_trim_deg : null, [60, 114]);
  $("mode").textContent = g ? MODES[g.mode] || g.mode : "沒有連線";
  $("mode").className = "tag " + (g && g.mode === "AUTO" ? (g.stale ? "amber" : "green") : "");
  for (const b of document.querySelectorAll('[data-command="mode"]')) {
    b.setAttribute("aria-pressed", String(Boolean(g) && b.dataset.value === g.mode));
  }
  let text = "還沒有收到火箭資料。";
  if (a) {
    text = `目標 左右 ${a.pan_deg.toFixed(0)}°、上下 ${a.tilt_deg.toFixed(0)}°，距離約 ${a.range_m.toFixed(0)} m。`;
    if (!s.pad_set) text += "還沒記住發射架位置，先假設火箭在發射架正上方。";
    else if (a.source !== "gps") text += "等待 GPS，先假設火箭在發射架正上方。";
    if (Math.abs(a.pan_deg) > 85) text += "已超出雲台左右範圍。";
  }
  $("aim").textContent = text;
}

function gauge(name, value) {
  const box = document.createElement("div"), dt = document.createElement("dt"), dd = document.createElement("dd");
  dt.textContent = name;
  dd.textContent = value;
  box.append(dt, dd);
  return box;
}

let lastEvent = -1;
function show(s) {
  const t = s.telemetry, flag = (name) => s.flags.includes(name);
  $("link").textContent = `${s.link.name}　${s.link.connected ? "已連線" : "未連線"}`;
  $("file").textContent = `存檔 ${s.files}`;
  $("sim").hidden = !flag("SIMULATED");
  $("alarm").hidden = s.alarms.length === 0;
  $("alarm-text").textContent = s.alarms.join("　");
  for (const key of Object.keys(PHASES)) $("phase-" + key).className = t && t.state === key ? "now" : "";
  $("altitude").textContent = t && !flag("ALTITUDE_INVALID") ? number(t.altitude_m) : "--";
  $("gauges").replaceChildren(
    gauge("最高高度", `${t ? number(s.max_altitude_m) : "--"} m`),
    gauge("垂直速度", `${t ? number(t.velocity_mps, 1) : "--"} m/s`),
    gauge("加速度", `${t && !flag("ACCEL_INVALID") ? number(t.accel_g, 2) : "--"} g`),
    gauge("電池", t && !flag("BATTERY_INVALID") ? `${(t.battery_mv / 1000).toFixed(2)} V` : "--"),
    gauge("訊號", t && t.rssi_dbm !== null ? `${number(t.rssi_dbm)} dBm` : "--"),
    gauge("掉包", `${s.missed}（${s.loss_percent.toFixed(1)}%）`),
    gauge("衛星", t ? `${t.satellites}${flag("GPS_INVALID") ? "，未定位" : ""}` : "--"),
    gauge("位置", t && t.latitude !== null ? `${t.latitude.toFixed(5)}, ${t.longitude.toFixed(5)}` : "--"),
  );
  const live = s.video_age_s !== null && s.video_age_s < 3;
  $("video").style.visibility = live ? "visible" : "hidden";
  $("no-video").hidden = live;
  if (!formReady) buildForm(s.settings);
  drawGimbal(s);
  points = s.history;
  drawPlot();
  const newest = s.events.length ? s.events[s.events.length - 1].id : 0;
  if (newest !== lastEvent) {
    lastEvent = newest;
    $("events").replaceChildren(...s.events.slice().reverse().map((e) => {
      const li = document.createElement("li"), time = document.createElement("time");
      time.textContent = e.time;
      li.append(time, e.text);
      return li;
    }));
  }
}

async function poll() {
  try {
    const r = await fetch("api/state", {cache: "no-store"});
    show(await r.json());
  } catch {
    $("alarm").hidden = false;
    $("alarm-text").textContent = "地面站程式已停止，畫面不是最新資料";
  }
  setTimeout(poll, 250);
}
poll();
