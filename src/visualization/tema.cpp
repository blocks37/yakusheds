#include "tema.h"
#include <QApplication>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QPixmapCache>
#include <QSvgRenderer>
namespace ys {
static bool OSCURO = false;
static const Colores CLARO{
    "#eef5f6", "#fafdfd", "#ffffff", "#d3e1e4", "#1b2b30",
    "#4a5f63", "#0a7486", "#dbf1f3", "#ffffff", "#1c62a8",
    "#7fb0d8", "#7d5000", "#fbeecb", "#9c2a1f", "#f9e2de",
    "#225f34", "#dcecdf", "#6b3f94", "#ebe1f4", {"#0072b5", "#d2691e", "#159a80", "#8a4fbf", "#b98a00", "#c23b6b"}};
static const Colores NOCHE{
    "#111817", "#1b2423", "#141c1b", "#36433f", "#e7edec",
    "#a5b4b1", "#2ec4b6", "#1c3f3e", "#08201e", "#74b2e8",
    "#3f76a6", "#e5b65a", "#4a3a17", "#f0968a", "#4a2520",
    "#8fcf9e", "#1f3f2a", "#c9a6ea", "#3a2a4a", {"#4a94d8", "#d9752f", "#1f9e88", "#9a6bd0", "#b38c1e", "#d65f8c"}};
const Colores& colores() { return OSCURO ? NOCHE : CLARO; }
bool tema_oscuro() { return OSCURO; }
static const QHash<QString, QString>& trazos() {
  static const QHash<QString, QString> h = {
#include "iconos.inc"
  };
  return h;
}
// Cada icono se pinta al tamaño que se le pide, y solo entonces. Los últimos quedan en la memoria de Qt, que tiene tope
class Dibujo : public QIconEngine {
  QString n_;
  QColor c_, g_;  // trazo y apagado; sin trazo, el dibujo es de color
  bool o_;

