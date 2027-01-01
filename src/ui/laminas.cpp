#include "laminas.h"
#include <QApplication>
#include <QBoxLayout>
#include <QBuffer>
#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPageLayout>
#include <QPainter>
#include <QPdfWriter>
#include <QProgressDialog>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QUrl>
#include <QWheelEvent>
#include <QHash>
#include <array>
#include <set>
#include "../geospatial/limites.h"
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "ajustes.h"
#include "hojas.h"
#include "ventana.h"
namespace ys {
struct Plantilla {
  const char *id, *nombre;
  bool marcada;
};
static const Plantilla PL[] = {{"general", "Ubicación y red de drenaje", true},
                               {"altitud", "Altitudes", true},
                               {"bandas", "Bandas de altitud", false},
                               {"pendiente", "Pendientes", true},
                               {"clases_pendiente", "Clases de pendiente", false},
                               {"orientacion", "Orientación de las laderas", false},
                               {"subcuencas", "Subcuencas", true},
                               {"pfafstetter", "Unidades de Pfafstetter", false},
                               {"isocronas", "Isócronas", true},
                               {"hand", "Altura sobre el río", false},
                               {"humedad", "Índice de humedad", false},
                               {"potencia", "Potencia del flujo", false},
                               {"curvatura_perfil", "Curvatura en el perfil", false},
                               {"ls", "Factor LS", false}};
// «LA LIBERTAD» → «La Libertad»
static QString propio(const QString& t) {
  QStringList p = t.toLower().split(' ');
  for (int i = 0; i < p.size(); i++)
    if (!p[i].isEmpty() && (!i || !QStringList{"de", "del", "la", "las", "los", "y", "el"}.contains(p[i]))) p[i][0] = p[i][0].toUpper();
  return p.join(' ');
}
Laminas::Laminas(const Mapa& mapa, QWidget* pa) : QWidget(pa), mapa_(mapa) {
  setObjectName("mesa");
  setAttribute(Qt::WA_StyledBackground);
  auto* cv = new QVBoxLayout(this);
  cv->setContentsMargins(0, 0, 0, 0);
  sv_ = new QScrollArea;
  sv_->setObjectName("mesaS");
  sv_->setAlignment(Qt::AlignCenter);
  sv_->setFrameShape(QFrame::NoFrame);
  v_ = new QLabel;
  v_->setAlignment(Qt::AlignCenter);
  v_->setObjectName("papelL");
  sv_->setWidget(v_);
  cv->addWidget(sv_);
  {
    auto* f = new QFrame(this);
    f->setObjectName("flota");
    auto* h = new QHBoxLayout(f);
    h->setContentsMargins(2, 2, 2, 2);
    h->setSpacing(0);
    auto z = [this](double k) {
      zoom_ = k ? std::clamp(zoom_ * k, 1.0, 5.0) : 1;
      t_->start();
    };
    h->addWidget(herramienta(f, "mas", "", "Acercar", [z] { z(1.4); }));
    h->addWidget(herramienta(f, "menos", "", "Alejar", [z] { z(1 / 1.4); }));
    h->addWidget(herramienta(f, "ampliar", "", "Ver la hoja entera", [z] { z(0); }));
    f->move(12, 12);
    f->adjustSize();
  }
  // --- Panel
  panel_ = new QWidget;
  auto* pv = new QVBoxLayout(panel_);
  pv->setContentsMargins(0, 0, 0, 0);
  pv->setSpacing(0);
  a_ = new Acordeon;
  sp_ = new QScrollArea;
  sp_->setWidgetResizable(true);
  sp_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  sp_->setWidget(a_);
  pv->addWidget(sp_, 1);
  QSettings s;
  a_->seccion("lamina", "Láminas");
  l_ = new QTreeWidget;
  l_->setHeaderHidden(true);
  l_->setRootIsDecorated(false);
  l_->setIndentation(0);
  l_->setObjectName("lista");
  l_->setAccessibleName("Láminas");
  l_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  for (auto& q : PL) {
    auto* i = new QTreeWidgetItem(l_, {q.nombre});
    i->setData(0, Qt::UserRole, q.id);
    i->setCheckState(0, q.marcada ? Qt::Checked : Qt::Unchecked);
    i->setSizeHint(0, QSize(0, 26));
  }
  l_->setFixedHeight(26 * (l_->topLevelItemCount() + 1) + 4);
  l_->setCurrentItem(l_->topLevelItem(0));
  a_->agrega(l_);
  a_->seccion("cuadricula", "Hoja");
  auto formulario = [&] {
    auto* w = new QWidget;
    auto* f = new QFormLayout(w);
    f->setContentsMargins(0, 0, 0, 0);
    f->setRowWrapPolicy(QFormLayout::DontWrapRows);
    f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    a_->agrega(w);
    return f;
  };
  auto* f = formulario();
  papel_ = new QComboBox;
  for (auto [t, a, b] : {std::tuple{"A3 horizontal", 420, 297}, {"A3 vertical", 297, 420}, {"A4 horizontal", 297, 210}, {"A4 vertical", 210, 297}, {"A2 horizontal", 594, 420}, {"A1 horizontal", 841, 594}})
    papel_->addItem(t, QSizeF(a, b));
  papel_->setCurrentIndex(s.value("papel", 0).toInt());
  f->addRow("Papel", papel_);
  rejilla_ = new QCheckBox("Rejilla de coordenadas");
  rejilla_->setChecked(true);
  a_->agrega(rejilla_);
  curvas_ = new QCheckBox("Curvas de nivel");
  curvas_->setChecked(s.value("lamina_curvas", false).toBool());
  a_->agrega(curvas_);
  a_->seccion("membrete", "Cajetín");
  f = formulario();
  auto campo = [&](const char* id, const QString& t, const QString& ay = {}) {
    auto* e = new QLineEdit;
    e->setPlaceholderText(ay);
    e_[id] = e;
    f->addRow(t, e);
    connect(e, &QLineEdit::textEdited, this, &Laminas::avisa);
  };
  campo("empresa", "Empresa");
  campo("proyecto", "Proyecto", "El nombre del proyecto");
  campo("cliente", "Cliente");
  campo("responsable", "Responsable");
  campo("cip", "CIP");
  campo("elaboro", "Elaboró");
  campo("reviso", "Revisó");
  campo("fecha", "Fecha", QDate::currentDate().toString("dd/MM/yyyy"));
  campo("fuente", "Fuentes", "Terreno y límites");
  campo("codigo", "Código", "L-  delante del número");
  auto* fl = new QWidget;
  auto* hl = new QHBoxLayout(fl);
  hl->setContentsMargins(0, 2, 0, 0);
  logoL_ = new QLabel;
  logoL_->setFixedSize(96, 44);
  logoL_->setObjectName("logo");
  logoL_->setAlignment(Qt::AlignCenter);
  hl->addWidget(logoL_);
  hl->addWidget(boton(this, "imagen", "Logo…", [this] {
    QString r = abre_archivo(this, "Logo de la empresa", "Imágenes (*.png *.jpg *.jpeg *.bmp *.svg)");
    if (r.isEmpty()) return;
    QImage i = r.endsWith(".svg", Qt::CaseInsensitive) ? marca(r, QSize(600, 300)).toImage() : QImage(r);
    if (i.isNull()) {
      QMessageBox::warning(this, "Logo", "No se pudo abrir esa imagen.");
      return;
    }
    logo_ = i.width() > 700 || i.height() > 400 ? i.scaled(700, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation) : i;
    avisa();
  }));
  hl->addWidget(herramienta(this, "cruz", "", "Quitar el logo", [this] {
    logo_ = {};
    avisa();
  }));
  hl->addStretch(1);
  a_->agrega(fl);
  a_->agrega(menor("Se guarda en el proyecto. En un proyecto nuevo sale lo último que llenó."));
  a_->seccion("zona", "Ubicación");
  lugarL_ = new QLabel;
  lugarL_->setWordWrap(true);
  a_->agrega(lugarL_);
  a_->agrega(menor("Límites de referencia del INEI: departamentos y provincias de 2023, distritos de 2025. No sirven para demarcar."));
  auto* pie = new QWidget;
  auto* pq = new QVBoxLayout(pie);
  pq->setContentsMargins(14, 8, 14, 12);
  pq->addWidget(boton(this, "informe", "Guardar en un PDF…", [this] { pide(true); }, true));
  pq->addWidget(boton(this, "foto", "Guardar como imágenes PNG…", [this] { pide(false); }));
  pv->addWidget(pie);
  t_ = new QTimer(this);
  t_->setSingleShot(true);
  t_->setInterval(160);
  connect(t_, &QTimer::timeout, this, &Laminas::muestra);
  auto otra = [this] { t_->start(); };
  connect(l_, &QTreeWidget::currentItemChanged, this, otra);
  connect(l_, &QTreeWidget::itemChanged, this, otra);
  connect(papel_, &QComboBox::currentIndexChanged, this, otra);
  for (auto* e : {rejilla_, curvas_}) connect(e, &QCheckBox::toggled, this, otra);
}
void Laminas::resizeEvent(QResizeEvent* e) {
  QWidget::resizeEvent(e);
  if (isVisible()) t_->start();
}
void Laminas::showEvent(QShowEvent* e) {
  QWidget::showEvent(e);
  t_->start(20);
}
void Laminas::wheelEvent(QWheelEvent* e) {
  if (!(e->modifiers() & Qt::ControlModifier)) return e->ignore();
  zoom_ = std::clamp(zoom_ * std::pow(1.0015, e->angleDelta().y()), 1.0, 5.0);
  t_->start();
}
static QString base64(const QImage& i) {
  if (i.isNull()) return {};
  QByteArray b;
  QBuffer u(&b);
  u.open(QIODevice::WriteOnly);
  i.save(&u, "PNG");
  return b.toBase64();
}
json Laminas::membrete() const {
  json m = json::object();
  for (auto i = e_.begin(); i != e_.end(); ++i)
    if (QString t = i.value()->text().trimmed(); !t.isEmpty()) m[ss(i.key())] = ss(t);
  if (!logo_.isNull()) m["logo"] = ss(base64(logo_));
  return m;
}
void Laminas::avisa() {
  logoL_->setPixmap(logo_.isNull() ? QPixmap() : QPixmap::fromImage(logo_.scaled(logoL_->size() - QSize(6, 6), Qt::KeepAspectRatio, Qt::SmoothTransformation)));
  if (logo_.isNull()) logoL_->setText("Sin logo");
  if (llenando_) return;
  const json m = membrete();
  json g = m;  // para el próximo proyecto: la empresa y las personas, no lo que es de este trabajo
  for (auto* k : {"proyecto", "cliente", "fecha", "fuente"}) g.erase(k);
  QSettings().setValue("membrete", QString::fromStdString(g.dump()));
  emit cambio(m);
  t_->start();
}
void Laminas::pon(std::shared_ptr<const Cuenca> c, const json& p, const json& par, std::shared_ptr<const Tematico> actual) {
  if (c_ != c || par_ != par) hechos_.clear();
  c_ = c;
  par_ = par;
  // Solo lo que hace falta: el proyecto puede pesar mucho
  p_ = {{"nombre", p["nombre"]}, {"terreno", p["terreno"]}, {"cuenca", p["cuenca"]}};
  actual_ = actual;
  // La lámina del mapa que se ve ahora, si no está entre las demás
  auto* i0 = l_->topLevelItem(0);
  if (i0->data(0, Qt::UserRole) == "actual") delete i0;
  if (actual_ && (actual_->id == "interpolado" || actual_->id == "rusle" || actual_->id == "propio" || actual_->id.endsWith("_anual"))) {
    auto* i = new QTreeWidgetItem;
    i->setText(0, actual_->nombre);
    i->setData(0, Qt::UserRole, "actual");
    i->setCheckState(0, Qt::Checked);
    i->setSizeHint(0, QSize(0, 26));
    l_->insertTopLevelItem(0, i);
  }
  llenando_ = true;
  json m = p.value("membrete", json::object());
  if (m.empty()) m = json::parse(ss(QSettings().value("membrete").toString()), nullptr, false);
  if (!m.is_object()) m = json::object();
  for (auto i = e_.begin(); i != e_.end(); ++i) i.value()->setText(m.contains(ss(i.key())) ? qs(m[ss(i.key())]) : QString());
  logo_ = m.contains("logo") ? QImage::fromData(QByteArray::fromBase64(qs(m["logo"]).toLatin1())) : QImage();
  avisa();
  llenando_ = false;
  situa();
  t_->start(20);
}
// Dónde queda la cuenca y los tres mapas pequeños: el país, el departamento y la provincia
void Laminas::situa() {
  if (!c_ || de_ == c_) return;
  de_ = c_;
  insertos_.clear();
  contorno_.clear();
  lugar_.clear();
  const std::string g = ss(carpeta_datos() + "/limites/peru.gpkg");
  try {
    for (auto& r : contorno_lonlat(*c_)) {
      QPolygonF q;
      for (size_t i = 0; i < r.size(); i += 1 + r.size() / 1500) q << QPointF(r[i].first, r[i].second);
      contorno_ << q;
    }
    const json u = lugar_de(*c_, g);
    if (!u.contains("departamento")) {
      lugarL_->setText("La cuenca está fuera del Perú: la lámina sale sin mapas de ubicación.");
      return;
    }
    const std::string dep = u["departamento"], prov = u["provincia"];
    lugar_ = propio(qs(u["distrito"])) + ", " + propio(qs(u["provincia"])) + ", " + propio(qs(u["departamento"]));
    QString t = "La salida está en el distrito de <b>" + propio(qs(u["distrito"])) + "</b>, provincia de <b>" + propio(qs(u["provincia"])) + "</b>, departamento de <b>" + propio(qs(u["departamento"])) + "</b>.";
    for (auto [n, s] : {std::pair{"provincia", "Por provincia"}, {"distrito", "Por distrito"}}) {
      QStringList q;
      for (auto& x : u["partes"])
        if (x["nivel"] == n && x["parte"].get<double>() >= 1) q << propio(qs(x["nombre"])) + " " + numero_es(x["parte"], 3) + " %";
      if (q.size() > 1) t += QString("<br><br>%1: %2.").arg(s, q.mid(0, 8).join(", "));
    }
    lugarL_->setText(t);
    std::set<std::string> en_dep, en_prov;
    for (auto& x : u["partes"]) {
      if (x["nivel"] == "departamento" && x["parte"].get<double>() >= 1) en_dep.insert(x["nombre"]);
      if (x["nivel"] == "provincia" && x["parte"].get<double>() >= 1) en_prov.insert(x["nombre"]);
    }
    auto pasa = [](const Poligono& p, int clase) {
      Zona z;
      z.nombre = propio(QString::fromStdString(p.nombre));
      z.clase = clase;
      for (auto& r : p.anillos) {
        QPolygonF q;
        q.reserve(r.size());
        for (auto& w : r) q << QPointF(w.first, w.second);
        z.anillos << q;
      }
      return z;
    };
    auto caja_de = [](const QVector<Zona>& Z, double m) {
      QRectF c;
      for (auto& z : Z)
        if (z.clase == 1)
          for (auto& a : z.anillos) c |= a.boundingRect();
      const double g2 = m * std::max(c.width(), c.height());
      return c.adjusted(-g2, -g2, g2, g2);
    };
    Inserto a, b, d;
    a.titulo = "Perú";
    a.caja = QRectF(-81.9, -18.9, 13.8, 19.4);
    a.nombres = true;
    for (auto& p : limites(g, "paises"))
      if (p.nombre != "Peru") {
        static const QHash<QString, QString> N{{"Brazil", "Brasil"}, {"Ecuador", "Ecuador"}, {"Colombia", "Colombia"}, {"Bolivia", "Bolivia"}, {"Chile", "Chile"}};
        const QString n = QString::fromStdString(p.nombre);
        if (!N.contains(n)) continue;
        a.zonas << pasa(p, 2);
        a.zonas.back().nombre = N[n];
      }
    for (auto& p : limites(g, "departamentos")) a.zonas << pasa(p, en_dep.count(p.nombre) ? 1 : 0);
    b.titulo = en_dep.size() > 1 ? QString("Departamentos") : "Departamento de " + propio(QString::fromStdString(dep));
    for (auto& p : limites(g, "provincias"))
      if (en_dep.count(p.departamento)) b.zonas << pasa(p, en_prov.count(p.nombre) ? 1 : 0);
    {
      QRectF c;
      for (auto& z : b.zonas)
        for (auto& r : z.anillos) c |= r.boundingRect();
      const double g2 = .04 * std::max(c.width(), c.height());
      b.caja = c.adjusted(-g2, -g2, g2, g2);
    }
    b.nombres = true;
    d.titulo = en_prov.size() > 1 ? QString("Provincias y distritos") : "Provincia de " + propio(QString::fromStdString(prov));
    std::array<double, 4> k{180, 90, -180, -90};
    for (auto& z : b.zonas)
      if (z.clase == 1)
        for (auto& r : z.anillos) {
          const QRectF q = r.boundingRect();
          k = {std::min(k[0], q.left()), std::min(k[1], q.top()), std::max(k[2], q.right()), std::max(k[3], q.bottom())};
        }
    for (auto& p : limites(g, "distritos", &k)) d.zonas << pasa(p, en_prov.count(p.provincia) ? 1 : 0);
    d.caja = caja_de(d.zonas, .05);
    d.nombres = true;
    insertos_ = {a, b, d};
  } catch (const Error& e) {
    lugarL_->setText(e.what());
  }
}
void Laminas::cajetin() {
  sp_->ensureWidgetVisible(e_["reviso"], 0, 120);
  e_["empresa"]->setFocus();
  e_["empresa"]->selectAll();
}
void Laminas::ubicacion() { sp_->verticalScrollBar()->setValue(sp_->verticalScrollBar()->maximum()); }
QString Laminas::nombre(const QString& id) const {
  if (id == "actual") return actual_->nombre;
  for (auto& q : PL)
    if (id == q.id) return q.nombre;
  return id;
}
std::shared_ptr<const Tematico> Laminas::tema(const QString& id) {
  if (id == "actual") return actual_;
  if (id == "general") return nullptr;
  if (!hechos_.contains(id)) hechos_[id] = Ventana::tematico(producto(*c_, ss(id), par_), c_->m);
  return hechos_[id];
}
QVector<QPair<QString, QString>> Laminas::medidas(const json& r) const {
  QVector<QPair<QString, QString>> o;
  for (auto [k, no] : {std::pair{"area", "Área"}, {"perimetro", "Perímetro"}, {"zmax", "Altitud máxima"}, {"zmed", "Altitud media"}, {"zmin", "Altitud mínima"}, {"pendiente", "Pendiente media"},
                       {"cauce", "Cauce principal"}, {"s1085", "Pendiente 10-85"}, {"orden", "Orden (Strahler)"}, {"dd", "Dens. de drenaje"}, {"kc", "Compacidad Kc"}, {"tc", "T. de concentración"}})
    for (auto& v : r["valores"])
      if (v["id"] == k && v["v"].is_number()) o.push_back({no, numero_es(v["v"], 4) + " " + qs(v["unidad"])});
  return o;
}
Lamina Laminas::lamina(const QString& id, const QString& n) const {
  Lamina l;
  auto t = [&](const char* k, const QString& si = {}) {
    const QString x = e_[k]->text().trimmed();
    return x.isEmpty() ? si : x;
  };
  l.titulo = nombre(id);
  l.cuenca = qs(p_["cuenca"]["nombre_propio"]);
  l.lugar = lugar_;
  l.c = {t("empresa"), t("proyecto", qs(p_["nombre"])), t("cliente"), t("elaboro"), t("reviso"), t("responsable"), t("cip"), t("fecha", QDate::currentDate().toString("dd/MM/yyyy")),
         t("fuente", "Terreno: " + QFileInfo(qs(p_["terreno"]["ruta"])).completeBaseName() + (insertos_.isEmpty() ? "" : ". Límites: INEI")), {}, logo_};
  l.papel = papel_->currentData().toSizeF();
  l.rejilla = rejilla_->isChecked();
  l.numero = n.isEmpty() ? n : t("codigo") + n;
  l.insertos = insertos_;
  l.contorno = contorno_;
  l.datos = medidas(p_["cuenca"].contains("morfologia") ? p_["cuenca"]["morfologia"] : p_["cuenca"]);
  return l;
}
QStringList Laminas::elegidas() const {
  QStringList o;
  for (int i = 0; i < l_->topLevelItemCount(); i++)
    if (l_->topLevelItem(i)->checkState(0) == Qt::Checked) o << l_->topLevelItem(i)->data(0, Qt::UserRole).toString();
  return o;
}
void Laminas::muestra() {
  if (!isVisible()) return;
  auto* i = l_->currentItem();
  if (!c_ || !i) {
    v_->setPixmap({});
    v_->setText("Delimite primero una cuenca. Aquí verá la lámina tal como se imprime.");
    v_->adjustSize();
    return;
  }
  QString id = i->data(0, Qt::UserRole).toString();
  QApplication::setOverrideCursor(Qt::WaitCursor);
  try {
    const QStringList E = elegidas();
    const int n = E.indexOf(id);
    Lamina l = lamina(id, QString("%1").arg(n < 0 ? 1 : n + 1, 2, 10, QChar('0')));
    const double e = devicePixelRatioF();
    const QSizeF sitio = QSizeF(sv_->viewport()->size()) - QSizeF(36, 36);
    QSizeF t = l.papel.scaled(sitio * e * zoom_, Qt::KeepAspectRatio);
    QImage im(t.toSize(), QImage::Format_RGB32);
    if (im.isNull()) throw Error("memoria", "No hay memoria para dibujar la hoja tan grande.");
    im.fill(Qt::white);
    QPainter p(&im);
    const bool cu = mapa_.ve("curvas");
    const_cast<Mapa&>(mapa_).pon_ver("curvas", curvas_->isChecked());
    dibuja_lamina(p, im.rect(), l, mapa_, tema(id), im.width() / l.papel.width() * 25.4);
    const_cast<Mapa&>(mapa_).pon_ver("curvas", cu);
    p.end();
    im.setDevicePixelRatio(e);
    v_->setPixmap(QPixmap::fromImage(im));
    v_->adjustSize();
  } catch (const Error& x) {
    v_->setText(x.what());
    v_->adjustSize();
  }
  QApplication::restoreOverrideCursor();
}
void Laminas::pide(bool pdf) {
  if (!c_) {
    QMessageBox::information(this, "Láminas", "Delimite primero una cuenca.");
    return;
  }
  QStringList ids = elegidas();
  if (ids.isEmpty()) {
    QMessageBox::information(this, "Láminas", "Marque al menos una lámina de la lista.");
    return;
  }
  QSettings s;
  s.setValue("papel", papel_->currentIndex());
  s.setValue("lamina_curvas", curvas_->isChecked());
  QString r = pdf ? guarda_como(this, "Guardar láminas", "Láminas de " + qs(p_["cuenca"]["nombre_propio"]) + ".pdf", "PDF (*.pdf)") : elige_carpeta(this, "Carpeta para las imágenes");
  if (r.isEmpty()) return;
  if (guarda(r, ids)) QDesktopServices::openUrl(QUrl::fromLocalFile(r));
}
bool Laminas::guarda(const QString& r, const QStringList& ids) {
  const int D = 300;
  const QSizeF papel = papel_->currentData().toSizeF();
  QProgressDialog d("Dibujando las láminas…", "Detener", 0, ids.size(), this);
  d.setWindowModality(Qt::WindowModal);
  d.setMinimumDuration(0);
  const bool cu = mapa_.ve("curvas");
  const_cast<Mapa&>(mapa_).pon_ver("curvas", curvas_->isChecked());
  struct Vuelve {
    const Mapa& m;
    bool c;
    ~Vuelve() { const_cast<Mapa&>(m).pon_ver("curvas", c); }
  } vuelve{mapa_, cu};
  try {
    std::unique_ptr<QPdfWriter> w;
    QPainter p;
    if (r.endsWith(".pdf", Qt::CaseInsensitive)) {
      w = std::make_unique<QPdfWriter>(r);
      w->setResolution(D);
      w->setPageLayout(QPageLayout(QPageSize(QSizeF(std::min(papel.width(), papel.height()), std::max(papel.width(), papel.height())), QPageSize::Millimeter),
                                   papel.width() > papel.height() ? QPageLayout::Landscape : QPageLayout::Portrait, QMarginsF(0, 0, 0, 0)));
      w->setTitle("Láminas de " + qs(p_["cuenca"]["nombre_propio"]));
      w->setCreator(QString("YakuSheds ") + VERSION);
      if (!p.begin(w.get())) throw Error("archivo", "No se pudo escribir el PDF. ¿Está abierto en otro programa?");
    }
    for (int i = 0; i < ids.size(); i++) {
      d.setValue(i);
      QApplication::processEvents();
      if (d.wasCanceled()) return false;
      Lamina l = lamina(ids[i], QString("%1").arg(i + 1, 2, 10, QChar('0')));
      auto t = tema(ids[i]);
      if (w) {
        if (i) w->newPage();
        dibuja_lamina(p, QRectF(0, 0, w->width(), w->height()), l, mapa_, t, D);
      } else {
        QImage im((papel / 25.4 * D).toSize(), QImage::Format_RGB32);
        if (im.isNull()) throw Error("memoria", "No hay memoria para una imagen tan grande. Use un papel más pequeño.");
        im.setDotsPerMeterX((int)std::lround(D / .0254));
        im.setDotsPerMeterY((int)std::lround(D / .0254));
        im.fill(Qt::white);
        QPainter q(&im);
        dibuja_lamina(q, im.rect(), l, mapa_, t, D);
        q.end();
        QString f = QString("%1/%2 %3.png").arg(r).arg(i + 1, 2, 10, QChar('0')).arg(l.titulo);
        if (!im.save(f)) throw Error("archivo", "No se pudo escribir en esa carpeta.");
      }
    }
    if (w) p.end();
    d.setValue(ids.size());
    return true;
  } catch (const Error& e) {
    d.reset();
    QMessageBox::warning(this, "Láminas", e.what());
    return false;
  }
}
}  // namespace ys
