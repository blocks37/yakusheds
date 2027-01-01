#include "formula.h"
#include <QRegularExpression>
#include <QFontDatabase>
#include <QPainterPath>
#include <memory>
#include <vector>
#include "tema.h"
namespace ys {
namespace {
struct Letra {
  QString recta, cursiva;
};
const Letra& letra() {
  static const Letra l = [] {
    auto f = [](const char* r) {
      int i = QFontDatabase::addApplicationFont(r);
      auto n = i < 0 ? QStringList() : QFontDatabase::applicationFontFamilies(i);
      return n.isEmpty() ? QString("Cambria") : n[0];
    };
    return Letra{f(":/stix.ttf"), f(":/stix-cursiva.ttf")};
  }();
  return l;
}
QFont fuente(double c, bool cursiva) {
  QFont f(cursiva ? letra().cursiva : letra().recta);
  f.setPixelSize(std::max(1, (int)std::lround(c)));
  f.setItalic(cursiva);
  return f;
}
// Una caja con ancho, alto sobre la línea y hondura bajo ella
struct Caja {
  double w = 0, a = 0, d = 0;
  virtual ~Caja() = default;
  virtual void mide(double c) = 0;
  virtual void pinta(QPainter& p, double x, double y) const = 0;
};
using P = std::shared_ptr<Caja>;
struct Texto : Caja {
  QString t;
  bool cur;
  double c = 0, izq = 0, der = 0;
  Texto(QString s, bool i, double e = 0, double g = 0) : t(std::move(s)), cur(i), izq(e), der(g) {}
  void mide(double k) override {
    c = k;
    QFontMetricsF f(fuente(c, cur));
    w = f.horizontalAdvance(QString(t).remove(QChar(0x304))) + (izq + der) * c + (cur ? .04 * c : 0);
    QRectF r = f.tightBoundingRect(t.isEmpty() ? "x" : QString(t).remove(QChar(0x304)));
    a = std::max(-r.top() + (t.contains(QChar(0x304)) ? .2 * c : 0), .45 * c), d = std::max(r.bottom(), 0.0);
  }
  void pinta(QPainter& p, double x, double y) const override {
    p.setFont(fuente(c, cur));
    if (!t.contains(QChar(0x304))) {
      p.drawText(QPointF(x + izq * c, y), t);
      return;
    }
    // La raya de la media (x̄) se dibuja a mano: la letra la pone corrida hacia la derecha
    const QFontMetricsF f(p.font());
    double u = x + izq * c;
    for (int i = 0; i < t.size(); i++) {
      if (t[i] == QChar(0x304)) continue;
      p.drawText(QPointF(u, y), QString(t[i]));
      const QRectF r = f.tightBoundingRect(QString(t[i]));
      if (i + 1 < t.size() && t[i + 1] == QChar(0x304))
        p.fillRect(QRectF(u + r.left() + (cur ? .06 * c : 0), y + r.top() - .13 * c, r.width(), std::max(1.0, .05 * c)), p.pen().color());
      u += f.horizontalAdvance(t[i]);
    }
  }
};
struct Fila : Caja {
  std::vector<P> h;
  void mide(double c) override {
    w = a = d = 0;
    for (auto& q : h) q->mide(c), w += q->w, a = std::max(a, q->a), d = std::max(d, q->d);
  }
  void pinta(QPainter& p, double x, double y) const override {
    for (auto& q : h) q->pinta(p, x, y), x += q->w;
  }
};
struct Fraccion : Caja {
  P n, m;
  double e = 0;
  void mide(double c) override {
    n->mide(c * .86), m->mide(c * .86);
    e = c * .26;  // altura de la raya
    w = std::max(n->w, m->w) + .34 * c;
    a = e + .16 * c + n->d + n->a;
    d = -e + .16 * c + m->a + m->d;
    g_ = c;
  }
  void pinta(QPainter& p, double x, double y) const override {
    p.save();
    p.setPen(QPen(p.pen().color(), std::max(.8, .055 * g_)));
    p.drawLine(QPointF(x + .08 * g_, y - e), QPointF(x + w - .08 * g_, y - e));
    p.restore();
    n->pinta(p, x + (w - n->w) / 2, y - e - .16 * g_ - n->d);
    m->pinta(p, x + (w - m->w) / 2, y - e + .16 * g_ + m->a);
  }
  double g_ = 0;
};
struct Indice : Caja {
  P b, s, i;  // base, arriba, abajo
  double us = 0, ui = 0;
  void mide(double c) override {
    b->mide(c);
    w = b->w, a = b->a, d = b->d;
    double x = 0;
    if (s) {
      s->mide(c * .68);
      us = std::max(.4 * c, b->a - .3 * c) + s->d * .3;
      a = std::max(a, us + s->a);
      x = s->w;
    }
    if (i) {
      i->mide(c * .68);
      ui = std::max(.2 * c, b->d * .8);
      d = std::max(d, ui + i->d);
      x = std::max(x, i->w);
    }
    w += x + .06 * c;
  }
  void pinta(QPainter& p, double x, double y) const override {
    b->pinta(p, x, y);
    if (s) s->pinta(p, x + b->w, y - us);
    if (i) i->pinta(p, x + b->w, y + ui);
  }
};
struct Parentesis : Caja {
  P q;
  QChar i, f;
  double c = 0, m = 0;
  Parentesis(P x, QChar a0, QChar b0) : q(std::move(x)), i(a0), f(b0) {}
  void mide(double k) override {
    c = k;
    q->mide(k);
    a = std::max(q->a, .68 * k) + .06 * k, d = std::max(q->d, .2 * k) + .06 * k;
    m = i == '|' ? .2 * k : (.24 + .05 * std::min(2.0, (a + d) / k)) * k;
    w = q->w + 2 * m;
  }
  void lado(QPainter& p, double x, double y, QChar t, bool der) const {
    const double y0 = y - a, y1 = y + d, h = y1 - y0, l = m - .1 * c;
    auto X = [&](double u) { return der ? x + m - .05 * c - u : x + .05 * c + u; };
    QPainterPath g;
    if (t == '(' || t == ')') {
      g.moveTo(X(l), y0), g.cubicTo(X(-.02 * c), y0 + h * .28, X(-.02 * c), y0 + h * .72, X(l), y1);
    } else if (t == '[' || t == ']') {
      g.moveTo(X(l), y0), g.lineTo(X(.02 * c), y0), g.lineTo(X(.02 * c), y1), g.lineTo(X(l), y1);
    } else if (t == '|') {
      g.moveTo(X(l / 2), y0), g.lineTo(X(l / 2), y1);
    } else {
      const double k = h / 2;
      g.moveTo(X(l), y0), g.cubicTo(X(.1 * c), y0, X(l * .9), y0 + k * .9, X(0), y0 + k), g.cubicTo(X(l * .9), y1 - k * .9, X(.1 * c), y1, X(l), y1);
    }
    p.save();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(p.pen().color(), std::max(.9, .06 * c), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(g);
    p.restore();
  }
  void pinta(QPainter& p, double x, double y) const override {
    lado(p, x, y, i, false);
    q->pinta(p, x + m, y);
    lado(p, x + m + q->w, y, f, true);
  }
};
struct Raiz : Caja {
  P q;
  double c = 0;
  void mide(double k) override {
    c = k;
    q->mide(k);
    w = q->w + .78 * k, a = q->a + .2 * k, d = q->d + .04 * k;
  }
  void pinta(QPainter& p, double x, double y) const override {
    QPainterPath g;
    const double t = y - a + .06 * c;
    g.moveTo(x + .06 * c, y - .28 * c), g.lineTo(x + .2 * c, y - .36 * c), g.lineTo(x + .38 * c, y + d), g.lineTo(x + .62 * c, t), g.lineTo(x + w - .04 * c, t);
    p.save();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(p.pen().color(), std::max(.9, .06 * c), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(g);
    p.restore();
    q->pinta(p, x + .66 * c, y);
  }
};

// Lectura del texto
const QString SUP = QStringLiteral("⁰¹²³⁴⁵⁶⁷⁸⁹⁺⁻ⁿⁱʷᵇᵈʳ"), SUPn = QStringLiteral("0123456789+−niwbdr"), SUB = QStringLiteral("₀₁₂₃₄₅₆₇₈₉₊₋ᵢⱼₐₑₒₓₘₙₚₛₜᵣₖₗ"), SUBn = QStringLiteral("0123456789+−ijaeoxmnpstrkl");
bool letra_(QChar c) { return (c.isLetter() && !SUP.contains(c) && !SUB.contains(c)) || c == u'Σ' || c == u'∂' || c == u'Δ' || c == u'′' || c == u'°' || c == u'%' || c == u'∞' || c.category() == QChar::Mark_NonSpacing; }
struct Lector {
  QString s;
  int i = 0;
  bool mal = false;
  bool fin() const { return i >= s.size(); }
  QChar c(int k = 0) const { return i + k < s.size() ? s[i + k] : QChar(0); }
  void blancos() {
    while (c() == ' ') i++;
  }
  static QChar cierra(QChar a) { return a == '(' ? ')' : a == '[' ? ']' : a == '{' ? '}' : a == u'⟨' ? QChar(u'⟩') : '|'; }
  P grupo(bool sin) {  // desde el paréntesis que abre
    const QChar a = c(), b = cierra(a);
    i++;
    P q = expresion(b);
    if (c() != b) mal = true;
    else i++;
    if (sin && a != '|') return q;
    return std::make_shared<Parentesis>(q, a, b);
  }
  P numero() {
    int k = i;
    while (c().isDigit() || (c() == '.' && c(1).isDigit()) || ((c() == ' ' || c() == QChar(0x202F) || c() == QChar(0x2009)) && c(-1).isDigit() && c(1).isDigit() && c(2).isDigit() && c(3).isDigit() && !c(4).isDigit())) i++;
    return std::make_shared<Texto>(s.mid(k, i - k), false);
  }
  P palabra() {
    int k = i;
    while (letra_(c())) i++;
    QString t = s.mid(k, i - k);
    static const QStringList F{"ln", "log", "exp", "máx", "mín", "max", "min", "sen", "cos", "tan", "tanh", "erfc", "media", "si", "con", "de", "en", "el", "la", "y", "a", "por", "los", "las", "del", "un", "una", "se", "su", "al", "no", "sin", "que", "lo", "mes", "vez", "mm", "km", "ha", "día"};
    const bool cur = !F.contains(t) && (t.size() <= 3 || t[0] == u'Δ' || t[0] == u'Σ' || t.toUpper() == t);
    // Los nombres de varias mayúsculas se leen mejor rectos
    const bool sigla = t.size() > 2 && t.toUpper() == t;
    const bool fun = F.contains(t) && t.size() > 1;
    return std::make_shared<Texto>(t, cur && !sigla, 0, fun && c() == ' ' ? .22 : 0);
  }
  P atomo() {
    P b;
    const QChar k = c();
    if (k == '(' || k == '[' || k == '{' || k == u'⟨') b = grupo(false);
    else if (k == '|') b = grupo(false);
    else if (k == u'√' || k == u'∛') {
      i++;
      auto r = std::make_shared<Raiz>();
      if (c() == '(' || c() == '[' || c() == '{') r->q = grupo(true);
      else r->q = con_indices();
      b = r;
    } else if (k.isDigit()) b = numero();
    else if (letra_(k)) b = palabra();
    else {
      b = std::make_shared<Texto>(QString(k), false);
      i++;
    }
    return b;
  }
  P con_indices() {
    P b = atomo(), u, d;
    for (;;) {
      if (SUP.contains(c()) && !fin()) {
        QString t;
        while (!fin() && SUP.contains(c())) t += SUPn[SUP.indexOf(c())], i++;
        u = std::make_shared<Texto>(t, t[0].isLetter());
      } else if (SUB.contains(c()) && !fin()) {
        QString t;
        while (!fin() && SUB.contains(c())) t += SUBn[SUB.indexOf(c())], i++;
        d = std::make_shared<Texto>(t, t[0].isLetter());
      } else if (c() == '_' && c(1) != ' ') {
        i++;
        int k = i;
        while (c().isLetterOrNumber()) i++;
        d = std::make_shared<Texto>(s.mid(k, i - k), false);
      } else if (c() == '^') {
        i++;
        if (c() == '(' || c() == '{' || c() == '[') u = grupo(true);
        else {
          auto f = std::make_shared<Fila>();
          if (c() == u'−' || c() == '-') f->h.push_back(std::make_shared<Texto>("−", false)), i++;
          f->h.push_back(atomo());
          u = f;
        }
      } else
        break;
    }
    if (!u && !d) return b;
    auto r = std::make_shared<Indice>();
    r->b = b, r->s = u, r->i = d;
    return r;
  }
  static P pela(P q) {
    if (auto* k = dynamic_cast<Parentesis*>(q.get()); k && k->i != '|') return k->q;
    return q;
  }
  static bool sigue(QChar k) { return k.isDigit() || letra_(k) || QStringLiteral("([{√|").contains(k); }
  // Factores pegados sin espacio: 2πr, Kx(…)
  P cadena(QChar hasta) {
    auto f = std::make_shared<Fila>();
    f->h.push_back(con_indices());
    while (!fin() && c() != hasta && sigue(c())) f->h.push_back(con_indices());
    return f->h.size() == 1 ? f->h[0] : P(f);
  }
  P termino(QChar hasta) {
    P n = cadena(hasta);
    while (c() == '/' && c(1) != ' ') {
      i++;
      P m = con_indices();
      if (dynamic_cast<Parentesis*>(m.get()) == nullptr)
        while (!fin() && c() != hasta && (letra_(c()) || c() == '(')) {  // sin(x), Γ(n), 2B
          auto f = std::make_shared<Fila>();
          f->h = {m, con_indices()};
          m = f;
        }
      auto r = std::make_shared<Fraccion>();
      r->n = pela(n), r->m = pela(m);
      n = r;
      if (!fin() && c() != hasta && sigue(c())) {
        auto f = std::make_shared<Fila>();
        f->h = {n, cadena(hasta)};
        n = f;
      }
    }
    return n;
  }
  P expresion(QChar hasta) {
    auto f = std::make_shared<Fila>();
    while (!fin() && c() != hasta) {
      const QChar k = c();
      if (k == ' ') {
        blancos();
        if (!f->h.empty() && !fin() && c() != hasta && sigue(c())) f->h.push_back(std::make_shared<Texto>("", false, .28));
        continue;
      }
      if (QStringLiteral(")]}⟩").contains(k)) {
        mal = true;
        i++;
        continue;
      }
      if (QStringLiteral("=<>≤≥≈≠∝→±").contains(k)) f->h.push_back(std::make_shared<Texto>(QString(k), false, .28, .28)), i++;
      else if (QStringLiteral("+−-×").contains(k)) {
        const bool uno = f->h.empty() || dynamic_cast<Texto*>(f->h.back().get()) == nullptr ? f->h.empty() : QStringLiteral("=<>≤≥≈≠∝→±,;(").contains(static_cast<Texto*>(f->h.back().get())->t) && !static_cast<Texto*>(f->h.back().get())->t.isEmpty();
        f->h.push_back(std::make_shared<Texto>(k == '-' ? QStringLiteral("−") : QString(k), false, uno ? 0 : .2, uno ? .03 : .2)), i++;
      } else if (k == u'·') f->h.push_back(std::make_shared<Texto>("·", false, .08, .08)), i++;
      else if (k == ',' || k == ';' || k == ':') f->h.push_back(std::make_shared<Texto>(QString(k), false, 0, k == ';' ? .9 : .3)), i++;
      else if (k == '/') f->h.push_back(std::make_shared<Texto>("/", false, .1, .1)), i++;
      else f->h.push_back(termino(hasta));
    }
    return f;
  }
};
struct Linea {
  std::vector<P> h;
  double w = 0, a = 0, d = 0;
};
std::vector<Linea> lineas(const QString& t, double ancho, double c) {
  // Un paso contado con palabras no es una fórmula: va en letra recta y se corta entre palabras
  static const QRegularExpression SIGNO("[=<>≤≥≈≠∝→∫√·^×_|]"), LARGA("\\p{L}{4,}", QRegularExpression::UseUnicodePropertiesOption);
  const bool prosa = !t.contains(SIGNO) && t.count(LARGA) >= 3;
  Lector l{t};
  P q = prosa ? nullptr : l.expresion(QChar(0));
  std::vector<P> h;
  if (prosa)
    for (auto& x : t.split(' ', Qt::SkipEmptyParts)) h.push_back(std::make_shared<Texto>(x + " ", false));
  else if (l.mal) h.push_back(std::make_shared<Texto>(t, false));
  else h = static_cast<Fila*>(q.get())->h;
  std::vector<Linea> L(1);
  for (size_t i = 0; i < h.size(); i++) {
    h[i]->mide(c);
    auto corta = [&](size_t j) {  // se puede cortar antes de un signo o después de punto y coma
      auto* x = dynamic_cast<Texto*>(h[j].get());
      auto* y = j ? dynamic_cast<Texto*>(h[j - 1].get()) : nullptr;
      return (x && !x->t.isEmpty() && QStringLiteral("=+−×≤≥≈").contains(x->t) && x->izq > 0) || (y && (y->t == ";" || y->t == ","));
    };
    double w = h[i]->w;
    if (!prosa && corta(i))
      for (size_t j = i + 1; j < h.size() && !corta(j); j++) h[j]->mide(c), w += h[j]->w;
    if ((prosa || corta(i)) && !L.back().h.empty() && L.back().w + w > ancho) L.push_back({});
    Linea& k = L.back();
    k.h.push_back(h[i]), k.w += h[i]->w, k.a = std::max(k.a, h[i]->a), k.d = std::max(k.d, h[i]->d);
  }
  return L;
}
}  // namespace

QSizeF pinta_formula(QPainter* p, const QString& t, QPointF en, double ancho, double c, const QColor& tinta) {
  double y = en.y(), w = 0;
  if (p) {
    p->save();
    p->setPen(tinta);
    p->setRenderHint(QPainter::Antialiasing);
  }
  auto L = lineas(t, ancho, c);
  for (size_t i = 0; i < L.size(); i++) {
    y += L[i].a;
    double x = en.x() + (i ? 1.2 * c : 0);
    if (p)
      for (auto& q : L[i].h) q->pinta(*p, x, y), x += q->w;
    w = std::max(w, L[i].w + (i ? 1.2 * c : 0));
    y += L[i].d + (i + 1 < L.size() ? .4 * c : 0);
  }
  if (p) p->restore();
  return {w, y - en.y()};
}
Formula::Formula(const QString& t, double c, QWidget* p) : QWidget(p), t_(t), c_(c) {
  QSizePolicy s(QSizePolicy::Expanding, QSizePolicy::Preferred);
  s.setHeightForWidth(true);
  setSizePolicy(s);
  setAccessibleName(t);
  setToolTip(t);
}
QSize Formula::sizeHint() const { return QSize(260, heightForWidth(260)); }
int Formula::heightForWidth(int w) const { return (int)std::ceil(pinta_formula(nullptr, t_, {}, w - 4, c_, {}).height()) + 6; }
void Formula::paintEvent(QPaintEvent*) {
  QPainter p(this);
  pinta_formula(&p, t_, {2, 3}, width() - 4, c_, colores().tinta);
}
QImage imagen_formula(const QString& t, double c, double e, const QColor& k, double ancho) {
  QSizeF s = pinta_formula(nullptr, t, {}, ancho, c, k);
  QImage im((s * e + QSizeF(4, 6) * e).toSize(), QImage::Format_ARGB32_Premultiplied);
  im.fill(Qt::transparent);
  QPainter p(&im);
  p.scale(e, e);
  pinta_formula(&p, t, {2, 3}, ancho, c, k);
  p.end();
  im.setDevicePixelRatio(e);
  return im;
}
}  // namespace ys
