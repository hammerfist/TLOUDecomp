// Minimal SVG charts with hover tooltips and a data-table fallback.
// Specs (dataviz guide): 2px lines, >=8px end markers with a surface ring,
// bars <=24px with 4px rounded data ends square at the baseline, hairline grid,
// one y-axis, values in text inks (never the series colour).
import { h, s, int, compact } from "./lib.js";

const SURFACE = "#1a1c1b";
const ACCENT = "#e2b862";

// Axis maximum = a whole number of "nice" steps (1, 2 or 5 x 10^k), so every tick is a round number.
function niceStep(v) {
  const raw = Math.max(v, 1) / 4;
  const p = Math.pow(10, Math.floor(Math.log10(raw)));
  for (const m of [1, 2, 5, 10]) if (m * p >= raw) return Math.max(1, m * p);
  return 10 * p;
}
function niceMax(v) {
  const step = niceStep(v);
  return Math.max(step, Math.ceil(Math.max(v, 1) / step) * step);
}
function ticks(max) {
  const step = niceStep(max);
  const out = [];
  for (let t = 0; t <= max + 1e-9; t += step) out.push(t);
  return out;
}

function dataTable(headers, rows) {
  return h("details", {}, h("summary", {}, "Show data table"),
    h("div", { class: "table-wrap" }, h("table", {},
      h("thead", {}, h("tr", {}, headers.map((x, i) => h("th", { class: i ? "n" : null, scope: "col" }, x)))),
      h("tbody", {}, rows.map((r) => h("tr", {}, r.map((c, i) => h("td", { class: i ? "n" : null }, String(c)))))))));
}

function tooltip(container) {
  const tip = h("div", { class: "tip", role: "presentation" });
  container.append(tip);
  return {
    show(x, y, title, rows) {
      tip.replaceChildren(h("div", { class: "t" }, title), ...rows.map(([k, v]) => h("div", { class: "r" }, h("span", {}, k), h("b", {}, v))));
      tip.classList.add("on");
      const cw = container.clientWidth;
      const tw = tip.offsetWidth;
      tip.style.left = Math.min(Math.max(8, x + 14), cw - tw - 8) + "px";
      tip.style.top = Math.max(8, y - 10) + "px";
    },
    hide() { tip.classList.remove("on"); },
  };
}

/**
 * Line chart over ordered checkpoints (single series).
 * points: [{label, sub, value}]; fmt: value formatter for ticks/tooltip.
 */
export function lineChart({ title, subtitle, points, fmt = int, unit = "", height = 170 }) {
  const box = h("figure", { class: "chart", style: { margin: 0 } });
  box.append(h("h3", {}, title));
  if (subtitle) box.append(h("p", { class: "chart-sub" }, subtitle));
  const W = 360, H = height, L = 44, R = 30, T = 12, B = 26;
  const max = niceMax(Math.max(...points.map((p) => p.value), 0));
  const x = (i) => (points.length === 1 ? L + (W - L - R) / 2 : L + (i * (W - L - R)) / (points.length - 1));
  const y = (v) => T + (H - T - B) * (1 - v / max);
  const svg = s("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": `${title}: ` + points.map((p) => `${p.label} ${fmt(p.value)}`).join(", ") });
  const grid = s("g", { class: "grid" });
  const axis = s("g", { class: "axis" });
  for (const t of ticks(max)) {
    grid.append(s("line", { x1: L, x2: W - R + 6, y1: y(t), y2: y(t), class: t === 0 ? "base" : null }));
    axis.append(s("text", { x: L - 8, y: y(t) + 4, "text-anchor": "end" }, compact(t)));
  }
  const step = Math.max(1, Math.ceil(points.length / 5));
  points.forEach((p, i) => {
    if (i % step === 0 || i === points.length - 1)
      axis.append(s("text", { x: x(i), y: H - 6, "text-anchor": points.length === 1 ? "middle" : i === 0 ? "start" : i === points.length - 1 ? "end" : "middle" }, p.label));
  });
  svg.append(grid, axis);
  if (points.length > 1) {
    const d = points.map((p, i) => `${i ? "L" : "M"}${x(i)},${y(p.value)}`).join("");
    svg.append(s("path", { d: d + `L${x(points.length - 1)},${y(0)}L${x(0)},${y(0)}Z`, fill: ACCENT, opacity: 0.1 }));
    svg.append(s("path", { d, fill: "none", stroke: ACCENT, "stroke-width": 2, "stroke-linejoin": "round", "stroke-linecap": "round" }));
  }
  const last = points[points.length - 1];
  if (last) {
    const li = points.length - 1;
    svg.append(s("circle", { cx: x(li), cy: y(last.value), r: 5, fill: ACCENT, stroke: SURFACE, "stroke-width": 2 }));
    svg.append(s("text", { class: "val", x: x(li) + (points.length === 1 ? 10 : -2), y: y(last.value) - 10, "text-anchor": points.length === 1 ? "start" : "end" }, fmt(last.value) + unit));
  }
  // hover layer: crosshair + tooltip
  const cross = s("line", { y1: T, y2: H - B, stroke: "#5b605b", "stroke-width": 1, opacity: 0 });
  const dot = s("circle", { r: 5, fill: ACCENT, stroke: SURFACE, "stroke-width": 2, opacity: 0 });
  svg.append(cross, dot);
  const hit = s("rect", { x: L - 10, y: 0, width: W - L - R + 20, height: H, fill: "transparent" });
  svg.append(hit);
  box.append(svg);
  const tip = tooltip(box);
  const nearest = (evt) => {
    const r = svg.getBoundingClientRect();
    const px = ((evt.clientX - r.left) / r.width) * W;
    let best = 0;
    points.forEach((_, i) => { if (Math.abs(x(i) - px) < Math.abs(x(best) - px)) best = i; });
    return { i: best, r };
  };
  hit.addEventListener("pointermove", (evt) => {
    const { i, r } = nearest(evt);
    const p = points[i];
    cross.setAttribute("x1", x(i)); cross.setAttribute("x2", x(i)); cross.setAttribute("opacity", 1);
    dot.setAttribute("cx", x(i)); dot.setAttribute("cy", y(p.value)); dot.setAttribute("opacity", 1);
    const bx = box.getBoundingClientRect();
    tip.show(r.left - bx.left + (x(i) / W) * r.width, r.top - bx.top + (y(p.value) / H) * r.height, p.sub || p.label, [[title, fmt(p.value) + unit]]);
  });
  hit.addEventListener("pointerleave", () => { tip.hide(); cross.setAttribute("opacity", 0); dot.setAttribute("opacity", 0); });
  box.append(dataTable(["Checkpoint", title], points.map((p) => [p.sub || p.label, fmt(p.value) + unit])));
  return box;
}

