// ---------- Lo que se cambia a mano
// PayPal: el correo de la cuenta. Yape y Plin: la imagen de cada QR.
// Lo que quede vacío no sale. Si está todo vacío, la página no enseña el recuadro de donaciones.
const DONAR = { paypal: ["juanchavarriacastillo", "gmail.com"].join("@"), yape: "imagenes/yape.png", plin: "imagenes/plin.png" };
// Peso y huella de lo que se descarga. Los escribe instalador/publica.py
const DESCARGA = { instalador: "43 MB", datos: "30 MB", huella: "1267e75a83495ec40c5251dcce0be647bab01c38929818d1673fb2cdaf6c1326" };

// ---------- Ayudas que usan los demás guiones (secciones.js, explorador.js, graficas.js)
const $ = (s, d = document) => d.querySelector(s), $$ = (s, d = document) => [...d.querySelectorAll(s)];
const QUIETO = matchMedia("(prefers-reduced-motion:reduce)").matches;
const ANCHA = matchMedia("(min-width:900px)");
const svg = (n, a = {}, padre) => { const e = document.createElementNS("http://www.w3.org/2000/svg", n); for (const k in a) e.setAttribute(k, a[k]); return padre ? padre.appendChild(e) : e; };
// Carga un archivo de datos una sola vez
const carga = (() => { const ya = {}; return s => ya[s] ??= new Promise((si, no) => { const e = document.createElement("script"); e.src = s; e.onload = si; e.onerror = no; document.head.append(e); }); })();
// Llama a f la primera vez que el elemento se acerca a la pantalla
const alVer = (e, f, margen = "0px 0px -12% 0px") => { if (!e) return; const o = new IntersectionObserver(v => { if (v.some(x => x.isIntersecting)) { o.disconnect(); f(e); } }, { rootMargin: margen }); o.observe(e); };
// Flechas del teclado en un grupo de botones
const flechas = (bs, ir) => bs.forEach((b, i) => b.addEventListener("keydown", v => { const k = { ArrowRight: i + 1, ArrowDown: i + 1, ArrowLeft: i - 1, ArrowUp: i - 1, Home: 0, End: bs.length - 1 }[v.key]; if (k === undefined) return; v.preventDefault(); ir((k + bs.length) % bs.length, true); }));

// ---------- Descargas y donaciones
$$("[data-peso]").forEach(e => { if (DESCARGA[e.dataset.peso]) e.textContent = DESCARGA[e.dataset.peso]; });
$("[data-huella]").textContent = DESCARGA.huella || "se publica con cada versión";
if (DONAR.paypal || DONAR.yape || DONAR.plin) {
  $("#donar").hidden = $("#apoya").hidden = false;
  if (DONAR.paypal) {
    const caja = $("#paypal"), b = $("button", caja); caja.hidden = false; $(".correo", caja).textContent = DONAR.paypal;
    b.addEventListener("click", async () => {
      try { await navigator.clipboard.writeText(DONAR.paypal); b.textContent = "Correo copiado"; setTimeout(() => b.textContent = "Copiar correo", 2500); }
      catch { getSelection().selectAllChildren($(".correo", caja)); }
    });
  }
  for (const k of ["yape", "plin"]) if (DONAR[k]) { const a = $("#" + k); Object.assign(a, { href: DONAR[k], download: `YakuSheds-${k}.png`, hidden: false }); $("img", a).src = DONAR[k]; }
}

// ---------- Menú de pantallas chicas
{
  const b = $(".abre-menu"), m = $("#menu"); b.hidden = false;
  const pon = v => { m.hidden = !v; b.setAttribute("aria-expanded", v); document.body.style.overflow = v ? "hidden" : ""; if (v) m.style.top = $("#barra").offsetHeight + "px"; };
  b.onclick = () => pon(m.hidden);
  m.addEventListener("click", e => e.target.closest("a") && pon(false));
  addEventListener("keydown", e => { if (e.key === "Escape" && !m.hidden) { pon(false); b.focus(); } });
  matchMedia("(min-width:1180px)").addEventListener("change", e => e.matches && pon(false));
}

