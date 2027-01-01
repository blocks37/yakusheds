// Las gráficas de Validación y del caso de estudio. Los números están en datos.js y fichas.js
{
  const globo = (caja) => { const g = caja.appendChild(document.createElement("div")); g.className = "globo"; return { pon(x, y, h) { g.innerHTML = h; g.style.opacity = 1; const w = caja.clientWidth; g.style.left = Math.min(w - g.offsetWidth, Math.max(0, x - g.offsetWidth / 2)) + "px"; g.style.top = y - g.offsetHeight - 12 + "px"; }, quita() { g.style.opacity = 0; } }; };
  const texto = (s, x, y, t, a = {}) => { const e = svg("text", { x, y, ...a }, s); e.textContent = t; return e; };
  const crece = (e, de, a, attr, ms = 900, espera = 0) => { if (QUIETO) return e.setAttribute(attr, a); e.setAttribute(attr, de); const t0 = performance.now() + espera, p = t => { const f = Math.min(1, Math.max(0, (t - t0) / ms)), k = 1 - (1 - f) ** 4; e.setAttribute(attr, de + (a - de) * k); if (f < 1) requestAnimationFrame(p); }; requestAnimationFrame(p); };
  // En pantallas chicas la letra crece para que se lea igual
  const lienzo = (caja, w, h, rotulo) => { const s = svg("svg", { viewBox: `0 0 ${w} ${h}`, role: "img", "aria-label": rotulo }, caja); s.style.fontSize = Math.max(13, 13.5 * w / caja.clientWidth).toFixed(1) + "px"; return s; };

  // ---------- Área
  alVer($("#g-area"), c => {
    const s = lienzo(c, 640, 150, "Área en Antapucro: 951.5 kilómetros cuadrados con YakuSheds y 950.4 según CAMELS-PE");
    [["YakuSheds", 951.5, "#0071ad"], ["CAMELS-PE", 950.4, "#9dbbc6"]].forEach(([n, v, f], i) => { const y = 14 + i * 66; texto(s, 0, y + 1, n, { class: "fuerte" }); crece(svg("rect", { x: 0, y: y + 10, height: 26, width: 0, fill: f }, s), 0, v / 951.5 * 540, "width", 1000, i * 120); texto(s, v / 951.5 * 540 + 10, y + 28, `${v} km²`, { class: "fuerte" }); });
  });

  // ---------- KGE de cada modelo en los años de comprobación
  alVer($("#g-kge"), c => carga("estilo/datos.js").then(() => {
    const W = 640, chica = c.clientWidth < 480, x = v => 76 + (v + .41) / 1.41 * 494, M = [...DATOS.modelos].sort((a, b) => b[2] - a[2]), s = lienzo(c, W, 74 + M.length * 42, "KGE en la comprobación: " + M.map(m => `${m[0]} ${m[2].toFixed(2)}`).join(", "));
    const h = 24 + M.length * 42; for (const [v, t, an] of [[-.41, chica ? "−0.41" : "−0.41, el caudal medio", "start"], [1, "1, perfecto", "end"]]) { svg("line", { x1: x(v), x2: x(v), y1: 6, y2: h, class: "eje" }, s); texto(s, x(v), h + 22, t, { "text-anchor": an }); }
    svg("line", { x1: x(0), x2: x(0), y1: 6, y2: h, class: "eje", "stroke-dasharray": "3 4" }, s); texto(s, x(0), h + 22, "0", { "text-anchor": "middle" });
    M.forEach(([n, , v], i) => { const y = 26 + i * 42, f = i ? "#9dbbc6" : "#0071ad"; texto(s, 64, y + 5, n, { class: "fuerte", "text-anchor": "end" }); crece(svg("rect", { x: x(-.41), y: y - 2, height: 4, width: 0, fill: f }, s), 0, x(v) - x(-.41), "width", 900, i * 100); crece(svg("circle", { cx: x(-.41), cy: y, r: 8, fill: f }, s), x(-.41), x(v), "cx", 900, i * 100); texto(s, x(v) + 16, y + 5, v.toFixed(2), { class: "fuerte" }); });
  }));

  // ---------- Peor diferencia de cada método con la segunda implementación
  alVer($("#g-dif"), c => carga("estilo/fichas.js").then(() => {
    const nombre = Object.fromEntries(METODOS.flatMap(([, ms]) => ms.map(m => [m[0], m[1]]))), P = Object.entries(FICHAS).filter(([, f]) => f.c).map(([id, f]) => ({ n: nombre[id], v: f.c[0], d: f.c[1], k: f.c[1] ? Math.max(-16, Math.floor(Math.log10(f.c[1]) + 1e-9)) : -17 }));
    const W = 640, chica = c.clientWidth < 480, H = chica ? 292 : 270, piso = 222, x = k => 20 + (k + 17) * 37.5, s = lienzo(c, W, H, `Peor diferencia relativa de ${P.length} métodos. ${P.filter(p => p.d < 1e-6).length} quedan por debajo de una millonésima`), g = globo(c), col = {};
    svg("line", { x1: 0, x2: W, y1: piso + 8, y2: piso + 8, class: "eje" }, s);
    P.sort((a, b) => a.k - b.k).forEach((p, i) => { const q = col[p.k] = (col[p.k] ?? -1) + 1, e = svg("circle", { cx: x(p.k) + (q % 2) * 10 - 5, cy: piso - Math.floor(q / 2) * 10, r: 4.1, fill: p.k < -6 ? "#0071ad" : "#7aa3b5" }, s); if (!QUIETO) { e.style.opacity = 0; e.style.transition = `opacity .3s ${i * 6}ms`; requestAnimationFrame(() => requestAnimationFrame(() => e.style.opacity = 1)); }
      e.addEventListener("pointerenter", () => { const r = e.getBoundingClientRect(), b = c.getBoundingClientRect(); g.pon(r.left - b.left + 4, r.top - b.top, `<b>${p.n}</b>${p.v} ${p.v === 1 ? "valor" : "valores"}, peor diferencia ${p.d ? p.d.toExponential(0).replace("e", " × 10^").replace("-", "−") : "0"}`); }); e.addEventListener("pointerleave", () => g.quita()); });
    for (const [k, t] of [[-17, "0"], ...(chica ? [] : [[-16, "10⁻¹⁶"]]), [-12, "10⁻¹²"], [-6, "10⁻⁶"], [-2, "10⁻²"]]) texto(s, x(k), piso + (chica ? 34 : 27), t, { "text-anchor": "middle" });
    texto(s, 0, H - 4, "Peor diferencia relativa de cada método", { class: "fuerte" });
  }));

  // ---------- Caudal medido y simulado, por semanas
  alVer($("#g-caudal"), c => carga("estilo/datos.js").then(() => {
    const D = DATOS.caudal, N = D.obs.length, t0 = Date.parse(D.inicio + "T00:00:00Z"), dia = 864e5, fecha = i => new Date(t0 + i * 7 * dia), chica = !ANCHA.matches;
    const W = chica ? 700 : 1200, H = chica ? 400 : 380, L = 44, B = 34, T = 40, x = i => L + i / (N - 1) * (W - L - 6), y = v => H - B - v / 70 * (H - B - T), deF = f => (Date.parse(f) - t0) / dia / 7;
    const s = lienzo(c, W, H, "Caudal semanal medido y simulado con HBV en Antapucro, de 2014 a 2025"), g = globo(c);
    s.style.fontSize = chica ? "19px" : "15px";
    const ca = x(deF("2018-09-01")), cb = x(deF("2022-08-31")); svg("rect", { x: ca, y: T - 14, width: cb - ca, height: H - B - T + 14, fill: "#d8e9ee" }, s); texto(s, ca + 8, T + 6, "Años de calibración");
    for (const v of [0, 20, 40, 60]) { svg("line", { x1: L, x2: W, y1: y(v), y2: y(v), class: "eje" }, s); texto(s, L - 8, y(v) + 5, v, { "text-anchor": "end" }); }
    texto(s, 0, 15, "m³/s"); for (let a = 2015; a <= 2025; a += chica ? 2 : 1) texto(s, x(deF(a + "-01-01")), H - 8, a, { "text-anchor": "middle" });
    const traza = (v) => { let d = "", sube = true; v.forEach((q, i) => { if (q === null) { sube = true; return; } d += `${sube ? "M" : "L"}${x(i).toFixed(1)} ${y(q).toFixed(1)}`; sube = false; }); return d; };
    const sim = svg("path", { d: traza(D.sim), fill: "none", stroke: "#0088cc", "stroke-width": 1.8, "stroke-linejoin": "round" }, s), obs = svg("path", { d: traza(D.obs), fill: "none", stroke: "#0e2e4b", "stroke-width": 1.8, "stroke-linejoin": "round" }, s);
    if (!QUIETO) { const cl = svg("rect", { x: 0, y: 0, width: 0, height: H }, svg("clipPath", { id: "corre-caudal" }, svg("defs", {}, s))); for (const e of [sim, obs]) e.setAttribute("clip-path", "url(#corre-caudal)"); crece(cl, L, W, "width", 1900); }
    const ley = W - (chica ? 300 : 232); for (const [dx, col, t] of [[0, "#0e2e4b", "Medido"], [chica ? 120 : 92, "#0088cc", "Simulado, HBV"]]) { svg("line", { x1: ley + dx, x2: ley + dx + 20, y1: 11, y2: 11, stroke: col, "stroke-width": 3 }, s); texto(s, ley + dx + 27, 16, t, { class: "fuerte" }); }
    const raya = svg("line", { y1: T - 14, y2: H - B, stroke: "#4a6374", "stroke-width": 1, opacity: 0 }, s);
    const lee = e => { const r = s.getBoundingClientRect(), i = Math.min(N - 1, Math.max(0, Math.round(((e.clientX - r.left) / r.width * W - L) / (W - L - 6) * (N - 1)))); raya.setAttribute("x1", x(i)); raya.setAttribute("x2", x(i)); raya.setAttribute("opacity", 1); const f = fecha(i).toLocaleDateString("es-PE", { day: "numeric", month: "long", year: "numeric", timeZone: "UTC" }); g.pon(x(i) / W * r.width, y(Math.max(D.obs[i] ?? 0, D.sim[i] ?? 0)) / H * r.height, `<b>Semana del ${f}</b>Medido: ${D.obs[i] === null ? "sin dato" : D.obs[i].toFixed(1) + " m³/s"}<br>Simulado: ${D.sim[i] === null ? "sin dato" : D.sim[i].toFixed(1) + " m³/s"}`); };
    s.addEventListener("pointermove", lee); s.addEventListener("pointerdown", lee); s.addEventListener("pointerleave", () => { g.quita(); raya.setAttribute("opacity", 0); });
  }));

  // ---------- El río Lurín: cada tramo enciende la cuenca que le llega
  alVer($("#rio"), R => carga("estilo/lurin.js").then(() => {
    const T = RED.tramos, hijos = T.map(() => []); T.forEach((t, i) => { if (t.d) hijos[t.d - 1].push(i); });
    R.setAttribute("viewBox", `-14 -14 ${RED.w + 28} ${RED.h + 28}`);
    const lad = T.map(t => svg("path", { d: t.l, class: "ladera" }, R)), rio = T.map(t => svg("path", { d: t.r, class: "cauce-r", "stroke-width": (1.6 + Math.sqrt(t.a) / 5.5).toFixed(1) }, R));
    for (const [x, y, t, a] of [[RED.antapucro[0] - 126, RED.antapucro[1] - 30, "Antapucro", 0], [150, 470, "Río Lurín", -51], [84, 618, "Océano Pacífico", 0]]) texto(R, x, y, t, { transform: `rotate(${a} ${x} ${y})` });
    const punto = svg("circle", { r: 11, class: "punto" }, R), arriba = i => [i, ...hijos[i].flatMap(arriba)], sale = t => t.r.slice(1).split("L").pop().split(" ").map(Number);
    const pon = i => { const q = new Set(arriba(i)); lad.forEach((e, k) => e.classList.toggle("on", q.has(k))); rio.forEach((e, k) => e.classList.toggle("on", q.has(k))); const [x, y] = sale(T[i]); punto.style.transform = `translate(${x}px,${y}px)`;
      $("#rio-area").textContent = (i === RED.t_antapucro ? 951.5 : T[i].a).toLocaleString("en-US", { minimumFractionDigits: 1, maximumFractionDigits: 1 }).replace(",", " ") + " km²"; $("#rio-lugar").textContent = i === RED.t_antapucro ? "llegan a Antapucro" : i === 0 ? "llegan al mar" : "llegan a este punto"; };
    let fijo = RED.t_antapucro;
    T.forEach((t, i) => { const e = svg("path", { d: t.r, class: "toque" }, R); e.addEventListener("pointerenter", v => v.pointerType === "mouse" && pon(i)); e.addEventListener("click", () => pon(fijo = i)); });
    R.addEventListener("pointerleave", () => pon(fijo)); pon(fijo);
  }), "500px 0px");

  // ---------- La descarga: la red entera baja hacia el botón
  alVer($("#red"), R => carga("estilo/lurin.js").then(() => {
    R.setAttribute("viewBox", `0 0 ${RED.w} ${RED.h}`);
    const T = RED.tramos, orden = T.map((t, i) => [t, i]).sort((a, b) => a[0].a - b[0].a);
    orden.forEach(([t], k) => { const e = svg("path", { d: t.r, "stroke-width": (.9 + Math.sqrt(t.a) / 6).toFixed(1) }, R); if (QUIETO) return; const l = e.getTotalLength(); e.style.strokeDasharray = l; e.style.strokeDashoffset = l; e.style.transition = `stroke-dashoffset .9s ${k / orden.length * 1.7}s cubic-bezier(.4,0,.3,1)`; requestAnimationFrame(() => requestAnimationFrame(() => e.style.strokeDashoffset = 0)); });
  }), "0px 0px -20% 0px");
}
