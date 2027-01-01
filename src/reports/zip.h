// YakuSheds · Archivo zip con compresión. Lo usan Word, Excel y el paquete del estudio.
#pragma once
#include <QByteArray>
#include <QDateTime>
#include <QFile>
#include <QString>
#include <QVector>
#include <array>
#include "../core/tipos.h"
namespace ys {
class Zip {
  quint16 d_ = 0x5c21, h_ = 0;
 public:
  void hoy() {  // con la fecha de hoy; si no, una fija, para que el mismo contenido dé siempre el mismo archivo
    const QDateTime t = QDateTime::currentDateTime();
    d_ = (quint16)((t.date().year() - 1980) << 9 | t.date().month() << 5 | t.date().day());
    h_ = (quint16)(t.time().hour() << 11 | t.time().minute() << 5 | t.time().second() / 2);
  }
  void pon(const QString& nombre, const QByteArray& x, bool comprime = true) {
    E e;
    e.n = nombre.toUtf8();
    e.crc = crc(x);
    e.t = x.size();
    QByteArray c;
    if (comprime && x.size() > 200) c = qCompress(x, 6).mid(6).chopped(4);  // se quita la cabecera de Qt y la de zlib
    e.met = !c.isEmpty() && c.size() < x.size() ? 8 : 0;
    const QByteArray& q = e.met ? c : x;
    e.c = q.size();
    e.o = b_.size();
    n32(b_, 0x04034b50), n16(b_, 20), n16(b_, 0x0800), n16(b_, e.met), n16(b_, h_), n16(b_, d_);
    n32(b_, e.crc), n32(b_, e.c), n32(b_, e.t), n16(b_, e.n.size()), n16(b_, 0);
    b_ += e.n + q;
    v_.push_back(e);
  }
  void guarda(const QString& ruta) {
    const quint32 ini = b_.size();
    for (auto& e : v_) {
      n32(b_, 0x02014b50), n16(b_, 20), n16(b_, 20), n16(b_, 0x0800), n16(b_, e.met), n16(b_, h_), n16(b_, d_);
      n32(b_, e.crc), n32(b_, e.c), n32(b_, e.t), n16(b_, e.n.size()), n16(b_, 0), n16(b_, 0), n16(b_, 0), n16(b_, 0), n32(b_, 0), n32(b_, e.o);
      b_ += e.n;
    }
    const quint32 fin = b_.size();
    n32(b_, 0x06054b50), n16(b_, 0), n16(b_, 0), n16(b_, v_.size()), n16(b_, v_.size()), n32(b_, fin - ini), n32(b_, ini), n16(b_, 0);
    QFile f(ruta);
    if (!f.open(QIODevice::WriteOnly) || f.write(b_) != b_.size()) throw Error("archivo", "No se pudo escribir el archivo. ¿Está abierto en otro programa?");
  }

 private:
  struct E {
    QByteArray n;
    quint32 crc, c, t, o;
    int met;
  };
  QVector<E> v_;
  QByteArray b_;
  static void n16(QByteArray& b, quint32 v) { b.append((char)(v & 255)).append((char)(v >> 8 & 255)); }
  static void n32(QByteArray& b, quint32 v) { n16(b, v & 65535), n16(b, v >> 16); }
  static quint32 crc(const QByteArray& x) {
    static const auto T = [] {
      std::array<quint32, 256> t{};
      for (quint32 i = 0; i < 256; i++) {
        quint32 c = i;
        for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        t[i] = c;
      }
      return t;
    }();
    quint32 c = ~0u;
    for (char ch : x) c = T[(c ^ (quint8)ch) & 255] ^ (c >> 8);
    return ~c;
  }
};
}  // namespace ys
