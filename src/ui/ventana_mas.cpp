// YakuSheds · Trabajo en lote y orden del expediente: puntos de interés, una hoja por subcuenca, corregir un dato con su motivo,
// el paquete para repetir el estudio y las fuentes de datos que agrega el usuario.
#include <QAction>
#include <QApplication>
#include <QBuffer>
#include <QDir>
#include <QBoxLayout>
#include <QDateEdit>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPdfWriter>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QUrl>
#include <set>
#include "../data/fechas.h"
#include "../projects/estudio.h"
#include "../projects/series.h"
#include "../reports/informe.h"
#include "../reports/oficina.h"
#include "../reports/zip.h"
#include "../visualization/grafica.h"
#include "../visualization/lamina.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "cinta.h"
#include "formulario.h"
#include "hojas.h"
#include "laminas.h"
#include "tareas.h"
#include "ventana.h"
namespace ys {
static double valor(const json& r, const char* id) {
  for (auto& v : r["valores"])
    if (v["id"] == id && v["v"].is_number()) return v["v"];
  return NaN;
}
// Las entradas de un resultado con el origen que se declaró, listas para volver a calcular
static json entradas_de(const json& r) {
  json e = r["entradas"];
  const json og = r.value("origenes", json::object());
  for (auto& [c, o] : og.items())
    if (e.contains(c)) e[c] = {{"v", e[c]}, {"origen", o.value("origen", json(""))}, {"nota", o.value("nota", json(""))}};
  return e;
}
static QDialogButtonBox* botones(QDialog* d, const QString& si) {
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  b->button(QDialogButtonBox::Ok)->setText(si);
  QObject::connect(b, &QDialogButtonBox::accepted, d, &QDialog::accept);
  QObject::connect(b, &QDialogButtonBox::rejected, d, &QDialog::reject);
  return b;
}

// ---------- Corregir un dato, con motivo e historial
void Ventana::corrige(int i) {
  if (i < 0 || i >= (int)p_.j["series"].size()) {
    dice("Elija primero una serie.");
    return;
  }
  const json s = p_.j["series"][i];
  if (es_generada(s)) {
    dice("Es un caudal calculado, no medido: no se corrige a mano. Cambie los datos y vuelva a generarlo.", 9000);
    return;
  }
  const bool mx = es_anual(s);
  QDialog d(this);
  d.setWindowTitle("Corregir un dato");
  d.setMinimumWidth(460);
  auto* f = new QFormLayout(&d);
  f->setRowWrapPolicy(QFormLayout::WrapLongRows);
  f->addRow(new QLabel("<b>" + qs(s["nombre"]).toHtmlEscaped() + "</b>"));
  auto* fe = new QDateEdit;
  auto* an = new QSpinBox;
  auto* ahora_ = new QLabel;
  auto* v = new QLineEdit;
  auto* mo = new QLineEdit;
  auto* au = new QLineEdit;
  const json me = p_.j.value("membrete", json::object());
  au->setText(QSettings().value("autor", me.contains("elaboro") ? qs(me["elaboro"]) : QString()).toString());
  long z0 = 0;
  if (mx) {
    int a = 9999, b = 0;
    for (auto& q : s["filas"]) a = std::min(a, q[0].get<int>()), b = std::max(b, q[0].get<int>());
    an->setRange(a, b);
    f->addRow("Año", an);
  } else {
    const int ini = s["inicio"];
    z0 = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
    const QDate q(ini / 10000, ini / 100 % 100, ini % 100);
    fe->setDateRange(q, q.addDays((int)s["v"].size() - 1));
    fe->setDisplayFormat("dd/MM/yyyy");
    fe->setCalendarPopup(true);
    f->addRow("Fecha", fe);
    // Lo más raro de la serie es lo que se suele querer corregir
    int k = -1;
    for (size_t j = 0; j < s["v"].size(); j++)
      if (s["v"][j].is_number() && (k < 0 || s["v"][j].get<double>() > s["v"][k].get<double>())) k = j;
    if (k >= 0) fe->setDate(q.addDays(k));
  }
  auto lee = [&]() -> json {
    if (mx) {
      for (auto& q : s["filas"])
        if (q[0] == an->value()) return q[1];
      return nullptr;
    }
    const QDate q = fe->date();
    return s["v"][dia_corrido(q.year(), q.month(), q.day()) - z0];
  };
  auto pon = [&] {
    const json x = lee();
    ahora_->setText(x.is_number() ? "<b>" + numero_es(x, 6) + "</b> " + qs(s["unidad"]) : "<b>sin dato</b>");
  };
  connect(fe, &QDateEdit::dateChanged, &d, pon);
  connect(an, &QSpinBox::valueChanged, &d, pon);
  pon();
  v->setPlaceholderText(mx ? "" : "Vacío: sin dato");
  mo->setPlaceholderText("Por ejemplo: coma mal puesta, según la planilla");
  f->addRow("Ahora dice", ahora_);
  f->addRow("Debe decir", v);
  f->addRow("Por qué", mo);
  f->addRow("Quién corrige", au);
  auto* fa = new QLabel;
  fa->setObjectName("error");
  fa->setWordWrap(true);
  fa->hide();
  f->addRow(fa);
  f->addRow(menor("El valor de antes, el motivo y la fecha quedan escritos en el proyecto y en el informe."));
  auto* b = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  b->button(QDialogButtonBox::Ok)->setText("Corregir");
  connect(b, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  connect(b, &QDialogButtonBox::accepted, &d, [&] {
    try {
      json x = nullptr;
      if (const QString t = v->text().trimmed(); !t.isEmpty()) {
        bool ok;
        const double q = lee_numero(t, &ok);
        if (!ok) throw Error("dato", "«" + ss(t) + "» no es un número.");
        x = q;
      }
      const QDate q = fe->date();
      corrige_dato(p_, i, mx ? an->value() : q.year() * 10000 + q.month() * 100 + q.day(), x, ss(mo->text()), ss(au->text()));
      QSettings().setValue("autor", au->text());
      d.accept();
    } catch (const Error& e) {
      fa->setText(e.what());
      fa->show();
    }
  });
  f->addRow(b);
  if (d.exec() != QDialog::Accepted) return;
  refresca();
  llena_formularios();
  ver_serie(i);
  dice("Dato corregido. Los cálculos que ya había usan el dato de antes: vuelva a calcularlos.", 9000);
}

// ---------- Puntos de interés: delimitar y calcular muchos de una vez
void Ventana::puntos() {
  if (!flujo_ || !malla_) {
    if (relieve_) dice("El agua todavía se está preparando. Espere un momento.");
    else marca_salida();
    return;
  }
  QDialog d(this);
  d.setWindowTitle("Varios puntos de salida");
  d.resize(560, 470);
  auto* l = new QVBoxLayout(&d);
  auto* e = new QLabel("Un punto por renglón: <b>nombre, este, norte</b>. Sirve para los cruces de una carretera, tomas o estaciones. También puede pegar desde Excel.");
  e->setWordWrap(true);
  l->addWidget(e);
  auto* t = new QPlainTextEdit;
  t->setTabChangesFocus(true);
  t->setPlaceholderText("Alcantarilla 1, 305420, 8655210\nAlcantarilla 2, 306110, 8654980");
  l->addWidget(t, 1);
  l->addWidget(menor("En " + QString::fromStdString(malla_->crs) + ", o en grados decimales: nombre, longitud, latitud."));
  auto* h = new QHBoxLayout;
  h->addWidget(boton(&d, "importar", "Traer de un CSV…", [&] {
    const QString r = abre_archivo(&d, "Puntos", "Texto (*.csv *.txt);;Todos los archivos (*)");
    QFile q(r);
    if (!r.isEmpty() && q.open(QIODevice::ReadOnly)) t->setPlainText(QString::fromUtf8(q.readAll()));
  }));
  h->addStretch();
  h->addWidget(new QLabel("Buscar el río hasta"));
  auto* ra = new QSpinBox;
  ra->setRange(0, 5000);
  ra->setSuffix(" m");
  ra->setButtonSymbols(QSpinBox::NoButtons);
  ra->setValue((int)std::max(150.0, 5 * malla_->celda));
  h->addWidget(ra);
  l->addLayout(h);
  l->addWidget(botones(&d, "Delimitar todos"));
  if (d.exec() != QDialog::Accepted) return;
  puntos_en(t->toPlainText(), ra->value());
}
void Ventana::puntos_en(const QString& texto, double radio, std::function<void()> luego) {
  struct P { QString n; double x, y; };
  auto v = std::make_shared<QVector<P>>();
  auto malos = std::make_shared<QStringList>();
  int k = 0;
  for (QString r : texto.split('\n')) {
    r = r.trimmed();
    if (r.isEmpty()) continue;
    k++;
    const QChar sep = r.contains('\t') ? '\t' : r.contains(';') ? ';' : ',';
    const QStringList c = r.split(sep);
    bool a = false, b = false;
    double x = 0, y = 0;
    if (c.size() >= 3) x = lee_numero(c[c.size() - 2].trimmed(), &a), y = lee_numero(c.last().trimmed(), &b);
    if (!a || !b) {
      if (k > 1 || c.size() < 3) *malos << r.left(40);  // el primer renglón puede ser un encabezado
      continue;
    }
    QString n = c.mid(0, c.size() - 2).join(" ").trimmed();
    if (n.isEmpty()) n = "Punto " + QString::number(v->size() + 1);
    try {
      if (std::fabs(x) <= 180 && std::fabs(y) <= 90) a_terreno(*malla_, x, y);
      v->push_back({n, x, y});
    } catch (const Error&) {
      *malos << n;
    }
  }
  if (v->isEmpty()) return falla("No se pudo delimitar", Error("dato", "Ningún renglón tiene un nombre y dos coordenadas."));
  // Con el estudio de crecidas hecho, la misma tormenta en cada punto
  json base;
  if (p_.j["estudios"].contains("crecidas"))
    for (auto& q : p_.j["estudios"]["crecidas"]["resultado"]["pasos"])
      if (q["clave"] == "crecida") base = entradas_de(q["resultado"]);
  const double area0 = base.is_object() ? (base["area"].is_object() ? base["area"]["v"] : base["area"]).get<double>() : 1;
  auto hechos = std::make_shared<json>(json::array());
  auto m = malla_;
  auto f = flujo_;
  tareas_->lanza(
      "Delimitar los puntos",
      [=](Contexto& x) {
        for (int i = 0; i < v->size(); i++) {
          x.informa((double)i / v->size());
          const P& q = (*v)[i];
          try {
            // El mayor río a esa distancia, en su celda más cercana al punto: si ya está en el río, no se mueve
            Salida s = propone_salidas(*m, *f, q.x, q.y, std::max(radio, 1.5 * m->celda))[0];
            const int c0 = m->celda_en(q.x, q.y), R = std::max(1, (int)std::ceil(radio / m->celda));
            double cerca = INF;
            for (int dy = -R; dy <= R; dy++)
              for (int dx = -R; dx <= R; dx++) {
                const int cx = c0 % m->nx + dx, cy = c0 / m->nx + dy;
                if (cx < 0 || cy < 0 || cx >= m->nx || cy >= m->ny) continue;
                const int k = m->i(cx, cy);
                const double a = f->acum[k] * m->celda * m->celda / 1e6, l = std::hypot(m->x(k) - q.x, m->y(k) - q.y);
                if (a >= .9 * s.area_km2 && l < cerca) cerca = l, s.celda = k, s.distancia_m = l;
              }
            s.area_km2 = f->acum[s.celda] * m->celda * m->celda / 1e6;
            const Cuenca c = delimita(*m, *f, s.celda, std::max(.02, s.area_km2 / 200));
            const json r = morfologia(c);
            json o{{"nombre", ss(q.n)}, {"x", c.x}, {"y", c.y}, {"mueve", s.distancia_m}, {"borde", c.toca_borde}};
            for (auto* w : {"area", "cauce", "pendiente", "s1085", "tc"})
              if (const double z = valor(r, w); std::isnan(z)) o[w] = nullptr;
              else o[w] = z;
            // El contorno, con pocos vértices, para verlo en el mapa
            json g = json::array();
            if (!c.contorno.empty()) {
              const auto* a = &c.contorno[0];
              for (auto& u : c.contorno)
                if (u.size() > a->size()) a = &u;
              const size_t salto = std::max<size_t>(1, a->size() / 240);
              for (size_t u = 0; u < a->size(); u += salto) g.push_back({std::round((*a)[u].first), std::round((*a)[u].second)});
            }
            o["contorno"] = g;
            if (base.is_object() && o["tc"].is_number()) try {
                json d = base;
                if (o["area"].get<double>() <= 100) d["reduccion"] = "ninguna";
                if (d.contains("base") && d["base"].is_number()) d["base"] = d["base"].get<double>() * o["area"].get<double>() / area0;
                d["area"] = o["area"], d["tc"] = {{"v", o["tc"]}, {"origen", "calculado"}};
                // Intervalo de la quinta parte del tiempo a la punta, en un divisor de una hora
                const double tp = .6 * o["tc"].get<double>() * 60 / 5;
                d["dt"] = 5;
                for (double w : {10., 15., 20., 30., 60.})
                  if (w <= tp) d["dt"] = w;
                const json z = Registro::uno().ejecuta("hid.crecida", d);
                o["q"] = json::array();
                for (auto& t : z["tablas"])
                  if (t["id"] == "resumen") {
                    int kT = 0, kq = 0;
                    for (size_t w = 0; w < t["columnas"].size(); w++) {
                      if (t["columnas"][w]["id"] == "T") kT = w;
                      if (t["columnas"][w]["id"] == "q") kq = w;
                    }
                    for (auto& a : t["filas"]) o["q"].push_back({a[kT], a[kq]});
                  }
              } catch (const Error& e) {  // un punto sin caudal no detiene a los demás
                o["sin_caudal"] = e.what();
              }
            hechos->push_back(o);
          } catch (const Error& e) {
            if (e.codigo == "cancelado") throw;
            *malos << q.n + " (" + e.what() + ")";
          }
        }
      },
      [=, this] {
        if (hechos->empty()) return falla("No se pudo delimitar", Error("dato", ss("Ningún punto cae en un río del terreno. " + malos->join(". "))));
        p_.recuerda();
        p_.j["puntos"] = *hechos;
        p_.cambiado = true;
        p_.anota(std::to_string(hechos->size()) + " puntos delimitados de una vez");
        refresca();
        refresca_capas();
        if (luego) return luego();
        QTimer::singleShot(0, this, [=, this] {  // cuando la barra de avance ya se quitó
          if (!malos->isEmpty()) QMessageBox::information(this, "Varios puntos", "No se pudieron delimitar: " + malos->join(", "));
          ve_puntos();
        });
      },
      [this](const Error& e) { falla("No se pudo delimitar", e); });
}
CapaPropia Ventana::capa_puntos() const {
  CapaPropia o;
  o.id = "puntos";
  o.nombre = "Puntos de interés";
  o.color = QColor("#c4541a");
  if (!malla_) return o;
  const json q = p_.j.value("puntos", json::array());
  for (auto& f : q) {
    o.puntos << QPointF(f["x"], f["y"]);
    o.rotulos << qs(f["nombre"]);
    QPolygonF p;
    for (auto& a : f["contorno"]) p << QPointF(a[0], a[1]);
    if (!p.isEmpty()) p << p.first(), o.lineas << p;
  }
  return o;
}
void Ventana::ve_puntos() {
  const json t = tabla_puntos(p_.j.value("puntos", json::array()));
  if (t["filas"].empty()) {
    puntos();
    return;
  }
  QDialog d(this);
  d.setWindowTitle("Puntos de interés");
  d.resize(std::min(1240, width() - 60), 420);
  auto* l = new QVBoxLayout(&d);
  l->addWidget(tabla_resultado(t, 0), 1);
  if (t["columnas"].size() == 6) l->addWidget(menor("Para tener también el caudal de cada punto, calcule primero las Crecidas de diseño: se usa esa lluvia y ese número de curva en todos."));
  else l->addWidget(menor("Todos los puntos usan la lluvia, el reparto y el número de curva del estudio de crecidas. Con más de 100 km² la lluvia se reduce por el área."));
  auto* h = new QHBoxLayout;
  h->addWidget(boton(&d, "excel", "Guardar en Excel…", [&] {
    const QString f = guarda_como(&d, "Puntos de interés", "Puntos de interés.xlsx", "Excel (*.xlsx)");
    if (f.isEmpty()) return;
    HojaXlsx x{"Puntos", {"Punto"}, {}, {}};
    for (auto& c : t["columnas"]) x.cabecera << qs(c["nombre"]) + " (" + qs(c["unidad"]) + ")";
    for (size_t i = 0; i < t["filas"].size(); i++) {
      std::vector<json> r{t["rotulos"][i]};
      for (auto& q : t["filas"][i]) r.push_back(q);
      x.filas.push_back(r);
    }
    try {
      escribe_xlsx({x}, f);
      QDesktopServices::openUrl(QUrl::fromLocalFile(f));
    } catch (const Error& e) {
      falla("No se pudo guardar", e);
    }
  }));
  h->addWidget(boton(&d, "cruz", "Quitarlos del mapa", [&] { d.done(8); }));
  h->addWidget(boton(&d, "coordenadas", "Otros puntos…", [&] { d.done(7); }));
  h->addStretch();
  auto* c = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(c, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  h->addWidget(c);
  l->addLayout(h);
  const int r = d.exec();
  if (r == 7) puntos();
  if (r == 8) {
    p_.recuerda();
    p_.j.erase("puntos");
    p_.cambiado = true;
    refresca();
    refresca_capas();
  }
}

// ---------- Una hoja por subcuenca
void Ventana::atlas() {
  auto c = la_cuenca();
  if (!c) {
    dice("Delimite primero una cuenca.");
    return;
  }
  const QString f = guarda_como(this, "Una hoja por subcuenca", "Subcuencas de " + qs(p_.j["cuenca"]["nombre_propio"]) + ".pdf", "PDF (*.pdf)");
  if (!f.isEmpty()) atlas_en(f, [f] { QDesktopServices::openUrl(QUrl::fromLocalFile(f)); });
}
void Ventana::atlas_en(const QString& ruta, std::function<void()> luego) {
  auto c = la_cuenca();
  if (!c) return;
  espacio(HLaminas);  // arma el cajetín y los mapas de ubicación
  struct Hoja { std::shared_ptr<Cuenca> c; json m; };
  auto sub = std::make_shared<Producto>();
  auto v = std::make_shared<std::vector<Hoja>>();
  json par;
  try {
    par = par_tema("subcuencas");
  } catch (const Error&) {
    par = json::object();
  }
  tareas_->lanza(
      "Subcuencas, una por una",
      [=](Contexto& x) {
        *sub = producto(*c, "subcuencas", par);
        const int n = sub->salidas.size();
        for (int i = 0; i < n; i++) {
          x.informa((double)i / n);
          auto q = std::make_shared<Cuenca>(parte(*c, *sub, i));
          v->push_back({q, morfologia(*q)});
        }
      },
      [=, this] {
        QProgressDialog d("Dibujando las hojas…", "Detener", 0, (int)v->size() + 1, this);
        d.setWindowModality(Qt::WindowModal);
        d.setMinimumDuration(0);
        try {
          const int D = 300;
          Lamina l = laminas_->hoja("subcuencas", "01");
          QPdfWriter w(ruta);
          w.setResolution(D);
          const QSizeF pa = l.papel;
          w.setPageLayout(QPageLayout(QPageSize(QSizeF(std::min(pa.width(), pa.height()), std::max(pa.width(), pa.height())), QPageSize::Millimeter), pa.width() > pa.height() ? QPageLayout::Landscape : QPageLayout::Portrait, QMarginsF(0, 0, 0, 0)));
          w.setTitle("Subcuencas de " + l.cuenca);
          w.setCreator(QString("YakuSheds ") + VERSION);
          QPainter p;
          if (!p.begin(&w)) throw Error("archivo", "No se pudo escribir el PDF. ¿Está abierto en otro programa?");
          const QRectF R(0, 0, w.width(), w.height());
          dibuja_lamina(p, R, l, *mapa_, tematico(*sub, c->m), D);
          Mapa m;
          m.pon_terreno(relieve_);
          for (size_t i = 0; i < v->size(); i++) {
            d.setValue((int)i + 1);
            QApplication::processEvents();
            if (d.wasCanceled()) break;
            const Hoja& h = (*v)[i];
            const QString n = QString::fromStdString(sub->clases[i].first);
            m.pon_cuencas({{"s", n, h.c, QColor("#0a7486"), true}}, "s");
            l.cuenca = n;
            l.titulo = n + (sub->tabla[i][8] > sub->tabla[i][1] * 1.0001 ? " (intercuenca)" : "");
            l.numero = QString::number(i + 2).rightJustified(2, '0');
            l.datos = laminas_->medidas(h.m);
            if (sub->tabla[i][8] > sub->tabla[i][1] * 1.0001) l.datos.push_back({"Área total que recibe", numero_es(sub->tabla[i][8], 4) + " km²"});
            w.newPage();
            dibuja_lamina(p, R, l, m, nullptr, D);
          }
          p.end();
          d.setValue((int)v->size() + 1);
          anota("Hojas por subcuenca: " + ruta);
          dice(QString("Listo: %1 hojas").arg(v->size() + 1));
          if (luego) luego();
        } catch (const Error& e) {
          d.reset();
          falla("No se pudieron dibujar las hojas", e);
        }
      },
      [this](const Error& e) { falla("No se pudieron separar las subcuencas", e); });
}

// ---------- Paquete para repetir el estudio
static QString limpio(QString s) {  // nombre de archivo sin signos que molesten
  s.replace(QRegularExpression("[^\\w\\d ._-]+", QRegularExpression::UseUnicodePropertiesOption), " ");
  return s.simplified().left(60);
}
bool Ventana::paquete(const QString& pedida) {
  QString ruta = !pedida.isEmpty() ? pedida : guarda_como(this, "Paquete del estudio", limpio(qs(p_.j["nombre"])) + " - paquete.zip", "Zip (*.zip)");
  if (ruta.isEmpty()) return false;
  QApplication::setOverrideCursor(Qt::WaitCursor);
  struct Vuelve { ~Vuelve() { QApplication::restoreOverrideCursor(); } } vuelve;
  try {
    Zip z;
    z.hoy();
    QTemporaryDir t;
    auto archivo = [&](const QString& de, const QString& como) {
      QFile f(de);
      if (!f.open(QIODevice::ReadOnly)) throw Error("archivo", "No se pudo leer " + ss(de));
      z.pon(como, f.readAll());
    };
    // El proyecto, con sus rutas como estén; el terreno no va dentro porque suele pesar mucho
    z.pon("proyecto/proyecto.yks", QByteArray::fromStdString(p_.j.dump(1)));
    // Informe y libro
    const bool hay = !p_.j["resultados"].empty() || !p_.j["cuenca"].is_null() || !p_.j["estudios"].empty();
    if (hay) {
      escribe_informe(p_, {}, mapa_informe(), t.filePath("informe.docx"));
      archivo(t.filePath("informe.docx"), "informe/informe.docx");
      escribe_informe(p_, {}, mapa_informe(), t.filePath("informe.pdf"));
      archivo(t.filePath("informe.pdf"), "informe/informe.pdf");
      if (exporta_excel(t.filePath("r.xlsx"))) archivo(t.filePath("r.xlsx"), "tablas/resultados.xlsx");
    }
    // Series
    int k = 0;
    for (auto& s : p_.j["series"]) {
      QByteArray b = "\xEF\xBB\xBF";
      const bool mx = es_anual(s);
      b += mx ? "anio,valor\n" : "fecha,valor\n";
      if (mx)
        for (auto& f : s["filas"]) b += QByteArray::number(f[0].get<int>()) + "," + QByteArray::number(f[1].get<double>(), 'g', 10) + "\n";
      else {
        const int ini = s["inicio"];
        long q = dia_corrido(ini / 10000, ini / 100 % 100, ini % 100);
        for (auto& x : s["v"]) {
          const Fecha f = fecha(q++);
          b += QString("%1-%2-%3,").arg(f.a).arg(f.m, 2, 10, QChar('0')).arg(f.d, 2, 10, QChar('0')).toLatin1() + (x.is_number() ? QByteArray::number(x.get<double>(), 'g', 10) : "") + "\n";
        }
      }
      z.pon(QString("datos/%1 %2.csv").arg(++k, 2, 10, QChar('0')).arg(limpio(qs(s["nombre"]))), b);
      if (s.contains("correcciones")) z.pon(QString("datos/%1 correcciones.json").arg(k, 2, 10, QChar('0')), QByteArray::fromStdString(s["correcciones"].dump(1)));
    }
    // Cada cálculo con sus entradas: con esto se repite sin el programa de ventana
    std::set<std::string> ref;
    json C = json::array();
    auto calculo = [&](const std::string& id, const json& r) {
      const std::string m = r.value("metodo", "");
      if (!Registro::uno().hay(m)) return;
      const json e = entradas_de(r);
      C.push_back({{"id", id}, {"metodo", m}, {"nombre", r["nombre"]}, {"version_motor", r["version_motor"]}, {"semilla", r.value("semilla", json(nullptr))}, {"datos", e}, {"valores", r["valores"]}, {"huella", r.value("huella", json(""))}});
      for (auto& f : Registro::uno().busca(m).ficha.fuentes) ref.insert(f.texto + (f.doi.empty() ? "" : " https://doi.org/" + f.doi));
      int n = 0;
      for (auto& g : r["graficos"]) {
        Grafica q;
        q.pon(g, r["tablas"], false);
        QByteArray b;
        QBuffer w(&b);
        w.open(QIODevice::WriteOnly);
        q.imagen(QSize(900, 480), 2).save(&w, "PNG");
        z.pon(QString("figuras/%1 %2 %3.png").arg(QString::fromStdString(id)).arg(++n).arg(limpio(qs(g["titulo"]))), b, false);
      }
    };
    for (auto& r : p_.j["resultados"]) calculo(r["id"], r["resultado"]);
    for (auto [clave, n] : {std::pair{"crecidas", "crecidas"}, {"caudales", "caudales"}})
      if (p_.j["estudios"].contains(clave)) {
        int i = 0;
        for (auto& q : p_.j["estudios"][clave]["resultado"]["pasos"]) calculo(std::string(n) + "-" + std::to_string(++i), q["resultado"]);
      }
    z.pon("calculos.json", QByteArray::fromStdString(C.dump(1)));
    z.pon("repetir.py", QString(R"PY(# Repite cada cálculo de este estudio con el motor de YakuSheds y lo compara con lo guardado.
# Necesita el paquete de Python que viene con el programa (carpeta python) y la biblioteca libyakusheds.
import json
import math
import pathlib

import yakusheds

aqui = pathlib.Path(__file__).resolve().parent
mal = 0
print("Motor", yakusheds.version()["motor"])
for c in json.loads((aqui / "calculos.json").read_text(encoding="utf-8")):
    try:
        r = yakusheds.calcula(c["metodo"], c["datos"], **({"semilla": c["semilla"]} if c["semilla"] else {}))
    except yakusheds.ErrorYaku as e:
        print("NO SE PUDO ", c["id"], c["nombre"], e)
        mal += 1
        continue
    dif = [v["id"] for v in c["valores"] if v["v"] is not None and not math.isclose(r[v["id"]], v["v"], rel_tol=1e-6, abs_tol=1e-9)]
    print("igual     " if not dif else "DISTINTO  ", c["id"], c["nombre"], ", ".join(dif))
    mal += bool(dif)
print("Todo coincide." if not mal else f"{mal} cálculos no coinciden.")
)PY").toUtf8());
    QString rf;
    for (auto& x : ref) rf += QString::fromStdString(x) + "\n";
    z.pon("referencias.txt", (QString(QChar(0xFEFF)) + rf).toUtf8());
    QString le = "Paquete del estudio: " + qs(p_.j["nombre"]) + "\nHecho con YakuSheds " + VERSION + " el " + QDate::currentDate().toString("dd/MM/yyyy") + "\n\n"
                 "proyecto/        el archivo que se abre con YakuSheds\n" + (hay ? "informe/         el informe en Word y en PDF\ntablas/          todos los resultados en un libro de Excel\n" : "") +
                 "datos/           cada serie en CSV, y las correcciones que se hicieron, con su motivo\nfiguras/         las figuras de cada cálculo\ncalculos.json    cada cálculo con sus datos, su origen y su huella\n"
                 "repetir.py       vuelve a hacer los cálculos y dice si salen iguales\nreferencias.txt  de dónde sale cada método\n";
    if (!p_.terreno().empty()) le += "\nEl terreno no va en el paquete. Estaba en: " + QDir::toNativeSeparators(QString::fromStdString(p_.terreno())) + "\nPóngalo junto al proyecto si va a volver a delimitar la cuenca.\n";
    le = QString(QChar(0xFEFF)) + le;
    le.replace("\n", "\r\n");
    z.pon("LEAME.txt", le.toUtf8());
    z.guarda(ruta);
    anota("Paquete del estudio: " + ruta);
    dice("Paquete guardado, con " + QString::number(C.size()) + " cálculos");
    if (pedida.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(ruta).absolutePath()));
    return true;
  } catch (const Error& e) {
    falla("No se pudo hacer el paquete", e);
    return false;
  }
}

// ---------- Mis fuentes: las páginas de donde cada uno baja sus datos. Las agrega el usuario y quedan en su PC
static json lee_fuentes() {
  const json f = json::parse(ss(QSettings().value("fuentes").toString()), nullptr, false);
  return f.is_array() ? f : json::array();
}
static void guarda_fuentes(const json& f) { QSettings().setValue("fuentes", QString::fromStdString(f.dump())); }
QString Ventana::pon_fuente(const QString& nombre, const QString& enlace, const QString& nota, int i) {
  const QUrl u = QUrl::fromUserInput(enlace.trimmed());
  if (enlace.trimmed().isEmpty() || !u.isValid() || u.host().isEmpty() || (u.scheme() != "http" && u.scheme() != "https")) return "El enlace no es una página web. Cópielo de la barra de su navegador.";
  json f = lee_fuentes(), q{{"nombre", ss(nombre.trimmed().isEmpty() ? u.host() : nombre.trimmed())}, {"enlace", ss(u.toString(QUrl::FullyEncoded))}, {"nota", ss(nota.trimmed())}};
  if (i >= 0 && i < (int)f.size()) f[i] = q;
  else f.push_back(q);
  guarda_fuentes(f);
  return {};
}
// Un cuadro con los tres datos de una fuente. i < 0: una nueva
bool Ventana::fuente_dialogo(int i, QWidget* padre) {
  const json f = lee_fuentes(), q = i >= 0 && i < (int)f.size() ? f[i] : json::object();
  QDialog d(padre ? padre : this);
  d.setWindowTitle(i < 0 ? "Agregar una fuente" : "Cambiar la fuente");
  d.setMinimumWidth(520);
  auto* l = new QFormLayout(&d);
  auto* n = new QLineEdit(qs(q.value("nombre", json(""))));
  auto* u = new QLineEdit(qs(q.value("enlace", json(""))));
  auto* o = new QLineEdit(qs(q.value("nota", json(""))));
  n->setPlaceholderText("Por ejemplo: Estaciones del SENAMHI");
  u->setPlaceholderText("https://…");
  o->setPlaceholderText("Qué se baja de ahí. Puede quedar vacío");
  l->addRow("Nombre", n);
  l->addRow("Enlace", u);
  l->addRow("Para qué sirve", o);
  auto* e = new QLabel;
  e->setObjectName("error");
  e->setWordWrap(true);
  e->hide();
  l->addRow(e);
  auto* b = botones(&d, "Guardar");
  l->addRow(b);
  disconnect(b, &QDialogButtonBox::accepted, nullptr, nullptr);
  connect(b, &QDialogButtonBox::accepted, &d, [&] {
    if (const QString x = pon_fuente(n->text(), u->text(), o->text(), i); !x.isEmpty()) return e->setText(x), e->show();
    d.accept();
  });
  if (d.exec() != QDialog::Accepted) return false;
  if (i < 0) dice("Fuente agregada. Está en Series, Mis fuentes.");
  return true;
}
void Ventana::fuentes_dialogo() {
  QDialog d(this);
  d.setWindowTitle("Mis fuentes");
  d.resize(720, 380);
  auto* v = new QVBoxLayout(&d);
  v->addWidget(menor("Las páginas de donde usted baja sus datos. Quedan en esta computadora y sirven para todos sus proyectos."));
  auto* t = new QTreeWidget;
  t->setHeaderLabels({"Nombre", "Enlace", "Para qué sirve"});
  t->setRootIsDecorated(false);
  t->setColumnWidth(0, 190);
  t->setColumnWidth(1, 290);
  v->addWidget(t, 1);
  auto llena = [t] {
    const int k = t->indexOfTopLevelItem(t->currentItem());
    t->clear();
    for (auto& q : lee_fuentes()) new QTreeWidgetItem(t, {qs(q["nombre"]), qs(q["enlace"]), qs(q["nota"])});
    if (t->topLevelItemCount()) t->setCurrentItem(t->topLevelItem(std::clamp(k, 0, t->topLevelItemCount() - 1)));
  };
  auto cual = [t] { return t->indexOfTopLevelItem(t->currentItem()); };
  auto* h = new QHBoxLayout;
  h->addWidget(boton(&d, "mas", "Agregar…", [&] {
    if (fuente_dialogo(-1, &d)) llena();
  }, true));
  h->addWidget(boton(&d, "editar", "Cambiar…", [&] {
    if (cual() >= 0 && fuente_dialogo(cual(), &d)) llena();
  }));
  h->addWidget(boton(&d, "cruz", "Quitar", [&] {
    json f = lee_fuentes();
    if (cual() < 0) return;
    f.erase(cual());
    guarda_fuentes(f);
    llena();
  }));
  h->addWidget(boton(&d, "globo", "Abrir", [&] {
    if (cual() >= 0) QDesktopServices::openUrl(QUrl(t->currentItem()->text(1)));
  }));
  h->addStretch();
  auto* c = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(c, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  h->addWidget(c);
  v->addLayout(h);
  llena();
  d.exec();
}
QMenu* Ventana::menu_fuentes() {
  auto* m = new QMenu(this);
  m->setToolTipsVisible(true);
  connect(m, &QMenu::aboutToShow, this, [this, m] {
    m->clear();
    const json f = lee_fuentes();
    for (auto& q : f) {
      const QString u = qs(q["enlace"]), nota = qs(q["nota"]);
      m->addAction(icono_de("globo"), qs(q["nombre"]).replace("&", "&&"), this, [this, u] {
         QDesktopServices::openUrl(QUrl(u));
         dice("Se abrió la página en su navegador. Baje el archivo y arrástrelo a esta ventana.");
       })->setToolTip((nota.isEmpty() ? "" : nota + "\n") + u);
    }
    if (f.empty()) m->addAction("Todavía no agregó ninguna")->setEnabled(false);
    m->addSeparator();
    m->addAction(icono_de("mas"), "Agregar una fuente…", this, [this] { fuente_dialogo(-1); });
    if (!f.empty()) m->addAction(icono_de("editar"), "Cambiar o quitar…", this, [this] { fuentes_dialogo(); });
    m->addSeparator();
    m->addAction(icono_de("capas"), "Agregar al mapa la capa descargada…", this, [this] { agrega_capa_dialogo(); });
  });
  return m;
}
}  // namespace ys
