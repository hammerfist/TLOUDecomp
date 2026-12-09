// Shared helpers: DOM construction, number/date formatting, tables.
// Everything is built with textContent/attributes (never innerHTML with data), so
// values from the data file can never inject markup.

export function h(tag, attrs = {}, ...children) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v === null || v === undefined || v === false) continue;
    if (k === "class") el.className = v;
    else if (k === "text") el.textContent = v;
    else if (k === "style" && typeof v === "object") Object.assign(el.style, v);
    else if (k.startsWith("on") && typeof v === "function") el.addEventListener(k.slice(2), v);
    else el.setAttribute(k, v === true ? "" : v);
  }
  append(el, children);
  return el;
}

export function append(el, children) {
  for (const c of children.flat(Infinity)) {
    if (c === null || c === undefined || c === false) continue;
    el.append(c instanceof Node ? c : document.createTextNode(String(c)));
  }
  return el;
}

export const svgNS = "http://www.w3.org/2000/svg";
export function s(tag, attrs = {}, ...children) {
  const el = document.createElementNS(svgNS, tag);
  for (const [k, v] of Object.entries(attrs)) if (v !== null && v !== undefined) el.setAttribute(k, v);
  for (const c of children.flat()) if (c) el.append(c instanceof Node ? c : document.createTextNode(String(c)));
  return el;
}

const nf = new Intl.NumberFormat("en-US");
export const int = (n) => (n === null || n === undefined ? "–" : nf.format(Math.round(n)));
export function pct(n, d, digits = 1) {
  if (!d) return "0%";
  const v = (100 * n) / d;
  if (v > 0 && v < Math.pow(10, -digits)) return "<" + Math.pow(10, -digits) + "%";
  return v.toFixed(digits) + "%";
}
export function compact(n) {
  if (n === null || n === undefined) return "–";
  const a = Math.abs(n);
  if (a >= 1e6) return (n / 1e6).toFixed(a >= 1e7 ? 0 : 1).replace(/\.0$/, "") + "M";
  if (a >= 1e4) return (n / 1e3).toFixed(0) + "K";
  return nf.format(n);
}
export function bytes(n) {
  if (n === null || n === undefined) return "–";
  if (n >= 1048576) return (n / 1048576).toFixed(2) + " MB";
  if (n >= 10240) return (n / 1024).toFixed(0) + " KB";
  if (n >= 1024) return (n / 1024).toFixed(1) + " KB";
  return nf.format(n) + " B";
}
export function date(iso, withTime = false) {
  if (!iso) return "–";
  const d = new Date(iso);
  if (isNaN(d)) return iso;
  const opts = { year: "numeric", month: "short", day: "numeric" };
  if (withTime) Object.assign(opts, { hour: "2-digit", minute: "2-digit" });
  return d.toLocaleString("en-GB", opts);
}
export function time(iso) {
  if (!iso) return "";
  const d = new Date(iso);
  return isNaN(d) ? "" : d.toLocaleTimeString("en-GB", { hour: "2-digit", minute: "2-digit" });
}

/** Segmented meter: parts = [{value, cls, label}], total = whole. */
export function meter(parts, total, { tall = false, label = "" } = {}) {
  const el = h("div", { class: "meter" + (tall ? " tall" : ""), role: "img", "aria-label": label ||
    parts.map((p) => `${p.label}: ${int(p.value)} of ${int(total)} (${pct(p.value, total)})`).join("; ") });
  for (const p of parts) {
    if (!p.value || !total) continue;
    el.append(h("span", { class: p.cls, style: { width: Math.max(0.4, (100 * p.value) / total) + "%" }, title: `${p.label}: ${int(p.value)}` }));
  }
  return el;
}

/** Sortable table. columns: [{key, label, num, render(row), sortValue(row)}] */
export function table(columns, rows, { caption, sortKey, sortDir = "desc", rankLabel } = {}) {
  let key = sortKey, dir = sortDir;
  const tbody = h("tbody");
  const headCells = columns.map((c) => {
    const th = h("th", { class: c.num ? "n" : null, scope: "col" });
    if (c.sortable === false) th.textContent = c.label;
    else th.append(h("button", { type: "button", onclick: () => { dir = key === c.key && dir === "desc" ? "asc" : "desc"; key = c.key; draw(); } }, c.label));
    return th;
  });
  if (rankLabel) headCells.unshift(h("th", { scope: "col", class: "n" }, rankLabel));
  const tbl = h("table", {}, caption ? h("caption", { class: "sr-only" }, caption) : null, h("thead", {}, h("tr", {}, headCells)), tbody);
  function draw() {
    const col = columns.find((c) => c.key === key);
    const val = (r) => (col && col.sortValue ? col.sortValue(r) : r[key]);
    const sorted = key ? [...rows].sort((a, b) => {
      const x = val(a), y = val(b);
      const c = typeof x === "string" ? String(x).localeCompare(String(y)) : (x ?? -Infinity) - (y ?? -Infinity);
      return dir === "desc" ? -c : c;
    }) : rows;
    headCells.forEach((th) => th.removeAttribute("aria-sort"));
    const idx = columns.findIndex((c) => c.key === key);
    if (idx >= 0) headCells[idx + (rankLabel ? 1 : 0)].setAttribute("aria-sort", dir === "desc" ? "descending" : "ascending");
    tbody.replaceChildren(...sorted.map((r, i) => {
      const tds = columns.map((c) => {
        const v = c.render ? c.render(r) : r[c.key];
        return h("td", { class: [c.num ? "n" : "", c.cls || ""].join(" ").trim() || null }, v instanceof Node ? v : String(v ?? "–"));
      });
      if (rankLabel) tds.unshift(h("td", { class: "n" }, h("span", { class: "rank" }, String(i + 1).padStart(2, "0"))));
      return h("tr", {}, tds);
    }));
  }
  draw();
  return h("div", { class: "table-wrap" }, tbl);
}

export function statusLabel(s) {
  return { complete: "Complete", "follow-ups": "Follow-ups", active: "Active", "not-started": "Not started",
    unmapped: "Unmapped", "in-progress": "In progress", planned: "Planned" }[s] || s;
}
