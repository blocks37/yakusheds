#include "formulario.h"
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QTableView>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <set>
#include "../visualization/grafica.h"
#include "../visualization/tema.h"
#include "hojas.h"
namespace ys {
static QString qs(const json& j) { return j.is_string() ? QString::fromStdString(j.get<std::string>()) : QString(); }
static QString crudo(double v) { return std::isnan(v) ? QString() : QString::number(v, 'g', 12); }
double lee_numero(const QString& t, bool* b) {
  QString s = t.trimmed();
  s.remove(' ').remove(QChar(0x202F)).remove(QChar(0xA0)).replace(QChar(0x2212), '-');
  int c = s.count(','), p = s.count('.');
  if (c == 1 && p == 0)
    s.replace(',', '.');
  else if (c && p) {
    if (s.lastIndexOf(',') > s.lastIndexOf('.')) {
      s.remove('.');
      s.replace(',', '.');
    } else
      s.remove(',');
  }
  bool q;
  double v = QLocale::c().toDouble(s, &q);
  if (b) *b = q && std::isfinite(v);
  return v;
}

QVariant ModeloTabla::data(const QModelIndex& i, int r) const {
  if (r == Qt::TextAlignmentRole) return int(Qt::AlignRight | Qt::AlignVCenter);
  if (i.row() >= (int)f_.size()) return {};
  double v = f_[i.row()][i.column()];
  if (r == Qt::DisplayRole || r == Qt::EditRole) return crudo(v);
  return {};
}
QVariant ModeloTabla::headerData(int s, Qt::Orientation o, int r) const {
  if (r != Qt::DisplayRole) return {};
  if (o == Qt::Vertical) return s < (int)f_.size() ? QVariant(s + 1) : QVariant("+");
  QString u = qs(c_[s]["unidad"]);
  return qs(c_[s]["nombre"]) + (u.isEmpty() ? "" : "\n" + u);
}
bool ModeloTabla::setData(const QModelIndex& i, const QVariant& v, int r) {
  if (r != Qt::EditRole) return false;
  QString t = v.toString().trimmed();
  double x = NaN;
  if (!t.isEmpty()) {
    bool b;
    x = lee_numero(t, &b);
    if (!b) return false;
  }
  if (i.row() == (int)f_.size()) {
    if (std::isnan(x)) return false;
    beginInsertRows({}, i.row() + 1, i.row() + 1);
    f_.push_back(Vec(c_.size(), NaN));
    endInsertRows();
  }
  f_[i.row()][i.column()] = x;
  emit dataChanged(i, i);
  emit cambio();
  return true;
}
void ModeloTabla::pon(const json& t) {
  beginResetModel();
  f_.clear();
  if (t.is_array())
    for (auto& q : t) {
      Vec v;
      for (auto& x : q) v.push_back(x.is_null() ? NaN : x.get<double>());
      v.resize(c_.size(), NaN);
      f_.push_back(v);
    }
  endResetModel();
  emit cambio();
}
json ModeloTabla::filas() const {
  json o = json::array();
  for (auto& q : f_) {
    bool hay = false;
    json v = json::array();
    for (double x : q) {
      hay |= !std::isnan(x);
      v.push_back(std::isnan(x) ? json(nullptr) : json(x));
    }
    if (hay) o.push_back(v);
  }
  return o;
}
void ModeloTabla::pega(const QString& t, QModelIndex d) {
  int r0 = d.isValid() ? d.row() : 0, c0 = d.isValid() ? d.column() : 0;
  beginResetModel();
  int r = r0;
  for (QString l : t.split('\n')) {
    l.remove('\r');
    if (l.trimmed().isEmpty()) continue;
    QStringList p = l.split(l.contains('\t') ? '\t' : ';');
    if (p.size() == 1 && c_.size() > 1) p = l.simplified().split(' ');
    Vec v;
    bool alguno = false;
    for (auto& x : p) {
      bool b;
      double q = lee_numero(x, &b);
      v.push_back(b ? q : NaN);
      alguno |= b;
    }
    if (!alguno) continue;
    while (r >= (int)f_.size()) f_.push_back(Vec(c_.size(), NaN));
    for (size_t k = 0; k < v.size() && c0 + k < c_.size(); k++) f_[r][c0 + k] = v[k];
    r++;
  }
  endResetModel();
  emit cambio();
}
void ModeloTabla::borra(const QModelIndexList& l) {
  for (auto& i : l)
    if (i.row() < (int)f_.size()) f_[i.row()][i.column()] = NaN;
  if (!l.isEmpty()) emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
  emit cambio();
}
void ModeloTabla::quita_filas(QList<int> f) {
  std::sort(f.rbegin(), f.rend());
  beginResetModel();
  for (int i : f)
    if (i < (int)f_.size()) f_.erase(f_.begin() + i);
  endResetModel();
  emit cambio();
}

class VistaTabla : public QTableView {
 public:
  using QTableView::QTableView;

