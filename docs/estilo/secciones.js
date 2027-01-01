// Lo que se toca dentro de cada sección: módulos, etapas, resultados y visor de capturas

// ---------- Módulos: una lista a la izquierda y su panel a la derecha; en el celular, un acordeón
{
  const M = $$(".modulo"), B = M.map(m => $("button", m));
  const pon = (i, foco) => {
    const cierra = !ANCHA.matches && M[i].classList.contains("on");
    M.forEach((m, k) => { const v = k === i && !cierra; m.classList.toggle("on", v); B[k].setAttribute("aria-expanded", v); });
    if (foco) B[i].focus();
  };
  B.forEach((b, i) => b.addEventListener("click", () => { pon(i); if (!ANCHA.matches && b.getBoundingClientRect().top < 70) b.scrollIntoView({ block: "start" }); }));
  flechas(B, (i, foco) => ANCHA.matches ? pon(i, foco) : B[i].focus());
  ANCHA.addEventListener("change", () => { if (!M.some(m => m.classList.contains("on"))) pon(0); });
}

// ---------- Las seis etapas
{
  const raiz = $("#etapas"), T = $$("[role=tab]", raiz), V = $$(".vista", raiz), [antes, sigue] = $$(".paso-nav button", raiz); let en = 0;
  const pon = (i, foco) => {
    en = i; raiz.style.setProperty("--e", i);
    T.forEach((t, k) => { t.setAttribute("aria-selected", k === i); t.tabIndex = k === i ? 0 : -1; t.classList.toggle("ya", k < i); });
    V.forEach((v, k) => v.classList.toggle("on", k === i));
    antes.disabled = i === 0; sigue.disabled = i === T.length - 1;
    const l = $(".linea", raiz); if (l.scrollWidth > l.clientWidth) l.scrollTo({ left: T[i].parentElement.offsetLeft - 20, behavior: QUIETO ? "auto" : "smooth" });
    if (foco) T[i].focus();
  };
  T.forEach((t, i) => t.addEventListener("click", () => pon(i))); flechas(T, pon);
  $(".paso-nav", raiz).hidden = false; antes.onclick = () => pon(en - 1); sigue.onclick = () => pon(en + 1);
  // Pasar con el dedo
  let x0 = null; const c = $(".vistas", raiz);
  c.addEventListener("touchstart", e => x0 = e.touches[0].clientX, { passive: true });
  c.addEventListener("touchend", e => { const d = e.changedTouches[0].clientX - x0; if (Math.abs(d) > 60) { const i = en - Math.sign(d); if (i >= 0 && i < T.length) pon(i); } });
  pon(0);
}

// ---------- Resultados: cada producto señala su documento
{
  const L = $$("#productos li"), mesa = $("#mesa"), D = $$("[data-doc]", mesa);
  const pon = d => { mesa.classList.toggle("mira", !!d); D.forEach(e => e.classList.toggle("on", e.dataset.doc === d)); L.forEach(e => e.classList.toggle("on", e.dataset.doc === d)); };
  L.forEach(l => { l.addEventListener("pointerenter", e => { if (e.pointerType === "mouse") { pon(l.dataset.doc); L.forEach(k => k.classList.toggle("on", k === l)); } }); l.addEventListener("pointerleave", () => pon()); });
}

// ---------- Visor: cualquier enlace con data-ver. Sin guiones, el enlace abre la imagen
{
  const v = $("#visor"), im = $("#visor-img"), lienzo = $("#visor-lienzo"), zoom = $("#visor-zoom"); let G = [], i = 0;
  const acerca = (si, e) => {
    const r = im.getBoundingClientRect(), fx = e ? (e.clientX - r.left) / r.width : .5, fy = e ? (e.clientY - r.top) / r.height : .5;
    lienzo.classList.toggle("cerca", si); zoom.textContent = si ? "Ver entera" : "Acercar";
    if (si) lienzo.scrollTo({ left: fx * im.offsetWidth - lienzo.clientWidth / 2, top: fy * im.offsetHeight - lienzo.clientHeight / 2, behavior: "instant" });
  };
  const pon = k => {
    i = (k + G.length) % G.length; const a = G[i], [t, ...x] = a.dataset.ver.split(". ");
    acerca(false); im.src = a.href; im.alt = $("img", a).alt;
    $("#visor-n").textContent = G.length > 1 ? `${i + 1} de ${G.length}` : ""; $("#visor-pie").textContent = x.length ? `${t}. ${x.join(". ")}` : t;
    for (const b of ["#visor-antes", "#visor-sigue"]) $(b).style.visibility = G.length > 1 ? "" : "hidden";
    if (G.length > 1) new Image().src = G[(i + 1) % G.length].href;
  };
  document.addEventListener("click", e => {
    const a = e.target.closest("a[data-ver]"); if (!a || e.ctrlKey || e.metaKey || e.shiftKey) return;
    e.preventDefault(); G = $$("a[data-ver]", a.closest("section")); pon(G.indexOf(a)); v.showModal(); document.documentElement.style.overflow = "hidden";
  });
  v.addEventListener("close", () => { document.documentElement.style.overflow = ""; G[i]?.focus({ preventScroll: true }); });
  $("#visor-cierra").onclick = () => v.close(); $("#visor-antes").onclick = () => pon(i - 1); $("#visor-sigue").onclick = () => pon(i + 1);
  zoom.onclick = () => acerca(!lienzo.classList.contains("cerca")); im.onclick = e => acerca(!lienzo.classList.contains("cerca"), e);
  lienzo.onclick = e => e.target === lienzo && v.close();
  v.addEventListener("keydown", e => { if (G.length > 1 && !lienzo.classList.contains("cerca") && (e.key === "ArrowLeft" || e.key === "ArrowRight")) { e.preventDefault(); pon(i + (e.key === "ArrowLeft" ? -1 : 1)); } });
  let x0 = null; lienzo.addEventListener("touchstart", e => x0 = e.touches.length === 1 ? e.touches[0].clientX : null, { passive: true });
  lienzo.addEventListener("touchend", e => { if (x0 === null || lienzo.classList.contains("cerca") || G.length < 2) return; const d = e.changedTouches[0].clientX - x0; if (Math.abs(d) > 60) pon(i - Math.sign(d)); });
}