// ---------- El cauce: cada sección le entra como un afluente y lo engrosa. Lo azul es lo recorrido
const SECCIONES = $$("#menu a").map(a => ({ id: a.hash.slice(1), nombre: a.lastChild.textContent, e: $(a.hash) }));
{
  const nav = $("#cauce"), n = SECCIONES.length, enlaces = SECCIONES.map((s, i) => {
    const a = nav.appendChild(document.createElement("a"));
    a.href = "#" + s.id; a.innerHTML = `${String(i + 1).padStart(2, "0")}<span>${s.nombre}</span>`; return a;
  });
  const S = svg("svg", { "aria-hidden": "true" }, nav), clip = svg("rect", { x: -10, y: 0, width: 90 }, svg("clipPath", { id: "agua" }, svg("defs", {}, S)));
  const fondo = svg("g", {}, S), corre = svg("g", { class: "corre", "clip-path": "url(#agua)" }, S), boca = svg("circle", { r: 6 }, S);
  let Y = [], alto = 0;
  const X = y => 22 + 3.2 * Math.sin(y / 31) + 1.6 * Math.sin(y / 13);
  const dibuja = () => {
    alto = nav.clientHeight; if (!alto) return;
    const a = 92, b = alto - 44; Y = SECCIONES.map((_, i) => a + (b - a) * i / (n - 1));
    enlaces.forEach((e, i) => e.style.top = Y[i] + "px");
    for (const g of [fondo, corre]) {
      g.replaceChildren();
      Y.forEach((y, i) => {
        const de = i ? Y[i - 1] : 0, p = []; for (let t = de; t < y; t += 5) p.push(`${X(t).toFixed(1)} ${t.toFixed(1)}`); p.push(`${X(y).toFixed(1)} ${y}`);
        svg("path", { d: "M" + p.join("L"), "stroke-width": 1.4 + i * .46 }, g);
        const l = i % 2 ? 1 : -1; if (i) svg("path", { d: `M${X(y) + l * 13} ${y - 25}q${-l * 2} 11 ${-l * 7} 14t${-l * 6} 11`, "stroke-width": 1.3 }, g);
      });
    }
    boca.setAttribute("cx", X(Y[n - 2])); boca.setAttribute("cy", Y[n - 2]);
  };
  let espera = false;
  const mueve = () => {
    espera = false;
    const y = scrollY, h = innerHeight, tope = document.documentElement.scrollHeight - h, linea = y + h * .42;
    document.body.style.setProperty("--p", tope > 0 ? y / tope : 0);
    $("#barra").classList.toggle("baja-ya", y > 8);
    const t = SECCIONES.map(s => s.e.getBoundingClientRect().top + y); let i = t.findLastIndex(v => v <= linea); if (i < 0) i = 0; if (y >= tope - 4) i = n - 1;
    enlaces.forEach((e, k) => k === i ? e.setAttribute("aria-current", "true") : e.removeAttribute("aria-current"));
    $$(".enlaces a").forEach(a => a.hash === "#" + SECCIONES[i].id ? a.setAttribute("aria-current", "true") : a.removeAttribute("aria-current"));
    if (alto) { const de = t[i], a = t[i + 1] ?? document.documentElement.scrollHeight, f = Math.min(1, Math.max(0, (linea - de) / (a - de))); clip.setAttribute("height", i < n - 1 ? Y[i] + (Y[i + 1] - Y[i]) * f : alto); }
    escena?.(y);
  };
  let escena = null;
  const pide = () => { if (!espera) { espera = true; requestAnimationFrame(mueve); } };

  // ---------- La portada: las capas del mapa se separan y vuelven a la ventana
  {
    const e = $("#escena"), b = $("#separa"), base = $(".base", e); let pedido = false;
    const pon = v => { pedido = v; e.classList.remove("quieta"); e.style.removeProperty("--a"); e.classList.toggle("suelta", v); b.textContent = v ? "Juntar las capas" : "Separar las capas"; b.setAttribute("aria-pressed", v); };
    b.hidden = false; b.onclick = () => pon(!pedido);
    if (!QUIETO) {
      e.classList.add("suelta", "quieta");
      const baja = () => setTimeout(() => { e.classList.remove("quieta"); requestAnimationFrame(() => e.classList.remove("suelta")); }, 750);
      base.complete ? baja() : base.addEventListener("load", baja, { once: true });
      // La gráfica del hidrograma se mueve apenas al bajar
      escena = y => y < 1400 && e.style.setProperty("--s", Math.min(1, y / 700));
    }
  }
  addEventListener("scroll", pide, { passive: true }); addEventListener("resize", () => { dibuja(); pide(); });
  dibuja(); mueve(); addEventListener("load", mueve);
}

// ---------- Entradas al bajar: titulares, líneas, imágenes y contadores
{
  $$(".ventana-entera img, .muro a, .caso figure a, .trazable img").forEach(e => e.classList.add("abre"));
  // Se mira el elemento que los contiene: uno recortado del todo no cuenta como visible
  const esperan = new Map(), o = new IntersectionObserver(v => v.forEach(x => { if (x.boundingClientRect.top < innerHeight * .91) { esperan.get(x.target).forEach(e => e.classList.add("ya")); o.unobserve(x.target); } }), { rootMargin: "0px 0px -9% 0px" });
  $$(".sube, .estacion, .abre").forEach(e => { const p = e.parentElement; esperan.has(p) ? esperan.get(p).push(e) : esperan.set(p, [e]); });
  esperan.forEach((_, p) => o.observe(p));
  const cuenta = e => {
    const fin = +e.dataset.cuenta, d = +(e.dataset.dec || 0), t0 = performance.now(), dura = 1300;
    const paso = t => { const f = Math.min(1, (t - t0) / dura); e.textContent = (fin * (1 - (1 - f) ** 4)).toFixed(d); if (f < 1) requestAnimationFrame(paso); };
    requestAnimationFrame(paso);
  };
  if (!QUIETO) $$("[data-cuenta]").forEach(e => alVer(e, cuenta));
}

// ---------- Contador de visitas ----------
// Lo lleva Abacus (abacus.jasoncameron.dev), gratuito y sin cuenta. Suma una vez por visita, no por recarga.
// Solo cuenta en la página publicada. Si el servicio no responde, el contador no sale.
if (location.hostname === "blocks37.github.io") (async () => {
  let vista = false; try { vista = sessionStorage.getItem("visita") === "1"; } catch {}
  try {
    const r = await fetch(`https://abacus.jasoncameron.dev/${vista ? "get" : "hit"}/blocks37.github.io/yakusheds`, { referrerPolicy: "no-referrer" });
    const { value } = await r.json(); if (!r.ok || !Number.isFinite(value)) return;
    try { sessionStorage.setItem("visita", "1"); } catch {}
    const v = $("#visitas"); $("b", v).textContent = value.toLocaleString("es-PE"); $("span", v).textContent = value === 1 ? "visita" : "visitas"; v.hidden = false;
  } catch {}
})();