 public:
  Dibujo(const QString& n, const QColor& c, const QColor& g) : n_(n), c_(c), g_(g), o_(OSCURO) {}
  QIconEngine* clone() const override { return new Dibujo(*this); }
  QPixmap pixmap(const QSize& t, QIcon::Mode m, QIcon::State) override {
    const int l = std::max(1, std::min(t.width(), t.height()));
    const bool gris = m == QIcon::Disabled;
    const QString k = QString("ys-%1-%2-%3-%4-%5").arg(n_, c_.isValid() ? (gris ? g_ : c_).name() : QString("color")).arg(l).arg(o_).arg(gris);
    QPixmap p;
    if (!QPixmapCache::find(k, &p)) {
      p = QPixmap(l, l);
      p.fill(Qt::transparent);
      QPainter q(&p);
      if (gris && !c_.isValid()) q.setOpacity(.32);
      QSvgRenderer(svg(gris)).render(&q);
      q.end();
      QPixmapCache::insert(k, p);
    }
    return p;
  }
  void paint(QPainter* p, const QRect& r, QIcon::Mode m, QIcon::State e) override {
    const int l = std::min(r.width(), r.height());
    const qreal d = p->device() ? p->device()->devicePixelRatioF() : 1;
    p->drawPixmap(QRect(r.x() + (r.width() - l) / 2, r.y() + (r.height() - l) / 2, l, l), pixmap(QSize(l, l) * d, m, e));
  }
  QByteArray svg(bool gris) const;
};
QIcon icono(const QString& n, const QColor& c) { return QIcon(new Dibujo(n, c.isValid() ? c : colores().tinta, colores().linea.darker(OSCURO ? 80 : 115))); }
static const QHash<QString, QString>& pintados() {
  static const QHash<QString, QString> h = {
#include "iconos_color.inc"
  };
  return h;
}
static QString alias(const QString& n) {  // los nombres cortos de los iconos de trazo
  static const QHash<QString, QString> A{{"calc", "calcular"}, {"capa", "capas"}, {"mapa", "lamina"}, {"rio", "caudal"}, {"historial", "tiempo"}, {"foto", "imagen"}, {"param", "datos"},
                                         {"estacion", "interpola"}, {"deshacer", "deshacer_c"}, {"rehacer", "rehacer_c"}, {"giro", "girar"}, {"aviso", "avisos"}};
  return A.value(n, n);
}
bool hay_color(const QString& n) { return pintados().contains(alias(n)); }
QByteArray Dibujo::svg(bool gris) const {
  if (c_.isValid())
    return QString("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 20 20'><path d='%1' fill='none' stroke='%2' "
                   "stroke-width='1.5' stroke-linecap='round' stroke-linejoin='round'/></svg>")
        .arg(trazos().value(n_), (gris ? g_ : c_).name())
        .toUtf8();
  static const QHash<QChar, QString> D{{'T', "#12879a"}, {'B', "#0084c7"}, {'A', "#2ec4b6"}, {'O', "#eda032"}, {'R', "#cf4a32"}, {'G', "#4aa564"}, {'S', "#7a8b99"}, {'K', "#47707b"}, {'L', "#dcf0f1"}, {'W', "#ffffff"}, {'P', "#7a56b0"}, {'Y', "#ffe3ab"}, {'E', "#b18355"}, {'N', "#aadcf5"}},
      O{{'T', "#3aa7a5"}, {'B', "#45b0ea"}, {'A', "#2ec4b6"}, {'O', "#eda032"}, {'R', "#e8715b"}, {'G', "#62bd7c"}, {'S', "#93a5ae"}, {'K', "#c9d8d9"}, {'L', "#21464a"}, {'W', "#22302f"}, {'P', "#b195e0"}, {'Y', "#6b5426"}, {'E', "#c79a6c"}, {'N', "#27597a"}};
  const auto& C = o_ ? O : D;
  QString s = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'><g stroke-width='1.35' stroke-linecap='round' stroke-linejoin='round'>";
  for (auto& q : pintados().value(alias(n_)).split('|')) {
    auto a = q.split(';');
    if (a.size() != 3) continue;
    auto col = [&](const QString& x) { return x == "-" ? QString("none") : C.value(x.at(0)); };
    s += QString("<path fill='%1' stroke='%2' d='%3'/>").arg(col(a[0]), col(a[1]), a[2]);
  }
  return (s + "</g></svg>").toUtf8();
}
QIcon icono_color(const QString& n) { return hay_color(n) ? QIcon(new Dibujo(n, {}, {})) : icono(n); }
QPixmap marca(const QString& a, QSize t, double dpr) {
  QSvgRenderer r(a);
  QPixmap p(t * dpr);
  p.fill(Qt::transparent);
  QPainter q(&p);
  QSizeF v = r.defaultSize();
  v.scale(QSizeF(p.size()), Qt::KeepAspectRatio);
  r.render(&q, QRectF(QPointF((p.width() - v.width()) / 2, (p.height() - v.height()) / 2), v));
  q.end();
  p.setDevicePixelRatio(dpr);
  return p;
}
Insignia insignia_estado(const QString& e) {
  auto& c = colores();
  if (e == "no_adoptar") return {"No adoptar", c.error, c.errorF};
  if (e == "con_avisos") return {"Con avisos", c.aviso, c.avisoF};
  if (e == "desactualizado") return {"Desactualizado", c.sup, c.supF};
  if (e == "error") return {"No se pudo", c.error, c.errorF};
  if (e == "proceso") return {"En curso", c.acento, c.acentoF};
  if (e == "cancelado") return {"Cancelado", c.tinta2, c.fondo};
  return {"Calculado", c.ok, c.okF};
}
Insignia insignia_origen(const QString& o) {
  auto& c = colores();
  if (o == "medido") return {"M", c.ok, c.okF};
  if (o == "calculado") return {"C", c.agua, OSCURO ? QColor("#1d3447") : QColor("#dce8f5")};
  if (o == "tabla") return {"T", c.aviso, c.avisoF};
  if (o == "supuesto") return {"S", c.sup, c.supF};
  return {"?", c.error, c.errorF};
}
void pon_tema(bool o) {
  OSCURO = o;
  const Colores& c = colores();
  QPalette p;
  p.setColor(QPalette::Window, c.panel);
  p.setColor(QPalette::WindowText, c.tinta);
  p.setColor(QPalette::Base, c.lienzo);
  p.setColor(QPalette::AlternateBase, c.panel);
  p.setColor(QPalette::Text, c.tinta);
  p.setColor(QPalette::Button, c.panel);
  p.setColor(QPalette::ButtonText, c.tinta);
  p.setColor(QPalette::Highlight, o ? c.acento : QColor("#b9e6ea"));
  p.setColor(QPalette::HighlightedText, o ? c.sobre : c.tinta);
  p.setColor(QPalette::ToolTipBase, c.lienzo);
  p.setColor(QPalette::ToolTipText, c.tinta);
  p.setColor(QPalette::PlaceholderText, c.tinta2);
  p.setColor(QPalette::Link, c.agua);
  p.setColor(QPalette::Disabled, QPalette::Text, c.tinta2);
  p.setColor(QPalette::Disabled, QPalette::ButtonText, c.tinta2);
  p.setColor(QPalette::Disabled, QPalette::WindowText, c.tinta2);
  p.setColor(QPalette::Mid, c.linea);
  p.setColor(QPalette::Light, c.lienzo);
  p.setColor(QPalette::Dark, c.linea);
  qApp->setPalette(p);
  QString q = R"(
QMainWindow, #fondo { background: @fondo; }
QWidget#panel, QDockWidget > QWidget, QMenuBar, #cinta { background: @panel; }
QMenuBar { padding: 5px 4px 2px 4px; } QMenuBar::item { padding: 6px 9px; background: transparent; border-radius: 4px; } QMenuBar::item:selected { background: @acentoF; }
QMenu { background: @lienzo; border: 1px solid @linea; padding: 4px; } QMenu::item { padding: 6px 26px 6px 10px; border-radius: 3px; } QMenu::item:selected { background: @acentoF; } QMenu::separator { height: 1px; background: @linea; margin: 4px 8px; } QMenu::icon { padding-left: 6px; }
#cinta { border-bottom: 1px solid @linea; } #cinta QPushButton { padding: 5px 12px; } #flota { background: @panel; border: 1px solid @linea; border-radius: 7px; } #flota QToolButton { padding: 6px; }
QToolBar#tRiel { background: @panel; border: 0; border-right: 1px solid @linea; padding: 0; spacing: 0; } #riel { background: @panel; } #riel QToolButton { color: @tinta2; padding: 6px 2px 5px 2px; border-radius: 6px; font-size: 11px; } #riel QToolButton:hover { background: @fondo; color: @tinta; } #riel QToolButton:checked { background: @acentoF; color: @acento; font-weight: 600; }
QToolButton#segmento { background: transparent; border: 0; border-bottom: 2px solid transparent; border-radius: 0; padding: 6px 12px; color: @tinta2; } QToolButton#segmento:hover { color: @tinta; } QToolButton#segmento:checked { color: @acento; font-weight: 600; border-bottom: 2px solid @acento; }
QToolButton:checked { background: @acentoF; color: @acento; } QToolButton::menu-indicator { image: none; width: 0; } QToolButton:disabled { color: @linea; }
QScrollArea#tablero, #cuerpo { background: @fondo; } #cuerpo QLabel { background: transparent; }
QLabel#cifra { font-size: 21px; font-weight: 600; } QLabel#subtitulo { font-size: 15px; font-weight: 600; }
QPushButton#enlace { background: transparent; border: 0; color: @agua; padding: 4px 2px; } QPushButton#enlace:hover { text-decoration: underline; }
QPushButton#grande { background: @lienzo; border: 1px solid @linea; border-radius: 7px; text-align: left; padding: 0; } QPushButton#grande:hover { border-color: @acento; background: @acentoF; } QPushButton#grande:focus { border: 2px solid @acento; }
QTreeView#lista { background: transparent; } QTreeView#catalogo { background: @panel; } QLabel#vista { background: @fondo; border-radius: 6px; }
QToolBar { background: @panel; border: 0; border-top: 1px solid @linea; border-bottom: 1px solid @linea; spacing: 2px; padding: 3px 8px; } QToolBar::separator { width: 1px; background: @linea; margin: 5px 6px; }
QToolButton { border: 1px solid transparent; border-radius: 4px; padding: 5px 8px; background: transparent; } QToolButton:hover { background: @acentoF; } QToolButton:focus { border-color: @acento; }
QDockWidget { titlebar-close-icon: none; } QDockWidget::title { background: @panel; padding: 8px 12px 4px 12px; font-weight: 600; }
QMainWindow::separator { background: @fondo; width: 4px; height: 4px; } QMainWindow::separator:hover { background: @acento; } QSplitter::handle { background: @fondo; } QSplitter::handle:hover { background: @acento; }
QTreeView, QListView, QTableView { background: @lienzo; border: 0; outline: 0; gridline-color: @linea; selection-background-color: @acentoF; selection-color: @tinta; } #lateral QTreeView { background: @panel; }
QTreeView::item { padding: 4px 2px; background: transparent; } QTableView::item { padding: 0 6px; } QListView::item { background: transparent; } QTreeView::item:hover, QListView::item:hover { background: @acentoF; } QTreeView::item:selected, QListView::item:selected, QTableView::item:selected { background: @acentoF; color: @tinta; } QListView::item { padding: 6px 8px; border: 0; }
QHeaderView::section { background: @panel; color: @tinta2; border: 0; border-bottom: 1px solid @linea; border-right: 1px solid @linea; padding: 6px 8px; } QTableCornerButton::section { background: @panel; border: 0; }
QTabWidget::pane { border: 0; border-top: 1px solid @linea; } QTabBar { background: transparent; } QTabBar::tab { padding: 7px 14px; color: @tinta2; background: transparent; border: 0; border-bottom: 3px solid transparent; } QTabBar::tab:hover { color: @tinta; } QTabBar::tab:selected { color: @acento; font-weight: 600; border-bottom: 3px solid @acento; } QTabBar:focus { outline: 0; } QTabBar::close-button { image: url(:/cerrar@tono.svg); width: 12px; height: 12px; padding: 3px; border-radius: 4px; } QTabBar::close-button:hover { background: @acentoF; } QTabBar::tab:selected:focus { background: @acentoF; }
QLineEdit, QPlainTextEdit, QTextEdit, QComboBox, QSpinBox, QDateEdit { background: @lienzo; border: 1px solid @borde; border-radius: 4px; padding: 5px 7px; selection-background-color: @selec; selection-color: @selT; } QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus, QDateEdit:focus { border: 2px solid @acento; padding: 4px 6px; } QTextBrowser, QTextBrowser:focus { border: 0; padding: 0; background: @lienzo; } QLineEdit[falla="true"], QPlainTextEdit[falla="true"], QTableView[falla="true"] { border: 2px solid @error; }
QComboBox { combobox-popup: 0; } QComboBox::drop-down, QDateEdit::drop-down { border: 0; width: 22px; } QComboBox::down-arrow, QDateEdit::down-arrow { image: url(:/abajo@tono.svg); width: 12px; height: 12px; } QComboBox QAbstractItemView { background: @lienzo; border: 1px solid @linea; selection-background-color: @acentoF; selection-color: @tinta; }
QPushButton { background: @lienzo; border: 1px solid @borde; border-radius: 4px; padding: 6px 14px; } QPushButton:hover { background: @acentoF; } QPushButton:focus { border: 2px solid @acento; padding: 5px 13px; } QPushButton:disabled { color: @tinta2; background: @fondo; }
QPushButton#principal { background: @botonP; color: @botonT; border: 1px solid @botonL; font-weight: 600; } QPushButton#principal:hover { background: @botonH; } QPushButton#principal:focus { border: 2px solid @tinta; } QPushButton#principal:disabled { background: @linea; color: @tinta2; border-color: @linea; }
QLabel#titulo { font-size: 17px; font-weight: 600; } QLabel#menor, QLabel#ayuda { color: @tinta2; } QLabel#seccion { font-weight: 600; } QLabel#error { color: @error; }
QStatusBar { background: @panel; border-top: 1px solid @linea; color: @tinta2; } QStatusBar::item { border: 0; } QScrollArea { border: 0; background: transparent; } QScrollArea > QWidget > QWidget { background: @panel; } QScrollArea#tablero > QWidget > QWidget { background: @fondo; }
QScrollBar:vertical { background: transparent; width: 11px; } QScrollBar:horizontal { background: transparent; height: 11px; } QScrollBar::handle { background: @borde; border-radius: 4px; margin: 2px; min-height: 28px; min-width: 28px; } QScrollBar::handle:hover { background: @tinta2; } QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page { background: none; height: 0; width: 0; }
QProgressBar { border: 1px solid @linea; border-radius: 3px; background: @lienzo; text-align: center; height: 16px; } QProgressBar::chunk { background: @acento; } QToolTip { background: @lienzo; color: @tinta; border: 1px solid @linea; padding: 5px; }
QCheckBox::indicator, QTreeView::indicator, QRadioButton::indicator { width: 15px; height: 15px; } QTreeView::indicator, QCheckBox::indicator { border: 1px solid @borde; border-radius: 3px; background: @lienzo; } QTreeView::indicator:checked, QCheckBox::indicator:checked { background: @acento; border-color: @acento; image: url(:/ok@tono2.svg); } QRadioButton::indicator { border: 1px solid @borde; border-radius: 8px; background: @lienzo; } QRadioButton::indicator:checked { border: 1px solid @acento; background: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5, stop:0 @acento, stop:0.55 @acento, stop:0.65 @lienzo, stop:1 @lienzo); }
#soltar { background: @acentoF; border: 2px dashed @acento; border-radius: 9px; }
#tarjeta { background: @lienzo; border: 1px solid @linea; border-radius: 6px; } #dato { background: @lienzo; border: 1px solid @linea; border-radius: 4px; }
#barra { background: @barra; } #barra QLabel { color: @tinta; background: transparent; } #barra QLabel#proyecto { font-size: 13px; } #barra QToolButton { color: @tinta; border-radius: 4px; padding: 5px 7px; } #barra QToolButton:hover { background: @acentoF; } #barra QToolButton:disabled { color: @linea; }
QPushButton#buscador { background: @barraH; border: 1px solid @barraB; border-radius: 5px; color: @tinta2; text-align: left; padding: 5px 10px; } QPushButton#buscador:hover { border-color: @acento; background: @barraH; }
#cintaO { background: @lienzo; border-bottom: 1px solid @linea; } #pestanas { background: @panel; border-bottom: 1px solid @linea; } QStackedWidget#botones, QStackedWidget#botones > QWidget { background: @lienzo; }
QPushButton#archivo { background: @botonP; color: @botonT; border: 1px solid @botonL; border-radius: 5px; padding: 4px 15px; margin: 4px 2px; font-weight: 600; } QPushButton#archivo:hover { background: @botonH; } QPushButton#archivo::menu-indicator { image: none; width: 0; }
QToolButton#pestana { background: transparent; border: 0; border-bottom: 2px solid transparent; border-radius: 0; padding: 8px 12px 6px 12px; color: @tinta; } QToolButton#pestana:hover { background: @acentoF; } QToolButton#pestana:checked { color: @acento; font-weight: 600; border-bottom: 2px solid @acento; background: @lienzo; }
QLabel#grupo { color: @tinta2; font-size: 11px; padding: 0 2px; } QFrame#raya { background: @linea; border: 0; } QToolButton#plegar { padding: 4px; }
#segmentos { background: @panel; border: 1px solid @linea; border-radius: 7px; } QToolButton#tramo { padding: 5px 13px; border-radius: 5px; color: @tinta2; } QToolButton#tramo:checked { background: @lienzo; color: @acento; font-weight: 600; border: 1px solid @linea; }
#todo { background: @fondo; } QSplitter#partes::handle { background: @fondo; } #lado, #izquierda, #tira { background: @panel; } #lado { border: 1px solid @linea; border-radius: 6px; } #tira { border-radius: 6px; }
#cabL { border-bottom: 1px solid @linea; } #cabL QToolButton { padding: 4px; } QToolButton#panelB { padding: 3px 5px; } QStatusBar QToolButton { margin: 1px; }
QTabWidget#izquierda::pane { border: 0; border-top: 1px solid @linea; background: @panel; } QTabWidget#izquierda QTabBar::tab { padding: 7px 6px; } QTreeView#arbol, QTreeView#valores { background: @panel; } #izquierda QListView { background: @panel; }
#hoja { background: @fondo; } #mesa, QScrollArea#mesaS, QScrollArea#mesaS > QWidget > QWidget { background: @mesa; } QTextBrowser#papel { background: #ffffff; color: #15211f; }
QTabBar#fichas { background: @panel; } QTabBar#fichas::tab { padding: 8px 12px 7px 12px; } QTabBar#fichas QToolButton { background: @panel; }
#ecuacion { background: @lienzo; border: 1px solid @linea; border-left: 3px solid @acento; border-radius: 4px; }
QLabel#frase { font-size: 14px; } QLabel#grandota { font-size: 27px; font-weight: 600; }
QToolButton#mini { padding: 3px 5px; } QToolButton#plegable { text-align: left; font-weight: 600; padding: 7px 4px; border: 0; background: transparent; } #cabS { border-top: 1px solid @linea; }
QPushButton#pasoG { background: transparent; border: 1px solid transparent; border-radius: 6px; text-align: left; } QPushButton#pasoG:hover { background: @acentoF; } QPushButton#pasoG:focus { border: 1px solid @acento; }
#cuadrito { background: @lienzo; border: 1px solid @acento; border-radius: 8px; } QTableView#mini { border: 1px solid @linea; } QTableView#mini::item { border-right: 1px solid @linea; border-bottom: 1px solid @linea; } QLabel#logo { background: #ffffff; border: 1px dashed @borde; border-radius: 4px; color: #4d5c5a; }
)";
  // De más largo a más corto: @tinta2 antes que @tinta
  const QList<QPair<QString, QString>> k{
      {"@barraH", o ? "#16393d" : "#ffffff"}, {"@barraB", o ? "#24565b" : "#bcd3d8"}, {"@barra", o ? "#0b2a2e" : "#e2f3f5"}, {"@mesa", o ? "#0c1211" : "#dce7ea"},
      {"@botonP", o ? c.acento.name() : "#a5e5ea"}, {"@botonH", o ? c.acento.lighter(115).name() : "#c3eff2"}, {"@botonL", o ? c.acento.name() : "#62c3cd"}, {"@botonT", o ? c.sobre.name() : "#0d3b44"},
      {"@selec", o ? c.acento.name() : "#b9e6ea"}, {"@selT", o ? c.sobre.name() : c.tinta.name()},
      {"@tono2", o ? "-oscuro" : "-claro"}, {"@tono", o ? "-claro" : "-oscuro"},
      {"@acentoF", c.acentoF.name()},
      {"@acento", c.acento.name()},         {"@fondo", c.fondo.name()},
      {"@panel", c.panel.name()},           {"@lienzo", c.lienzo.name()},
      {"@linea", c.linea.name()},           {"@borde", (o ? c.linea.lighter(160) : c.linea.darker(140)).name()},
      {"@tinta2", c.tinta2.name()},         {"@tinta", c.tinta.name()},
      {"@agua", c.agua.name()},             {"@sobre", c.sobre.name()},           {"@error", c.error.name()}};
  for (auto& [a, b] : k) q.replace(a, b);
  qApp->setStyleSheet(q);
}
}  // namespace ys
