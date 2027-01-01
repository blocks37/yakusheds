#include "informe.h"
#include "../projects/series.h"
#include <QBuffer>
#include <QDate>
#include <QFile>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextDocumentWriter>
#include <QTextTable>
#include <QUrl>
#include <QAbstractTextDocumentLayout>
#include "../visualization/formula.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "oficina.h"
namespace ys {
static QString qs(const json& j) { return j.is_string() ? QString::fromStdString(j.get<std::string>()) : QString(); }
static QString es(const json& j) { return qs(j).toHtmlEscaped(); }
static QString fecha_es(QString iso) {
  static const char* M[] = {"enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
                            "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
  QDate d = QDate::fromString(iso.left(10), Qt::ISODate);
  return d.isValid() ? QString("%1 de %2 de %3").arg(d.day()).arg(M[d.month() - 1]).arg(d.year()) : iso;
}
static QString valores(const json& r) {
  QString h = "<table width='100%' cellspacing='0' cellpadding='4'>";
  int i = 0;
  for (auto& v : r["valores"])
    h += QString("<tr%1><td>%2</td><td align='right'><b>%3</b></td><td width='90'>%4</td></tr>")
             .arg(i++ % 2 ? "" : " bgcolor='#f2f6f6'", es(v["nombre"]), v["v"].is_null() ? "–" : numero_es(v["v"], 5),
                  es(v["unidad"]));
  return h + "</table>";
}
static QString tabla(const json& t, int mx, int n) {
  const int C = t["columnas"].size();
  if (C > 9) {  // una tabla muy ancha va en dos partes, con la primera columna (o el nombre) repetida
    const bool rot = t.contains("rotulos") && !t["rotulos"].empty();
    const int fija = rot ? 0 : 1, parte = (C - fija + 1) / 2;
    QString h;
    for (int q = 0; q < 2; q++) {
      json s = t;
      std::vector<int> v;
      if (fija) v.push_back(0);
      for (int k = fija + q * parte; k < std::min(C, fija + (q + 1) * parte); k++) v.push_back(k);
      s["columnas"] = json::array();
      for (int k : v) s["columnas"].push_back(t["columnas"][k]);
      for (auto& f : s["filas"]) {
        json g = json::array();
        for (int k : v) g.push_back(f[k]);
        f = g;
      }
      if (q) s["nombre"] = t["nombre"].get<std::string>() + " (continúa)";
      h += tabla(s, mx, n);
    }
    return h;
  }
  const bool chica = t["columnas"].size() > 7;
  QString h = QString("<p class='t'><b>Tabla %1.</b> ").arg(n) + es(t["nombre"]) + "</p><table width='100%' cellspacing='0' cellpadding='" + QString(chica ? "2" : "3") + "'" +
              (chica ? " class='c'" : "") + "><tr bgcolor='#e2ecec'>";
  bool rot = t.contains("rotulos") && !t["rotulos"].empty();
  if (rot) h += "<th align='left'></th>";
  for (auto& c : t["columnas"])
    h += "<th align='right'>" + es(c["nombre"]) + (qs(c["unidad"]).isEmpty() ? "" : ", " + es(c["unidad"])) + "</th>";
  h += "</tr>";
  int i = 0;
  for (auto& f : t["filas"]) {
    if (i >= mx) break;
    h += "<tr>";
    if (rot) h += "<td>" + es(t["rotulos"][i]) + "</td>";
    int k = 0;
    for (auto& x : f) {
      std::string id = t["columnas"][k++]["id"];
      h += "<td align='right' class='n'>" +
           (x.is_null()                   ? QString("–")
            : id == "anio" || id == "dia" ? QString::number((long long)x.get<double>())
                                          : numero_es(x, chica ? 4 : 5)) +
           "</td>";
    }
    h += "</tr>";
    i++;
  }
  return h + "</table>";
}
using PonImagen = std::function<QString(const QImage&, const QString&, int)>;
static const int W = 640;
static QFont letra() {
  QFont f("Segoe UI");
  f.setStyleHint(QFont::SansSerif);
  f.setPointSizeF(10.5);
  return f;
}
static const char* ESTILO =
    "body{color:#15211f} h1{font-size:20pt;color:#0a7486;margin-bottom:2px} "
    "h2{font-size:14pt;color:#0a7486;margin-top:20px;margin-bottom:4px} "
    "h3{font-size:11pt;margin-top:12px;margin-bottom:3px} .m{color:#4d5c5a;font-size:9pt} "
    ".t{color:#4d5c5a;margin-top:10px;margin-bottom:2px} .f{color:#4d5c5a;font-size:9pt;margin-top:0px} p{line-height:130%} .c td, .c th{font-size:7.5pt} .n{white-space:nowrap}";
// El informe entero en HTML. `img` dice cómo se pone una imagen en el formato de salida
static QString arma(const Proyecto& p, const QStringList& ids, const QImage& mapa, const PonImagen& img) {
  const json estudios = p.j.value("estudios", json::object()), me = p.j.value("membrete", json::object());
  std::vector<const json*> R;
  for (auto& r : p.j["resultados"])
    if (ids.isEmpty() || ids.contains(qs(r["id"]))) R.push_back(&r);
  if (R.empty() && p.j["cuenca"].is_null() && estudios.empty())
    throw Error("vacio", "El proyecto todavía no tiene una cuenca ni resultados. Calcule algo antes de hacer el informe.");
  auto m = [&](const char* k) { return me.contains(k) ? es(me[k]) : QString(); };
  // Portada
  QString h = "<body>";
  QImage logo;
  if (me.contains("logo")) logo = QImage::fromData(QByteArray::fromBase64(qs(me["logo"]).toLatin1()));
  if (logo.isNull()) logo = marca(":/simbolo.svg", QSize(200, 200), 1).toImage();  // sin logo propio, solo el símbolo
  h += img(logo, "marca", std::min(210, logo.width() * 90 / std::max(1, logo.height()))).replace("align='center'", "align='left'");
  h += "<h1>" + (m("proyecto").isEmpty() ? es(p.j["nombre"]) : m("proyecto")) + "</h1>";
  if (!m("empresa").isEmpty()) h += "<p><b>" + m("empresa") + "</b></p>";
  {
    QString f;
    auto fila = [&](const QString& a, const QString& b) {
      if (!b.isEmpty()) f += "<tr><td width='150'><span style='color:#4d5c5a'>" + a + "</span></td><td>" + b + "</td></tr>";
    };
    const json& c = p.j["cuenca"];
    fila("Cuenca", c.is_object() ? es(c["nombre_propio"]) : QString());
    fila("Cliente", m("cliente"));
    fila("Responsable", m("responsable") + (m("cip").isEmpty() ? "" : ", CIP " + m("cip")));
    fila("Elaboró", m("elaboro"));
    fila("Revisó", m("reviso"));
    fila("Fecha", m("fecha").isEmpty() ? fecha_es(QString::fromStdString(ahora())) : m("fecha"));
    fila("Programa", "YakuSheds " + QString(VERSION));
    h += "<table width='100%' cellspacing='0' cellpadding='4'>" + f + "</table>";
  }
  {
    QString g;
    for (auto* r : R) {
      std::string e = p.estado(*r);
      if (e == "no_adoptar" || e == "desactualizado") g += "<li>" + es((*r)["id"]) + ", " + es((*r)["resultado"]["nombre"]) + ": " + insignia_estado(QString::fromStdString(e)).texto.toLower() + "</li>";
    }
    if (!g.isEmpty()) h += "<h2>Antes de usar este informe</h2><p>Estos resultados no deben adoptarse sin revisión:</p><ul>" + g + "</ul>";
  }
  int ns = 0, nf = 0, nt = 0, ne = 0;
  auto titulo = [&](const QString& t) { return QString("<h2>%1. ").arg(++ns) + t + "</h2>"; };
  auto figura = [&](const QImage& i, const QString& t) {
    nf++;
    return img(i, QString("f%1").arg(nf), W) + QString("<p class='f' align='center'><b>Figura %1.</b> ").arg(nf) + t + "</p>";
  };
  const QFont base = letra();
  auto graficos = [&](const json& r, int alto, int mx = 99) {
    QString o;
    for (auto& g : r["graficos"]) {
      if (mx-- <= 0) break;
      Grafica q;
      QFont z = base;
      z.setPointSizeF(9);
      q.setFont(z);
      q.pon(g, r["tablas"], false);
      o += figura(q.imagen(QSize(W, alto), 2, false), es(g["titulo"]));
    }
    return o;
  };
  auto avisos = [&](const json& a) {
    QString o;
    for (auto& x : a)
      if (x["nivel"] != "nota")
        o += QString("<table width='100%' cellspacing='0' cellpadding='7'><tr><td bgcolor='%1'><b>%2</b>").arg(x["nivel"] == "grave" ? "#f9e2de" : "#fbeecb", x["nivel"] == "grave" ? "No adoptar. " : "Aviso. ") + es(x["texto"]) + "</td></tr></table>";
    return o;
  };
  auto cual = [](const json& r, const char* id) -> const json* {
    for (auto& t : r["tablas"])
      if (t["id"] == id) return &t;
    return nullptr;
  };
  auto ecuacion = [&](const QString& t, bool clara) {
    const QImage i = imagen_formula(t, 15, 3, clara ? QColor("#4d5c5a") : QColor("#15211f"), W - 40);
    return i.isNull() ? "<p>" + t.toHtmlEscaped() + "</p>" : img(i, QString("e%1").arg(ne++), i.width() / 3).replace("align='center'", "align='left'");
  };
  auto pasos = [&](const json& r, const QString& ec) {
    QString o;
    if (r["pasos"].empty()) o += ecuacion(ec, false);
    for (auto& s : r["pasos"]) {
      o += "<p><b>" + es(s["que"]) + "</b></p>" + ecuacion(qs(s["formula"]), false);
      if (!qs(s["sustitucion"]).isEmpty()) o += ecuacion(qs(s["sustitucion"]), true);
    }
    return o;
  };
  if (p.j["cuenca"].is_object()) {
    auto& c = p.j["cuenca"];
    const json& r = c.contains("morfologia") ? c["morfologia"] : c;
    h += titulo(c.contains("nombre_propio") ? es(c["nombre_propio"]) : QString("Cuenca"));
    if (c.contains("lugar") && c["lugar"].contains("departamento")) {
      QString d = es(c["lugar"]["distrito"]), v = es(c["lugar"]["provincia"]), e = es(c["lugar"]["departamento"]);
      h += "<p>La salida está en el distrito de " + d + ", provincia de " + v + ", departamento de " + e + ".</p>";
    }
    if (!mapa.isNull()) h += figura(mapa, "Cuenca y red de drenaje");
    h += avisos(c["avisos"]) + valores(r) + graficos(r, 260);
    for (auto* k : {"clases_pendiente", "ordenes", "horton", "franjas"})
      if (auto* t = cual(r, k)) h += tabla(*t, 30, ++nt);
  }
  if (p.j.contains("puntos") && !p.j["puntos"].empty()) {
    const json t = tabla_puntos(p.j["puntos"]);
    h += titulo("Puntos de interés") + tabla(t, 60, ++nt);
    if (t["columnas"].size() > 6) h += "<p class='m'>Caudales con la lluvia, el reparto y el número de curva del estudio de crecidas.</p>";
  }
  {
    QString q;
    for (auto& s : p.j["series"])
      if (s.contains("correcciones") && !s["correcciones"].empty()) {
        json t = tabla_correcciones(s);
        t["nombre"] = "Datos corregidos en " + s["nombre"].get<std::string>();
        q += tabla(t, 60, ++nt);
      }
    if (!q.isEmpty()) h += titulo("Datos corregidos") + "<p>Estos datos se cambiaron antes de calcular, por la razón que se indica.</p>" + q;
  }
  if (estudios.contains("crecidas")) {
    auto &e = estudios["crecidas"], &r = e["resultado"];
    h += titulo("Crecidas de diseño") + "<p>Lluvia: " + es(e["datos"]["fuente"]) + QString(", %1 años.</p>").arg(r["anios"].get<int>()) + avisos(r["avisos"]);
    for (auto& q : r["pasos"]) {
      std::string k = q["clave"];
      auto& x = q["resultado"];
      h += "<h3>" + es(q["titulo"]) + "</h3>" + avisos(x["avisos"]);
      if (k == "frecuencia")
        h += tabla(x["tablas"][0], 14, ++nt);
      else {
        h += graficos(x, 270, k == "crecida" ? 2 : 1);
        if (k == "crecida" || k == "ajuste") h += tabla(x["tablas"][0], 12, ++nt);
      }
      h += "<p class='m'>" + es(x["metodo"]) + " " + es(x["version_metodo"]) + ".</p>";
    }
    if (r["resumen"].contains("tablas")) h += "<h3>Comparación de métodos</h3>" + graficos(r["resumen"], 270) + tabla(r["resumen"]["tablas"][0], 12, ++nt);
  }
  if (estudios.contains("caudales")) {
    auto& r = estudios["caudales"]["resultado"];
    h += titulo("Caudales diarios") + avisos(r["avisos"]) + graficos(r["resumen"], 280) + tabla(r["resumen"]["tablas"][0], 20, ++nt);
    for (auto& q : r["pasos"]) h += "<h3>" + es(q["titulo"]) + "</h3>" + avisos(q["resultado"]["avisos"]) + valores(q["resultado"]);
  }
  QStringList fuentes;
  for (auto* q : R) {
    auto& r = (*q)["resultado"];
    QString e = QString::fromStdString(p.estado(*q));
    h += titulo(es(r["nombre"])) + "<p class='m'>" + es((*q)["id"]) + ". " + insignia_estado(e).texto + ". Calculado el " + fecha_es(qs((*q)["fecha"])) + ".</p>";
    if (!qs((*q)["nota"]).isEmpty()) h += "<p>" + es((*q)["nota"]) + "</p>";
    h += avisos(r["avisos"]) + valores(r) + graficos(r, 290);
    for (auto& t : r["tablas"])
      if (t["filas"].size() <= 30 && t["filas"].size() > 0)
        h += tabla(t, 30, ++nt);
      else if (t["filas"].size())
        h += "<p class='m'>" + es(t["nombre"]) + ": " + QString::number(t["filas"].size()) + " filas. Está completa en el libro de Excel.</p>";
    h += "<h3>Datos usados</h3><table width='100%' cellspacing='0' cellpadding='4'><tr bgcolor='#e2ecec'><th align='left'>Dato</th><th align='right'>Valor</th><th align='left'>&nbsp;&nbsp;Origen</th></tr>";
    if (Registro::uno().hay(r["metodo"])) {
      const Ficha& fi = Registro::uno().busca(r["metodo"]).ficha;
      for (auto& x : fi.entradas)
        if (r["entradas"].contains(x.id)) {
          auto& v = r["entradas"][x.id];
          QString s = v.is_number() ? numero_es(v, 6) + " " + QString::fromStdString(x.unidad) : v.is_string() ? qs(v) : QString::number(v.size()) + (x.tipo == Tipo::Tabla ? " filas" : " datos");
          if (v.is_string())
            for (auto& o : x.opciones)
              if (v == o.id) s = QString::fromStdString(o.nombre);
          json o = r["origenes"].contains(x.id) ? r["origenes"][x.id] : json::object();
          QString w = es(o.value("origen", json(""))), no = es(o.value("nota", json("")));
          h += "<tr><td>" + QString::fromStdString(x.nombre).toHtmlEscaped() + "</td><td align='right'>" + (x.tipo == Tipo::Texto ? "<code>" + s.toHtmlEscaped().replace('\n', "<br>") + "</code>" : s.toHtmlEscaped()) + "</td><td>&nbsp;&nbsp;" + w + (no.isEmpty() ? "" : ", " + no) + "</td></tr>";
        }
      h += "</table><h3>Procedimiento</h3>" + pasos(r, QString::fromStdString(fi.ecuacion));
      for (auto& s : fi.fuentes) {
        const QString t = QString::fromStdString(s.texto).toHtmlEscaped() + (s.doi.empty() ? "" : " doi:" + QString::fromStdString(s.doi).toHtmlEscaped());
        if (!fuentes.contains(t)) fuentes << t;
      }
    } else
      h += "</table>";
    h += "<p class='m'>" + es(r["metodo"]) + " " + es(r["version_metodo"]) + ", motor " + es(r["version_motor"]) + ". Huella de los datos: " + es(r["huella"]).left(16) + "…</p>";
  }
  for (auto& [k, e] : estudios.items())
    for (auto& q : e["resultado"]["pasos"])
      if (Registro::uno().hay(q["resultado"].value("metodo", "")))
        for (auto& s : Registro::uno().busca(q["resultado"]["metodo"]).ficha.fuentes) {
          const QString t = QString::fromStdString(s.texto).toHtmlEscaped() + (s.doi.empty() ? "" : " doi:" + QString::fromStdString(s.doi).toHtmlEscaped());
          if (!fuentes.contains(t)) fuentes << t;
        }
  if (!fuentes.isEmpty()) {
    fuentes.sort(Qt::CaseInsensitive);
    h += titulo("Referencias");
    for (auto& t : fuentes) h += "<p>" + t + "</p>";
  }
  return h + "</body>";
}
static PonImagen en_documento(QTextDocument& d) {
  return [&d](const QImage& i, const QString& n, int w) {
    d.addResource(QTextDocument::ImageResource, QUrl(n), i);
    return QString("<p align='center' style='line-height:100%'><img width='%1' height='%3' src='%2'></p>").arg(w).arg(n).arg(w * i.height() / std::max(1, i.width()));
  };
}
void vista_informe(const Proyecto& p, const QImage& mapa, QTextDocument* d) {
  d->clear();
  d->setDefaultFont(letra());
  d->setDefaultStyleSheet(ESTILO);
  d->setDocumentMargin(34);
  const QString h = arma(p, {}, mapa, en_documento(*d));
  d->setHtml(h);
}
// Lo que no debe separarse al cambiar de página: un título y lo que sigue, una figura y su pie, el nombre de una tabla y sus primeras filas
static void acomoda_paginas(QTextDocument& d) {
  auto* L = d.documentLayout();
  const double H = d.pageSize().height();
  struct Parte {
    QTextFrame* marco = nullptr;
    QTextBlock b;
    double y0 = 0, y1 = 0;                 // hasta y1 tiene que caber
    bool con_sigue = false, con_antes = false;
  };
  const QRegularExpression metodo("^\\w+\\.\\w+ \\d[\\d.]*$");
  for (auto* f : d.rootFrame()->childFrames())
    if (auto* t = qobject_cast<QTextTable*>(f); t && t->rows() > 6 && t->cellAt(0, 0).format().background().color() == QColor("#e2ecec")) {
      auto q = t->format();
      q.setHeaderRowCount(1);  // el encabezado se repite en cada página
      t->setFormat(q);
    }
  for (int desde = 0, vuelta = 0; vuelta < 400; vuelta++) {
    std::vector<Parte> v;
    for (auto it = d.rootFrame()->begin(); !it.atEnd(); ++it) {
      Parte e;
      if (auto* f = it.currentFrame()) {
        const QRectF r = L->frameBoundingRect(f);
        e.marco = f, e.y0 = r.top(), e.y1 = r.bottom();
        if (auto* t = qobject_cast<QTextTable*>(f)) {
          const auto c = t->cellAt(0, 0);
          e.con_sigue = t->rows() == 1 && c.firstCursorPosition().block().text().startsWith("Aviso");
          // de una tabla larga basta con que quepan el encabezado y tres filas
          if (r.height() > .3 * H && t->rows() > 4) e.y1 = L->blockBoundingRect(t->cellAt(3, 0).firstCursorPosition().block()).bottom() + 4;
        }
      } else {
        e.b = it.currentBlock();
        const QString t = e.b.text().trimmed();
        if (t.isEmpty()) continue;
        const QRectF r = L->blockBoundingRect(e.b);
        e.y0 = r.top(), e.y1 = r.bottom();
        const bool tras_titulo = !v.empty() && v.back().b.isValid() && v.back().b.blockFormat().headingLevel() == 2 && t.size() < 100;
        e.con_sigue = e.b.blockFormat().headingLevel() > 1 || tras_titulo || (t.startsWith("Tabla ") && t.size() < 160);
        e.con_antes = (t.startsWith("Figura ") && e.b.blockFormat().alignment() & Qt::AlignHCenter) || metodo.match(t.chopped(t.endsWith('.'))).hasMatch();
      }
      v.push_back(e);
    }
    bool cambio = false;
    for (size_t i = desde; i < v.size() && !cambio;) {
      size_t k = i;
      while (k + 1 < v.size() && (v[k].con_sigue || v[k + 1].con_antes)) k++;
      const int a = v[i].y0 / H, b = (v[k].y1 - 1) / H;
      if (b > a && v[k].y1 - v[i].y0 < .95 * H + (b - a) * H * .5 && v[i].y0 - a * H > 30) {
        if (v[i].marco) {
          auto q = v[i].marco->frameFormat();
          q.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
          v[i].marco->setFrameFormat(q);
        } else {
          QTextCursor c(v[i].b);
          QTextBlockFormat q;
          q.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
          c.mergeBlockFormat(q);
        }
        d.markContentsDirty(0, d.characterCount());  // sin esto, Qt deja partes sin colocar y no se dibujan
        cambio = true;
      }
      desde = (i = k + 1);
    }
    if (!cambio) return;
  }
}
void escribe_informe(const Proyecto& p, const QStringList& ids, const QImage& mapa, const QString& ruta) {
  QTextDocument d;
  const QFont f = letra();
  d.setDefaultFont(f);
  d.setDefaultStyleSheet(ESTILO);
  const QString ti = qs(p.j["nombre"]);
  if (ruta.endsWith(".html", Qt::CaseInsensitive)) {
    const QString h = arma(p, ids, mapa, [](const QImage& i, const QString&, int w) {
      QByteArray b;
      QBuffer q(&b);
      q.open(QIODevice::WriteOnly);
      i.save(&q, "PNG");
      return QString("<p align='center'><img width='%1' src='data:image/png;base64,%2'></p>").arg(w).arg(QString::fromLatin1(b.toBase64()));
    });
    QFile o(ruta);
    if (!o.open(QIODevice::WriteOnly)) throw Error("archivo", "No se pudo escribir el informe. ¿Está abierto en otro programa?");
    o.write(("<!DOCTYPE html><html lang='es'><meta charset='utf-8'><title>" + ti.toHtmlEscaped() +
             "</title><style>body{max-width:760px;margin:24px auto;font-family:Segoe UI,Arial,sans-serif;font-size:15px;padding:0 16px} table{border-collapse:collapse} img{max-width:100%} " +
             QString(ESTILO).replace("body{color", "body{line-height:1.45;color") + "</style>" + h + "</html>")
                .toUtf8());
    return;
  }
  const QString h = arma(p, ids, mapa, en_documento(d));
  d.setHtml(h);
  if (ruta.endsWith(".docx", Qt::CaseInsensitive)) {
    const json m = p.j.value("membrete", json::object());
    escribe_docx(d, ruta, ti, m.contains("responsable") ? qs(m["responsable"]) : QString());
    return;
  }
  if (ruta.endsWith(".odt", Qt::CaseInsensitive)) {
    QTextDocumentWriter w(ruta, "ODF");
    if (!w.write(&d)) throw Error("archivo", "No se pudo escribir el informe. ¿Está abierto en otro programa?");
    return;
  }
  QPdfWriter w(ruta);
  w.setPageSize(QPageSize(QPageSize::A4));
  w.setResolution(150);
  w.setPageMargins(QMarginsF(18, 16, 18, 20), QPageLayout::Millimeter);
  w.setTitle(ti);
  w.setCreator("YakuSheds " + QString(VERSION));
  QPainter pt;
  if (!pt.begin(&w)) throw Error("archivo", "No se pudo escribir el informe. ¿Está abierto en otro programa?");
  const double esc = w.width() / (double)W;
  QSizeF pg(W, w.height() / esc);
  d.setDocumentMargin(0);
  {
    QFont g = f;
    g.setPixelSize(13);
    d.setDefaultFont(g);
    QString ss = d.defaultStyleSheet();
    ss.replace("20pt", "25px").replace("14pt", "18px").replace("11pt", "14px").replace("7.5pt", "9px").replace("9pt", "11px");
    d.setDefaultStyleSheet(ss);
    d.setHtml(h);
  }
  {
    auto q = d.rootFrame()->frameFormat();
    q.setTopMargin(6), q.setBottomMargin(6);  // para que ninguna letra toque el borde de la hoja
    d.rootFrame()->setFrameFormat(q);
  }
  d.setPageSize(pg);
  acomoda_paginas(d);
  int N = d.pageCount();
  for (int i = 0; i < N; i++) {
    if (i) w.newPage();
    pt.save();
    pt.scale(esc, esc);
    pt.translate(0, -i * pg.height());
    QAbstractTextDocumentLayout::PaintContext c;
    c.palette.setColor(QPalette::Text, QColor("#15211f"));
    c.clip = QRectF(0, i * pg.height(), W, pg.height());
    pt.setClipRect(c.clip);
    d.documentLayout()->draw(&pt, c);
    pt.restore();
    pt.save();
    pt.scale(esc, esc);
    QFont g = f;
    g.setPixelSize(10);
    pt.setFont(g);
    pt.setPen(QColor("#4d5c5a"));
    pt.drawText(QRectF(0, pg.height() + 14, W, 14), Qt::AlignLeft, qs(p.j["nombre"]));
    pt.drawText(QRectF(0, pg.height() + 14, W, 14), Qt::AlignRight, QString("Página %1 de %2").arg(i + 1).arg(N));
    pt.restore();
  }
  pt.end();
}
}  // namespace ys