/**
 * Vertical column chart (single series). bars: [{label, sub, value}]
 */
export function columnChart({ title, subtitle, bars, fmt = int, height = 190 }) {
  const box = h("figure", { class: "chart", style: { margin: 0 } });
  box.append(h("h3", {}, title));
  if (subtitle) box.append(h("p", { class: "chart-sub" }, subtitle));
  const W = 560, H = height, L = 48, R = 12, T = 18, B = 28;
  const max = niceMax(Math.max(...bars.map((b) => b.value), 0));
  const band = (W - L - R) / Math.max(bars.length, 1);
  const bw = Math.min(24, band * 0.6);
  const y = (v) => T + (H - T - B) * (1 - v / max);
  const svg = s("svg", { viewBox: `0 0 ${W} ${H}`, role: "img", "aria-label": `${title}: ` + bars.map((b) => `${b.label} ${fmt(b.value)}`).join(", ") });
  const grid = s("g", { class: "grid" });
  const axis = s("g", { class: "axis" });
  for (const t of ticks(max)) {
    grid.append(s("line", { x1: L, x2: W - R, y1: y(t), y2: y(t), class: t === 0 ? "base" : null }));
    axis.append(s("text", { x: L - 8, y: y(t) + 4, "text-anchor": "end" }, compact(t)));
  }
  svg.append(grid, axis);
  const tip = tooltip(box);
  const step = Math.max(1, Math.ceil(bars.length / 8));
  bars.forEach((b, i) => {
    const cx = L + band * i + band / 2;
    const top = y(b.value), base = y(0);
    const hgt = Math.max(0, base - top);
    if (hgt > 0) {
      const r = Math.min(4, hgt, bw / 2);
      const x0 = cx - bw / 2;
      svg.append(s("path", { fill: ACCENT, d: `M${x0},${base}V${top + r}Q${x0},${top} ${x0 + r},${top}H${x0 + bw - r}Q${x0 + bw},${top} ${x0 + bw},${top + r}V${base}Z` }));
    }
    if (bars.length <= 12) svg.append(s("text", { class: "val", x: cx, y: top - 5, "text-anchor": "middle" }, fmt(b.value)));
    if (i % step === 0) axis.append(s("text", { x: cx, y: H - 8, "text-anchor": "middle" }, b.label));
    const hit = s("rect", { x: cx - band / 2, y: T, width: band, height: H - T - B, fill: "transparent", tabindex: 0, role: "img", "aria-label": `${b.sub || b.label}: ${fmt(b.value)}` });
    const show = (evt) => {
      const bx = box.getBoundingClientRect();
      const r = svg.getBoundingClientRect();
      tip.show(r.left - bx.left + (cx / W) * r.width, r.top - bx.top + (top / H) * r.height, b.sub || b.label, [[title, fmt(b.value)]]);
    };
    hit.addEventListener("pointerenter", show);
    hit.addEventListener("focus", show);
    hit.addEventListener("pointerleave", () => tip.hide());
    hit.addEventListener("blur", () => tip.hide());
    svg.append(hit);
  });
  box.append(svg);
  box.append(dataTable(["", title], bars.map((b) => [b.sub || b.label, fmt(b.value)])));
  return box;
}
