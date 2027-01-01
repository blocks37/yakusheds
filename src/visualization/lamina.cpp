#include "lamina.h"
#include <QPainter>
#include <QPainterPath>
#include <cmath>
#include "grafica.h"
#include "tema.h"
namespace ys {
void dibuja_lamina(QPainter& p, const QRectF& R, const Lamina& l, const Mapa& mapa, std::shared_ptr<const Tematico> tema,
                   double dpi) {
  const double mm = R.width() / l.papel.width();
  const QColor ti("#15211f"), t2("#4d5c5a"), li("#8b9a98");
  Escena e = mapa.escena();
  e.tema = tema;
  e.oscuro = false;
  e.frente = -1;
  if (!e.relieve || !e.activa) return;
  const Malla& m = *e.relieve->m;
  const Cuenca& c = *e.activa;
  p.save();
  p.setRenderHint(QPainter::Antialiasing);
  p.fillRect(R, Qt::white);
  auto letra = [&](double alto_mm, bool negrita = false) {
    QFont f = mapa.font();
    f.setPixelSize(std::max(1, (int)std::lround(alto_mm * mm)));
    f.setWeight(negrita ? QFont::DemiBold : QFont::Normal);
    p.setFont(f);
    return QFontMetricsF(f);
  };
  const bool ancho = l.papel.width() > l.papel.height();
  const double esc = std::sqrt(l.papel.width() * l.papel.height() / (420.0 * 297.0)), g = 8 * mm, sep = 2.5 * mm;
  const QColor TE("#0a7486");
  // Marco de la hoja
  p.setBrush(Qt::NoBrush);
  p.setPen(QPen(TE, .7 * mm));
  const QRectF F(R.left() + g, R.top() + g, R.width() - 2 * g, R.height() - 2 * g);
  p.drawRect(F);
  const double lado = ancho ? std::max(74.0, 102 * esc) * mm : 0, pie = ancho ? 0 : std::max(92.0, 128 * esc) * mm;
  const double co = 6 * mm;  // para las coordenadas del marco
  QRectF M(F.left() + co, F.top() + co, F.width() - 2 * co - (ancho ? lado : 0), F.height() - 2 * co - (ancho ? 0 : pie));
  QFontMetricsF f = letra(3);
  // Mapa, con una escala redonda
  QSize px(std::max(1, (int)M.width()), std::max(1, (int)M.height()));
  Encuadre v = mapa.encuadre_de("activa", px, .05);
  double den = m.celda / v.k * mm * 1000 / 1, orden = std::pow(10, std::floor(std::log10(den)));
  for (double q : {1., 1.25, 1.5, 2., 2.5, 3., 4., 5., 6., 7.5, 10.})
    if (q * orden >= den * .999) {
      den = q * orden;
      break;
    }
  double k = m.celda * mm * 1000 / den;
  v.o = {v.o.x() + px.width() / 2.0 / v.k - px.width() / 2.0 / k, v.o.y() + px.height() / 2.0 / v.k - px.height() / 2.0 / k};
  v.k = k;
  e.curvas = mapa.ve("curvas") ? mapa.curvas(v) : 0;
  p.drawImage(M, pinta_fondo(e, v));
  p.save();
  p.setClipRect(M);
  p.translate(M.topLeft());
  letra(2.9 * std::max(.85, esc));
  mapa.dibuja_capas(p, v, mm * .32, tema.get());
  p.restore();
  // Rejilla de coordenadas
  double mpx = m.celda / k, paso = std::pow(10, std::floor(std::log10(M.width() * mpx / 5)));
  while (M.width() * mpx / paso > 8) paso *= paso / std::pow(10, std::floor(std::log10(paso) + 1e-9)) < 1.5 ? 2 : paso / std::pow(10, std::floor(std::log10(paso) + 1e-9)) < 3 ? 2.5 : 2;
  double X0 = m.x0 + v.o.x() * m.celda, Y0 = m.y0 - v.o.y() * m.celda;
  f = letra(2.5 * std::max(.9, esc));
  auto num = [](double q) { return QString::number((qint64)std::llround(q)); };
  for (double x = std::ceil(X0 / paso) * paso; x < X0 + M.width() * mpx; x += paso) {
    double a = M.left() + (x - X0) / mpx;
    if (l.rejilla) {
      p.setPen(QPen(QColor(20, 33, 31, 50), .15 * mm));
      p.drawLine(QPointF(a, M.top()), QPointF(a, M.bottom()));
    }
    p.setPen(QPen(ti, .25 * mm));
    p.drawLine(QPointF(a, M.top() - 1.2 * mm), QPointF(a, M.top()));
    p.drawLine(QPointF(a, M.bottom() + 1.2 * mm), QPointF(a, M.bottom()));
    for (bool arr : {true, false})
      p.drawText(QRectF(a - 20 * mm, arr ? M.top() - 1.5 * mm - f.height() : M.bottom() + 1.4 * mm, 40 * mm, f.height()), Qt::AlignCenter, num(x));
  }
  for (double q = std::ceil((Y0 - M.height() * mpx) / paso) * paso; q < Y0; q += paso) {
    double b = M.top() + (Y0 - q) / mpx;
    if (l.rejilla) {
      p.setPen(QPen(QColor(20, 33, 31, 50), .15 * mm));
      p.drawLine(QPointF(M.left(), b), QPointF(M.right(), b));
    }
    p.setPen(QPen(ti, .25 * mm));
    for (bool izq : {true, false}) {
      p.drawLine(QPointF(izq ? M.left() - 1.2 * mm : M.right(), b), QPointF(izq ? M.left() : M.right() + 1.2 * mm, b));
      p.save();
      p.translate(izq ? M.left() - 1.5 * mm - f.height() / 2 : M.right() + 1.6 * mm + f.height() / 2, b);
      p.rotate(-90);
      p.drawText(QRectF(-20 * mm, -f.height() / 2, 40 * mm, f.height()), Qt::AlignCenter, num(q));
      p.restore();
    }
  }
  p.setBrush(Qt::NoBrush);
  p.setPen(QPen(ti, .4 * mm));
  p.drawRect(M);
  if (!mapa.credito().isEmpty() && e.zoom >= 0) {
    f = letra(2);
    QRectF b(M.right() - f.horizontalAdvance(mapa.credito()) - 2.5 * mm, M.bottom() - f.height() - .8 * mm, f.horizontalAdvance(mapa.credito()) + 2 * mm, f.height());
    p.fillRect(b, QColor(255, 255, 255, 210));
    p.setPen(t2);
    p.drawText(b, Qt::AlignCenter, mapa.credito());
  }
  // ---------- Columna de datos: a la derecha, o abajo si la hoja va de pie
  const QRectF P = ancho ? QRectF(F.right() - lado, F.top(), lado, F.height()) : QRectF(F.left(), F.bottom() - pie, F.width(), pie);
  const double h1 = 2.95 * std::max(.82, esc), pad = 2.6 * mm;
  p.setPen(QPen(TE, .35 * mm));
  ancho ? p.drawLine(P.topLeft(), P.bottomLeft()) : p.drawLine(P.topLeft(), P.topRight());
  // Una casilla con su cinta de título; devuelve el sitio que queda para el contenido
  auto casilla = [&](const QRectF& b, const QString& t) {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(TE, .3 * mm));
    p.drawRect(b);
    if (t.isEmpty()) return b.adjusted(pad, pad * .7, -pad, -pad * .7);
    const QFontMetricsF q = letra(h1 * .95, true);
    const double al = q.height() * 1.2;
    p.fillRect(QRectF(b.left(), b.top(), b.width(), al), QColor("#dcecee"));
    p.drawLine(QPointF(b.left(), b.top() + al), QPointF(b.right(), b.top() + al));
    p.setPen(TE);
    p.drawText(QRectF(b.left(), b.top(), b.width(), al), Qt::AlignCenter, t);
    return b.adjusted(pad, al + pad * .6, -pad, -pad * .6);
  };
  auto fila = [&](const QString& a, const QString& b, double x, double w, double& yy) {
    QFontMetricsF q = letra(h1 * .9);
    p.setPen(t2);
    p.drawText(QPointF(x, yy + q.ascent()), q.elidedText(a, Qt::ElideRight, w * .64));
    p.setPen(ti);
    q = letra(h1 * .9, true);
    const double wb = w * .46;
    p.drawText(QRectF(x + w - wb, yy, wb, q.height()), Qt::AlignRight, q.elidedText(b, Qt::ElideRight, wb));
    yy += q.height() * 1.13;
  };
  auto inserto = [&](const Inserto& in, const QRectF& b) {
    const QFontMetricsF q = letra(h1 * .78, true);
    p.setPen(TE);
    p.drawText(QRectF(b.left(), b.top(), b.width(), q.height()), Qt::AlignCenter, q.elidedText(in.titulo, Qt::ElideRight, b.width()));
    const QRectF z(b.left(), b.top() + q.height() * 1.1, b.width(), b.height() - q.height() * 1.1);
    p.fillRect(z, QColor("#d9ebf5"));
    const double cy = in.caja.center().y(), kx = std::cos(cy * 3.14159265 / 180);
    const double e1 = std::min(z.width() / (in.caja.width() * kx), z.height() / in.caja.height());
    auto pt = [&](const QPointF& a) { return QPointF(z.center().x() + (a.x() - in.caja.center().x()) * kx * e1, z.center().y() - (a.y() - cy) * e1); };
    p.save();
    p.setClipRect(z);
    auto pinta = [&](const QVector<QPolygonF>& A, const QPen& pe, const QBrush& br) {
      QPainterPath c0;
      c0.setFillRule(Qt::OddEvenFill);
      for (auto& an : A) {
        QPolygonF o;
        QPointF u(1e9, 1e9);
        for (auto& w : an) {
          const QPointF v1 = pt(w);
          if (std::hypot(v1.x() - u.x(), v1.y() - u.y()) < .12 * mm) continue;
          o << (u = v1);
        }
        if (o.size() > 2) c0.addPolygon(o), c0.closeSubpath();
      }
      p.setPen(pe);
      p.setBrush(br);
      p.drawPath(c0);
    };
    for (int cl : {2, 0, 1})
      for (auto& zo : in.zonas)
        if (zo.clase == cl)
          pinta(zo.anillos, QPen(cl == 1 ? TE : QColor("#9fb0ae"), (cl == 1 ? .3 : .12) * mm), cl == 2 ? QColor("#e9ebea") : cl == 1 ? QColor("#f6d98f") : QColor("#fbf9f3"));
    if (!l.contorno.isEmpty()) {
      QRectF cb;
      for (auto& an : l.contorno) cb |= QPolygonF(an).boundingRect();
      const QPointF a1 = pt(cb.topLeft()), a2 = pt(cb.bottomRight());
      if (std::max(std::fabs(a2.x() - a1.x()), std::fabs(a2.y() - a1.y())) < 1.6 * mm) {  // tan pequeña que solo cabe un punto
        p.setPen(QPen(Qt::white, .2 * mm));
        p.setBrush(QColor("#c0392b"));
        p.drawEllipse((a1 + a2) / 2, 1 * mm, 1 * mm);
      } else
        pinta(l.contorno, QPen(QColor("#a82c1f"), .28 * mm), QColor(192, 57, 43, 120));
    }
    if (in.nombres) {
      const QFontMetricsF n = letra(h1 * .58);
      QVector<QRectF> ya;
      for (int cl : {1, 2, 0})
        for (auto& zo : in.zonas) {
          if (zo.clase != cl || zo.anillos.isEmpty()) continue;
          const QPolygonF* ma = &zo.anillos[0];
          for (auto& an : zo.anillos)
            if (an.size() > ma->size()) ma = &an;
          const QRectF bb = ma->boundingRect() & in.caja;
          if (bb.isEmpty()) continue;
          const QPointF o = pt(bb.center());
          const double w = n.horizontalAdvance(zo.nombre);
          QRectF t(o.x() - w / 2, o.y() - n.height() / 2, w, n.height());
          if (w > bb.width() * kx * e1 * 1.25 || !z.adjusted(mm, 0, -mm, 0).contains(t)) continue;
          bool ch = false;
          for (auto& y1 : ya) ch |= y1.intersects(t);
          if (ch) continue;
          ya << t;
          QPainterPath h0;
          h0.addText(QPointF(t.left(), t.top() + n.ascent()), p.font(), zo.nombre);
          p.setPen(QPen(QColor(255, 255, 255, 210), .5 * mm));
          p.drawPath(h0);
          p.fillPath(h0, cl == 2 ? QColor("#8b9a98") : ti);
        }
    }
    p.restore();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(li, .2 * mm));
    p.drawRect(z);
  };
  auto ubicacion = [&](const QRectF& b0) {
    const QRectF b = casilla(b0, l.lugar.isEmpty() ? QString("Ubicación") : "Ubicación: " + l.lugar);
    const int n = l.insertos.size();
    if (n == 3 && b.height() > .78 * b.width()) {  // los dos primeros arriba y el más detallado abajo, a todo el ancho
      const double e1 = sep * .6, a1 = (b.height() - e1) * .53, w = (b.width() - e1) / 2;
      for (int i = 0; i < 2; i++) inserto(l.insertos[i], QRectF(b.left() + i * (w + e1), b.top(), w, a1));
      inserto(l.insertos[2], QRectF(b.left(), b.top() + a1 + e1, b.width(), b.height() - a1 - e1));
      return;
    }
    for (int i = 0; i < n; i++) inserto(l.insertos[i], QRectF(b.left() + i * (b.width() + sep * .6) / n, b.top(), (b.width() - (n - 1) * sep * .6) / n, b.height()));
  };
  Tematico alt;
  if (!tema) {
    alt.nombre = "Altitud";
    alt.unidad = "m";
    alt.rampa = Rampa::Altitud;
    alt.v0 = c.zmin;
    alt.v1 = c.zmax;
  }
  const Tematico& le = tema ? *tema : alt;
  auto leyenda = [&](const QRectF& b0) {
    const QRectF b = casilla(b0, "Leyenda");
    QFontMetricsF q = letra(h1 * .9);
    double yy = b.top();
    const double w = b.width() / 2;
    int k = 0;
    auto item = [&](const QString& t, auto dib) {
      const double x = b.left() + (k % 2) * w;
      letra(h1 * .9);
      dib(QRectF(x, yy, q.height() * 1.6, q.height()));
      p.setPen(ti);
      p.setBrush(Qt::NoBrush);
      p.drawText(QPointF(x + q.height() * 2, yy + q.ascent()), q.elidedText(t, Qt::ElideRight, w - q.height() * 2.1));
      if (k++ % 2) yy += q.height() * 1.2;
    };
    item("Límite de la cuenca", [&](QRectF r1) {
      p.setPen(QPen(QColor("#10211f"), .6 * mm));
      p.setBrush(Qt::NoBrush);
      p.drawRect(r1.adjusted(0, r1.height() * .18, 0, -r1.height() * .18));
    });
    auto linea = [&](const QColor& cc, double gr) {
      return [&p, cc, gr](QRectF r1) {
        p.setPen(QPen(cc, gr));
        p.drawLine(QPointF(r1.left(), r1.center().y()), QPointF(r1.right(), r1.center().y()));
      };
    };
    item("Cauce principal", linea(QColor("#0088cc"), .9 * mm));
    item("Red de drenaje", linea(QColor("#1f66b0"), .4 * mm));
    item("Punto de salida", [&](QRectF r1) {
      p.setPen(Qt::NoPen);
      p.setBrush(QColor("#c0392b"));
      p.drawEllipse(r1.center(), 1.1 * mm, 1.1 * mm);
    });
    if (e.curvas > 0) item("Curvas cada " + QString::number(e.curvas) + " m", linea(QColor("#8a6a3c"), .2 * mm));
    if (k % 2) yy += q.height() * 1.2;
    yy += 1 * mm;
    letra(h1 * .9);
    const double al = b.bottom() - yy;
    const QSizeF s = tam_leyenda(le, QFontMetricsF(p.font()), true);
    p.save();
    const double ce = std::min(1.0, al / s.height());  // muchas clases: se encoge hasta que quepa
    p.translate(b.left(), yy);
    p.scale(ce, ce);
    dibuja_leyenda(p, QRectF(0, 0, std::max(s.width(), b.width() / ce * .96), s.height()), le, ti, true);
    p.restore();
  };
  auto medidas = [&](const QRectF& b0) {
    const QRectF b = casilla(b0, l.cuenca.isEmpty() ? QString("Medidas de la cuenca") : l.cuenca);
    const int n = l.datos.size(), m1 = (n + 1) / 2;
    for (int k = 0; k < 2; k++) {
      double yy = b.top();
      const double w = (b.width() - 2 * sep) / 2, x = b.left() + k * (w + 2 * sep);
      for (int i = k * m1; i < std::min(n, (k + 1) * m1); i++) fila(l.datos[i].first, l.datos[i].second, x, w, yy);
    }
  };
  QString dens = QString::number((qint64)std::llround(den));
  for (int i = dens.size() - 3; i > 0; i -= 3) dens.insert(i, ' ');
  auto escala = [&](const QRectF& b0) {
    const QRectF b = casilla(b0, "");
    dibuja_norte(p, {b.right() - 6 * mm, b.center().y()}, std::min(5.5 * mm, b.height() * .42), ti);
    QFontMetricsF q = letra(h1 * 1.25, true);
    p.setPen(ti);
    p.drawText(QPointF(b.left(), b.top() + q.ascent()), "Escala 1:" + dens);
    double yy = b.top() + q.height() * 1.1;
    letra(h1 * .82);
    dibuja_escala(p, {b.left(), yy + 5.6 * mm}, mpx, std::min(b.width() * .66, 66 * mm), ti);
    q = letra(h1 * .82);
    p.setPen(t2);
    p.drawText(QRectF(b.left(), b.bottom() - q.height(), b.width() - 14 * mm, q.height()), Qt::AlignLeft | Qt::AlignBottom, q.elidedText(QString::fromStdString(m.crs), Qt::ElideRight, b.width() - 14 * mm));
  };
  auto cajetin = [&](const QRectF& b) {
    const Cajetin& k = l.c;
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(TE, .3 * mm));
    p.drawRect(b);
    const double H = b.height();
    // Empresa y logo
    const QRectF a1(b.left(), b.top(), b.width(), H * .24);
    double x = a1.left() + pad;
    if (!k.logo.isNull()) {
      const QSizeF s = QSizeF(k.logo.size()).scaled(a1.width() * .34, a1.height() - pad * 1.2, Qt::KeepAspectRatio);
      p.drawImage(QRectF(QPointF(x, a1.center().y() - s.height() / 2), s), k.logo);
      x += s.width() + pad;
    }
    QFontMetricsF q = letra(h1 * 1.2, true);
    p.setPen(k.empresa.isEmpty() ? li : ti);
    p.drawText(QRectF(x, a1.top(), a1.right() - x - pad, a1.height()), Qt::AlignVCenter | Qt::TextWordWrap, k.empresa.isEmpty() ? "Empresa o institución" : k.empresa);
    // Título de la lámina
    const QRectF a2(b.left(), a1.bottom(), b.width(), H * .25);
    p.fillRect(a2, TE);
    q = letra(h1 * 1.45, true);
    p.setPen(Qt::white);
    p.drawText(QRectF(a2.left() + pad, a2.top() + a2.height() * .1, a2.width() - 2 * pad, q.height()), Qt::AlignLeft, q.elidedText(l.titulo, Qt::ElideRight, a2.width() - 2 * pad));
    const double y2 = a2.top() + a2.height() * .1 + q.height();
    q = letra(h1 * .95);
    p.setPen(QColor("#cfe7e8"));
    p.drawText(QRectF(a2.left() + pad, y2, a2.width() - 2 * pad, a2.bottom() - y2), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, k.proyecto + (k.cliente.isEmpty() ? "" : ". " + k.cliente));
    // Casillas: quién, cuándo, a qué escala
    const double y3 = a2.bottom(), hc = (b.bottom() - y3) / 3, w = b.width();
    auto celda = [&](double fx, double fw, int fl, const QString& t, const QString& v, bool grande = false) {
      const QRectF r1(b.left() + fx * w, y3 + fl * hc, fw * w, hc);
      p.setBrush(Qt::NoBrush);
      p.setPen(QPen(TE, .2 * mm));
      p.drawRect(r1);
      QFontMetricsF n = letra(h1 * .66);
      p.setPen(t2);
      p.drawText(QPointF(r1.left() + 1.2 * mm, r1.top() + n.ascent() + .5 * mm), t);
      const double yb = r1.top() + n.height() + .2 * mm;
      n = letra(h1 * (grande ? 1.5 : .95), true);
      p.setPen(ti);
      p.drawText(QRectF(r1.left() + 1.2 * mm, yb, r1.width() - 2.4 * mm, r1.bottom() - yb), (grande ? Qt::AlignCenter : Qt::AlignLeft | Qt::AlignVCenter), n.elidedText(v, Qt::ElideRight, r1.width() - 2.4 * mm));
    };
    celda(0, .5, 0, "Responsable", k.responsable + (k.cip.isEmpty() ? "" : ", CIP " + k.cip));
    celda(.5, .28, 0, "Revisó", k.reviso);
    celda(.78, .22, 0, "Fecha", k.fecha);
    celda(0, .5, 1, "Elaboró", k.elaboro);
    celda(.5, .28, 1, "Escala", "1:" + dens);
    celda(.78, .22, 1, "Papel", QString("%1 × %2 mm").arg(l.papel.width()).arg(l.papel.height()));
    celda(0, .78, 2, "Fuentes", k.fuente);
    celda(.78, .22, 2, "Lámina", l.numero.isEmpty() ? "–" : l.numero, true);
  };
  const double hf = letra(h1 * .9).height();
  const double alto_le = [&] {
    letra(h1 * .9);
    return hf * (1.2 * 1.05 + 2 * 1.2 + (e.curvas > 0 ? 1.2 : 0)) + 3.5 * mm + pad + tam_leyenda(le, QFontMetricsF(p.font()), true).height();
  }();
  const double alto_me = hf * (1.3 + 1.13 * ((l.datos.size() + 1) / 2)) + pad * 1.6, alto_es = 19 * mm * std::max(.85, esc), alto_ca = 62 * mm * std::max(.8, esc);
  if (ancho) {
    double y = P.top();
    const double libre = P.height() - alto_me - alto_es - alto_ca;
    const double al = std::min(alto_le, libre * .55), au = l.insertos.isEmpty() ? 0 : libre - al;
    if (au > 0) ubicacion(QRectF(P.left(), y, P.width(), au)), y += au;
    leyenda(QRectF(P.left(), y, P.width(), au > 0 ? al : libre));
    y += au > 0 ? al : libre;
    medidas(QRectF(P.left(), y, P.width(), alto_me));
    y += alto_me;
    escala(QRectF(P.left(), y, P.width(), alto_es));
    y += alto_es;
    cajetin(QRectF(P.left(), y, P.width(), P.bottom() - y));
  } else {
    const double w = P.width() / 2, h2 = P.height() * .5;
    ubicacion(QRectF(P.left(), P.top(), w, h2));
    leyenda(QRectF(P.left() + w, P.top(), w, h2));
    medidas(QRectF(P.left(), P.top() + h2, w, P.height() - h2 - alto_es));
    escala(QRectF(P.left(), P.bottom() - alto_es, w, alto_es));
    cajetin(QRectF(P.left() + w, P.top() + h2, w, P.height() - h2));
  }
  const QFontMetricsF qh = letra(1.9);  // al pie, fuera del marco
  p.setPen(li);
  p.drawText(QPointF(F.left(), F.bottom() + qh.ascent() + 1 * mm), "YakuSheds " + QString(VERSION));
  (void)dpi;
  p.restore();
}
}  // namespace ys