 protected:
  void keyPressEvent(QKeyEvent* e) override {
    auto* m = static_cast<ModeloTabla*>(model());
    if (e->matches(QKeySequence::Paste)) {
      m->pega(QApplication::clipboard()->text(), currentIndex());
      return;
    }
    if (e->matches(QKeySequence::Copy)) {
      auto l = selectionModel()->selectedIndexes();
      std::sort(l.begin(), l.end());
      QString t;
      for (int i = 0; i < l.size(); i++) {
        if (i) t += l[i].row() != l[i - 1].row() ? '\n' : '\t';
        t += l[i].data().toString();
      }
      QApplication::clipboard()->setText(t);
      return;
    }
    if (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace) {
      m->borra(selectionModel()->selectedIndexes());
      return;
    }
    QTableView::keyPressEvent(e);
  }
};

Formulario::Formulario(const json& f, QWidget* p) : QWidget(p) {
  auto* v = new QVBoxLayout(this);
  v->setContentsMargins(14, 6, 14, 10);
  v->setSpacing(9);
  // Tres grupos, en el orden en que aparecen: qué se elige, las series y tablas, y los números
  QVBoxLayout* caja_[4] = {nullptr, nullptr, nullptr, nullptr};
  static const char* NG[4][2] = {{"metodos", "Opciones"}, {"serie", "Series y tablas"}, {"datos", "Valores"}, {"param", "Ecuaciones"}};
  auto clase = [](const json& e) { return e["tipo"] == "opcion" ? 0 : e["tipo"] == "lista" || e["tipo"] == "tabla" ? 1 : e["tipo"] == "texto" ? 3 : 2; };
  std::set<int> cuales;
  for (auto& e : f["entradas"]) cuales.insert(clase(e));
  auto grupo = [&](int k) {
    if (caja_[k]) return caja_[k];
    auto* w = new QWidget;
    auto* q = new QVBoxLayout(w);
    q->setContentsMargins(0, 0, 0, 4);
    q->setSpacing(9);
    if (cuales.size() > 1) {
      auto* h = new QHBoxLayout;
      h->setContentsMargins(0, 4, 0, 0);
      h->setSpacing(7);
      auto* i = new QLabel;
      i->setPixmap(icono_color(NG[k][0]).pixmap(18));
      h->addWidget(i);
      auto* l = new QLabel(NG[k][1]);
      l->setObjectName("seccion");
      h->addWidget(l, 1);
      q->addLayout(h);
    }
    v->addWidget(w);
    g_.push_back(w);
    return caja_[k] = q;
  };
  if (cuales.count(3)) grupo(3);  // lo que se escribe va primero
  for (auto& e : f["entradas"]) {
    C c;
    c.e = e;
    std::string t = e["tipo"];
    QString id = qs(e["id"]), nom = qs(e["nombre"]), u = qs(e["unidad"]);
    c.caja = new QWidget;
    auto* q = new QVBoxLayout(c.caja);
    q->setContentsMargins(0, 0, 0, 0);
    q->setSpacing(3);
    auto* fila = new QHBoxLayout;
    fila->setSpacing(6);
    c.rotulo = new QLabel(nom + (e.value("opcional", false) && !nom.contains("(opcional)") ? " (opcional)" : ""));
    c.rotulo->setWordWrap(true);
    bool corto = t == "numero" || t == "entero";
    if (corto) {
      auto* l = new QLineEdit;
      l->setAlignment(Qt::AlignRight);
      l->setFixedWidth(112);
      QString r;
      if (e.contains("min") && e.contains("max"))
        r = "De " + numero_es(e["min"], 6) + " a " + numero_es(e["max"], 6) + (u.isEmpty() ? "" : " " + u);
      if (e.contains("ayuda")) r = qs(e["ayuda"]) + "\n" + r;
      l->setToolTip(r);
      c.rotulo->setToolTip(r);
      l->setAccessibleDescription(r);
      connect(l, &QLineEdit::textEdited, this, &Formulario::avisa);
      c.editor = l;
      fila->addWidget(c.rotulo, 1);
      fila->addWidget(l);
      auto* un = new QLabel(u);
      un->setObjectName("menor");
      un->setMinimumWidth(34);
      un->setWordWrap(u.size() > 9);
      un->setMaximumWidth(74);
      fila->addWidget(un);
    } else if (t == "opcion") {
      auto* b = new QComboBox;
      for (auto& o : e["opciones"]) b->addItem(qs(o["nombre"]), qs(o["id"]));
      b->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
      b->setMinimumContentsLength(12);
      connect(b, &QComboBox::currentIndexChanged, this, [this] {
        visibles();
        avisa();
      });
      c.editor = b;
      q->addWidget(c.rotulo);
      fila->addWidget(b, 1);
    } else if (t == "texto") {
      const QString ej = qs(e["ejemplo"]);
      const int n = ej.count('\n') + 1;
      auto* l = new QPlainTextEdit;
      QFont fu("Consolas");
      fu.setStyleHint(QFont::Monospace);
      fu.setPointSizeF(font().pointSizeF());
      l->setFont(fu);
      l->setLineWrapMode(n > 1 ? QPlainTextEdit::NoWrap : QPlainTextEdit::WidgetWidth);
      l->setFixedHeight(n > 6 ? 340 : n > 1 ? 104 : 56);
      l->setTabChangesFocus(true);
      l->setPlaceholderText(n > 1 ? "Una por renglón" : "");
      connect(l, &QPlainTextEdit::textChanged, this, &Formulario::avisa);
      c.editor = l;
      auto* cab = new QHBoxLayout;
      cab->addWidget(c.rotulo, 1);
      auto* b = new QToolButton;
      b->setIcon(icono_color("ejemplo"));
      b->setProperty("icono", "ejemplo");
      b->setText("Ejemplo");
      b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
      b->setToolTip("Escribir el ejemplo. Ctrl+Z vuelve a lo que había");
      connect(b, &QToolButton::clicked, this, [l, ej] {
        QTextCursor k(l->document());
        k.select(QTextCursor::Document);
        k.insertText(ej);
      });
      cab->addWidget(b);
      q->addLayout(cab);
      q->addWidget(l);
      if (e.contains("ayuda")) {
        auto* a = new QLabel(qs(e["ayuda"]));
        a->setObjectName("menor");
        a->setWordWrap(true);
        q->addWidget(a);
      }
    } else {
      c.nota = new QLabel;
      c.nota->setObjectName("menor");
      c.nota->setWordWrap(true);
      auto* cab = new QHBoxLayout;
      cab->addWidget(c.rotulo, 1);
      auto* ej = new QToolButton;
      ej->setIcon(icono_color("ejemplo"));
      ej->setProperty("icono", "ejemplo");
      ej->setText("Ejemplo");
      ej->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
      ej->setToolTip("Ver cómo deben venir estos datos");
      connect(ej, &QToolButton::clicked, this, [this, ej, e, id] {
        ventana_ejemplo(ej, {muestra_campo(e)}, [this, e, id](int) { pon(json{{id.toStdString(), e["ejemplo"]}}), avisa(); });
      });
      cab->addWidget(ej);
      auto* ar = new QToolButton;
      ar->setIcon(icono_color("importar"));
      ar->setProperty("icono", "importar");
      ar->setToolTip("Traer de un archivo CSV o de texto");
      ar->setAccessibleName("Traer de un archivo");
      connect(ar, &QToolButton::clicked, this, [this, id] { emit pide_archivo(id); });
      cab->addWidget(ar);
      if (t == "lista") {
        auto* se = new QToolButton;
        se->setIcon(icono_color("serie"));
        se->setProperty("icono", "serie");
        se->setToolTip("Traer una serie del proyecto");
        se->setAccessibleName("Traer una serie del proyecto");
        connect(se, &QToolButton::clicked, this, [this, id] { emit pide_serie(id); });
        cab->addWidget(se);
      }
      q->addLayout(cab);
      if (t == "lista") {
        auto* l = new QPlainTextEdit;
        l->setPlaceholderText("Un dato por línea. Vacío o - si falta.");
        l->setFixedHeight(104);
        l->setTabChangesFocus(true);
        connect(l, &QPlainTextEdit::textChanged, this, [this, id] {
          if (auto* k = busca(id)) cuenta(*k);
          avisa();
        });
        c.editor = l;
      } else {
        auto* t2 = new VistaTabla;
        c.modelo = new ModeloTabla(e["columnas"], t2);
        t2->setModel(c.modelo);
        if (e["columnas"].size() > 6) {  // muchas columnas: se corren de lado en vez de apretarse
          t2->horizontalHeader()->setDefaultSectionSize(66);
          t2->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        } else
          t2->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t2->verticalHeader()->setDefaultSectionSize(25);
        t2->verticalHeader()->setMinimumWidth(34);
        t2->setFixedHeight(214);
        t2->setTabKeyNavigation(false);
        t2->setContextMenuPolicy(Qt::CustomContextMenu);
        auto* m = c.modelo;
        connect(t2, &QWidget::customContextMenuRequested, this, [t2, m](QPoint pt) {
          QMenu mm;
          mm.addAction("Pegar", [t2, m] { m->pega(QApplication::clipboard()->text(), t2->currentIndex()); });
          mm.addAction("Quitar filas", [t2, m] {
            QList<int> l;
            for (auto& i : t2->selectionModel()->selectedIndexes())
              if (!l.contains(i.row())) l << i.row();
            m->quita_filas(l);
          });
          mm.addAction("Vaciar la tabla", [m] { m->pon(json::array()); });
          mm.exec(t2->viewport()->mapToGlobal(pt));
        });
        connect(m, &ModeloTabla::cambio, this, [this, id] {
          if (auto* k = busca(id)) cuenta(*k);
          avisa();
        });
        c.editor = t2;
        t2->setToolTip("Puede pegar desde Excel con Ctrl+V");
      }
      q->addWidget(c.editor);
      fila->addWidget(c.nota, 1);
    }
    c.editor->setAccessibleName(nom + (u.isEmpty() ? "" : ", " + u));
    if (e.value("exige_origen", false)) {
      c.origen = new QToolButton;
      c.origen->setPopupMode(QToolButton::InstantPopup);
      c.origen->setFixedSize(30, 28);
      auto* m = new QMenu(c.origen);
      for (auto [o, x] : {std::pair{"medido", "M · Medido"},
                          {"calculado", "C · Calculado"},
                          {"tabla", "T · De una tabla o norma"},
                          {"supuesto", "S · Supuesto"}})
        m->addAction(x, [this, id, o] {
          if (auto* k = busca(id)) {
            pon_origen(*k, o, k->n);
            avisa();
          }
        });
      c.origen->setMenu(m);
      fila->addWidget(c.origen);
    } else if (corto)
      fila->addSpacing(36);
    q->addLayout(fila);
    if (corto && c.origen) {
      c.nota = new QLabel;
      c.nota->setObjectName("menor");
      c.nota->setWordWrap(true);
      q->addWidget(c.nota);
      c.nota->hide();
    }
    c.falla = new QLabel;
    c.falla->setObjectName("error");
    c.falla->setWordWrap(true);
    c.falla->hide();
    q->addWidget(c.falla);
    grupo(clase(e))->addWidget(c.caja);
    c_.push_back(c);
  }
  v->addStretch();
  for (auto& c : c_)
    if (c.origen) pon_origen(c, "", "");
  visibles();
}
void Formulario::avisa() {
  if (!cargando_) emit cambio();
}
Formulario::C* Formulario::busca(const QString& id) {
  for (auto& c : c_)
    if (qs(c.e["id"]) == id) return &c;
  return nullptr;
}
void Formulario::pon_origen(C& c, const QString& o, const QString& n) {
  c.o = o;
  c.n = n;
  if (!c.origen) return;
  Insignia i = insignia_origen(o);
  if (o.isEmpty() && c.e.value("opcional", false)) i = {"?", colores().tinta2, colores().panel};
  c.origen->setText(i.texto);
  c.origen->setStyleSheet(QString("QToolButton{background:%1;color:%2;font-weight:700;border:1px solid "
                                  "%2;border-radius:4px;padding:0} QToolButton::menu-indicator{image:none}")
                              .arg(i.fondo.name(), i.tinta.name()));
  QString d = o.isEmpty() ? "Falta decir de dónde sale este dato" : "Origen: " + o;
  c.origen->setToolTip(d);
  c.origen->setAccessibleName("Origen de " + qs(c.e["nombre"]) + ": " + (o.isEmpty() ? "falta" : o));
  if (c.nota && !c.modelo && qs(c.e["tipo"]) != "lista") {
    c.nota->setText(n);
    c.nota->setVisible(!n.isEmpty());
  }
}
void Formulario::cuenta(C& c) {
  if (!c.nota) return;
  int n = 0, h = 0;
  if (c.modelo)
    n = c.modelo->filas().size();
  else
    for (QString l : static_cast<QPlainTextEdit*>(c.editor)->toPlainText().split('\n')) {
      l = l.trimmed();
      if (l == "-" || l == "–")
        h++;
      else if (!l.isEmpty())
        n++;
    }
  QString u = c.modelo ? (n == 1 ? " fila" : " filas") : (n == 1 ? " dato" : " datos");
  c.nota->setText(QString::number(n) + u + (h ? ", " + QString::number(h) + " huecos" : "") +
                  (c.n.isEmpty() ? "" : " · " + c.n));
}
void Formulario::visibles() {
  for (auto& c : c_) {
    bool v = true;
    if (c.e.contains("cuando")) {
      QString q = qs(c.e["cuando"]);
      int p = q.indexOf('=');
      C* k = busca(q.left(p));
      v = k && q.mid(p + 1).split('|').contains(static_cast<QComboBox*>(k->editor)->currentData().toString());
    }
    c.caja->setVisible(v);
    c.ve = v;
  }
  for (auto* w : g_)
    w->setVisible(std::any_of(c_.begin(), c_.end(), [&](const C& c) { return c.ve && c.caja->parentWidget() == w; }));
}
void Formulario::pon(const json& d) {
  cargando_ = true;
  for (auto& c : c_) {
    std::string id = c.e["id"];
    if (!d.contains(id)) continue;
    json v = d[id];
    QString o, n;
    if (v.is_object()) {
      o = qs(v.value("origen", json("")));
      n = qs(v.value("nota", json("")));
      json w = v["v"];
      v = w;
    }
    std::string t = c.e["tipo"];
    if (v.is_null()) {
      if (auto* l = qobject_cast<QLineEdit*>(c.editor)) l->clear();
    } else if (t == "texto")
      static_cast<QPlainTextEdit*>(c.editor)->setPlainText(qs(v));
    else if (t == "opcion") {
      auto* b = static_cast<QComboBox*>(c.editor);
      b->setCurrentIndex(std::max(0, b->findData(qs(v))));
    } else if (t == "tabla")
      c.modelo->pon(v);
    else if (t == "lista") {
      QStringList l;
      for (auto& x : v) l << (x.is_null() ? QString("-") : crudo(x));
      static_cast<QPlainTextEdit*>(c.editor)->setPlainText(l.join('\n'));
    } else
      static_cast<QLineEdit*>(c.editor)->setText(crudo(v));
    pon_origen(c, o, n);
    if (c.nota && (c.modelo || t == "lista")) cuenta(c);
  }
  visibles();
  cargando_ = false;
  emit cambio();
}
json Formulario::datos() const {
  json o = json::object();
  for (auto& c : c_) {
    if (c.caja->isHidden()) continue;
    std::string id = c.e["id"], t = c.e["tipo"];
    json v;
    std::string nom = c.e["nombre"];
    if (t == "opcion")
      v = static_cast<QComboBox*>(c.editor)->currentData().toString().toStdString();
    else if (t == "texto") {
      const QString s = static_cast<QPlainTextEdit*>(c.editor)->toPlainText();
      if (s.trimmed().isEmpty()) {
        if (c.e.value("opcional", false)) continue;
        throw Error("falta_dato", "Falta «" + nom + "».", id);
      }
      v = s.toStdString();
    } else if (t == "tabla") {
      v = c.modelo->filas();
      if (v.empty() && c.e.value("opcional", false)) continue;
    } else if (t == "lista") {
      v = json::array();
      int k = 0;
      for (QString l : static_cast<QPlainTextEdit*>(c.editor)->toPlainText().split(QRegularExpression("[\\n;\\t]"))) {
        l = l.trimmed();
        if (l.isEmpty()) continue;
        k++;
        if (l == "-" || l == "–" || l.compare("NA", Qt::CaseInsensitive) == 0) {
          v.push_back(nullptr);
          continue;
        }
        bool b;
        double x = lee_numero(l, &b);
        if (!b)
          throw Error("dato",
                      "«" + nom + "», dato " + std::to_string(k) + ": «" + l.toStdString() + "» no es un número.", id);
        v.push_back(x);
      }
      if (v.empty() && c.e.value("opcional", false)) continue;
    } else {
      QString s = static_cast<QLineEdit*>(c.editor)->text().trimmed();
      if (s.isEmpty()) {
        if (c.e.value("opcional", false)) continue;
        throw Error("falta_dato", "Falta «" + nom + "».", id);
      }
      bool b;
      double x = lee_numero(s, &b);
      if (!b) throw Error("dato", "«" + s.toStdString() + "» no es un número.", id);
      v = t == "entero" && x == std::floor(x) ? json((long long)x) : json(x);
    }
    if (c.origen) {
      json q{{"v", v}};
      if (!c.o.isEmpty()) q["origen"] = c.o.toStdString();
      if (!c.n.isEmpty()) q["nota"] = c.n.toStdString();
      o[id] = q;
    } else
      o[id] = v;
  }
  return o;
}
void Formulario::limpia_fallas() {
  for (auto& c : c_)
    if (c.falla->isVisibleTo(this)) {
      c.falla->hide();
      c.editor->setProperty("falla", false);
      c.editor->style()->unpolish(c.editor);
      c.editor->style()->polish(c.editor);
    }
}
void Formulario::marca_falla(const QString& id, const QString& m) {
  if (auto* c = busca(id)) {
    c->falla->setText(m);
    c->falla->show();
    c->editor->setProperty("falla", true);
    c->editor->style()->unpolish(c->editor);
    c->editor->style()->polish(c->editor);
    c->editor->setFocus();
  }
}
void Formulario::retema() {
  for (auto& c : c_)
    if (c.origen) pon_origen(c, c.o, c.n);
  for (auto* b : findChildren<QToolButton*>())
    if (QString i = b->property("icono").toString(); !i.isEmpty()) b->setIcon(icono_color(i));
}
QString Formulario::campo_tabla() const {
  for (auto& c : c_)
    if (!c.caja->isHidden() && (c.e["tipo"] == "tabla" || c.e["tipo"] == "lista")) return qs(c.e["id"]);
  return {};
}
}  // namespace ys
