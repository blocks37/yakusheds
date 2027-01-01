// Explorador de métodos. La lista está en metodos.js y las fichas en fichas.js, que se baja al acercarse a la sección.
// Las dos las escribe docs/herramientas/construye.py desde el programa.
{
  const llano = s => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
  const TODOS = METODOS.flatMap(([g, ms]) => ms.map(([id, n, p]) => ({ id, n, p, g, t: llano(`${n} ${p} ${g}`) })));
  const q = $("#q"), lista = $("#lista"), ficha = $("#ficha"), regla = $$("#regla button"); let grupo = "", elegido = "";
  const limpia = s => s.replace(/[&<>]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;" }[c]));
  // Letras elevadas y bajas que no todas las fuentes tienen
  const SUB = { "ᵢ": "i", "ⱼ": "j", "ᵤ": "u", "ₐ": "a", "ₑ": "e", "ₔ": "e", "ₖ": "k", "ₘ": "m", "ₙ": "n", "ₚ": "p", "ₛ": "s", "ₜ": "t", "₊": "+", "₋": "−" }, SOBRE = { "ᵃ": "a", "ᵇ": "b", "ᵏ": "k", "ᵐ": "m", "ᵖ": "p", "ˣ": "x", "⁺": "+", "⁻": "−" };
  const formula = s => limpia(s).replace(/[ᵢⱼᵤₐₑₔₖₘₙₚₛₜ₊₋]/g, c => `<sub>${SUB[c]}</sub>`).replace(/[ᵃᵇᵏᵐᵖˣ⁺⁻]/g, c => `<sup>${SOBRE[c]}</sup>`);
  const ALTO = "⁰¹²³⁴⁵⁶⁷⁸⁹", diez = x => { if (!x) return "0"; const e = Math.floor(Math.log10(x) + 1e-9), m = Math.round(x / 10 ** e); return e > -3 ? String(+x.toPrecision(1)) : `${m} × 10<sup>−${-e}</sup>`; };

  const abre = (id, mira) => {
    const m = TODOS.find(x => x.id === id); if (!m) return; elegido = id;
    $$("button", lista).forEach(b => b.dataset.id === id ? b.setAttribute("aria-current", "true") : b.removeAttribute("aria-current"));
    $$("#regla u").forEach(u => u.classList.toggle("on", u.dataset.id === id));
    return carga("estilo/fichas.js").then(() => {
      const f = FICHAS[id], li = x => x.map(t => `<li>${limpia(t)}</li>`).join("");
      ficha.innerHTML = `<p class="grupo">${m.g}</p><h3>${m.n}</h3><p class="para">${m.p}</p><p class="ecuacion">${formula(f.e)}</p>
        <dl>${f.s.length ? `<div><dt>Supuestos</dt><dd><ul>${li(f.s)}</ul></dd></div>` : ""}${f.l.length ? `<div><dt>Limitaciones</dt><dd><ul>${li(f.l)}</ul></dd></div>` : ""}
        <div><dt>${f.f.length > 1 ? "Referencias" : "Referencia"}</dt><dd><ul>${f.f.map(([t, d]) => `<li>${limpia(t)}${d ? ` <a href="https://doi.org/${d}">doi:${d}</a>` : ""}</li>`).join("")}</ul></dd></div>
        <div><dt>Comprobación</dt><dd>${f.c ? `${f.c[0]} ${f.c[0] === 1 ? "valor comparado" : "valores comparados"} con una segunda implementación. Peor diferencia relativa: ${diez(f.c[1])}.` : "Sin comparación numérica propia. Cómo se probó está en <a href=\"manual/validacion.html\">Validación</a>."}</dd></div></dl>
        <p><a class="enlace" href="manual/guia-cientifica.html#${id}">Ver sus datos de entrada en la guía</a></p>`;
      ficha.scrollTop = 0;
      if (mira || !ANCHA.matches) { ficha.focus({ preventScroll: true }); ficha.scrollIntoView({ block: ANCHA.matches ? "center" : "start" }); }
    }).catch(() => location.href = `manual/guia-cientifica.html#${id}`);
  };
  const pinta = () => {
    const t = llano(q.value.trim()).split(/\s+/).filter(Boolean), v = TODOS.filter(m => (!grupo || m.g === grupo) && t.every(w => m.t.includes(w)));
    lista.innerHTML = v.map(m => `<li><button type="button" data-id="${m.id}"${m.id === elegido ? " aria-current=true" : ""}>${m.n}${grupo ? "" : `<small>${m.g}</small>`}</button></li>`).join("");
    lista.scrollTop = 0;
    $("#cuantos").textContent = v.length ? `${v.length} de ${TODOS.length}${grupo ? ", en " + grupo.toLowerCase() : ""}` : "Ninguno con esas palabras. Prueba con otra o quita la categoría.";
    regla.forEach(b => grupo ? b.setAttribute("aria-pressed", b.dataset.g === grupo) : b.removeAttribute("aria-pressed"));
    return v;
  };

  // Una marca por método, como en una mira de río
  regla.forEach(b => {
    const i = b.appendChild(document.createElement("i")); i.setAttribute("aria-hidden", "true");
    i.innerHTML = TODOS.filter(m => m.g === b.dataset.g).map(m => `<u data-id="${m.id}" title="${m.n}"></u>`).join("");
    b.addEventListener("click", e => { const u = e.target.closest("u"); if (u) { if (grupo && grupo !== b.dataset.g) { grupo = ""; } pinta(); return abre(u.dataset.id, true); } grupo = grupo === b.dataset.g ? "" : b.dataset.g; pinta(); });
  });
  q.addEventListener("input", pinta);
  lista.addEventListener("click", e => { const b = e.target.closest("button"); if (b) abre(b.dataset.id); });
  // Los métodos nombrados en Capacidades abren aquí su ficha
  document.addEventListener("click", e => { const a = e.target.closest("a[data-metodo]"); if (!a || e.ctrlKey || e.metaKey) return; e.preventDefault(); grupo = ""; q.value = ""; pinta(); abre(a.dataset.metodo, true).then(() => { const b = $(`[data-id="${a.dataset.metodo}"]`, lista); if (b) lista.scrollTop = b.offsetTop - lista.offsetTop - 80; }); });
  pinta();
  alVer($("#explorador"), () => { if (!elegido) { const y = scrollY; carga("estilo/fichas.js").then(() => { if (!elegido && ANCHA.matches) abre("hid-muskingum"); }); } }, "600px 0px");
}
