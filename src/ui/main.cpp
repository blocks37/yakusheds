// YakuSheds · Programa con ventana.
// Autor: Juan Pablo Sebastián Chavarría Castillo
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QBuffer>
#include <QComboBox>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QFontDatabase>
#include <QLibraryInfo>
#include <QScreen>
#include <QSettings>
#include <QStyleFactory>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QTranslator>
#include <cstdio>
#include "../visualization/tema.h"
#include "../projects/series.h"
#include "../visualization/vista3d.h"
#include "formulario.h"
#include "hojas.h"
#include "ventana.h"
#include "vista_resultado.h"
using namespace ys;

// Botones estándar de Qt en español, sin depender de los archivos de traducción.
class Espanol : public QTranslator {
 public:
  using QTranslator::QTranslator;
  bool isEmpty() const override { return false; }
  QString translate(const char*, const char* t, const char*, int) const override {
    static const QHash<QByteArray, QString> T{{"OK", "Aceptar"},
                                              {"Save", "Guardar"},
                                              {"Cancel", "Cancelar"},
                                              {"&Cancel", "&Cancelar"},
                                              {"Close", "Cerrar"},
                                              {"Discard", "No guardar"},
                                              {"Don't Save", "No guardar"},
                                              {"&Yes", "&Sí"},
                                              {"&No", "&No"},
                                              {"Open", "Abrir"},
                                              {"Reset", "Restablecer"},
                                              {"Apply", "Aplicar"},
                                              {"Help", "Ayuda"},
                                              {"&Undo", "&Deshacer"},
                                              {"&Redo", "&Rehacer"},
                                              {"Cu&t", "Cor&tar"},
                                              {"&Copy", "&Copiar"},
                                              {"&Paste", "&Pegar"},
                                              {"Delete", "Borrar"},
                                              {"Select All", "Seleccionar todo"},
                                              {"Copy &Link Location", "Copiar en&lace"}};
    return T.value(t);
  }
};

// Un fallo no previsto no cierra la ventana: se avisa y el trabajo sigue abierto para guardarlo
struct Aplicacion : QApplication {
  using QApplication::QApplication;
  bool notify(QObject* o, QEvent* e) override {
    try {
      // La lista que se abre es tan ancha como su opción más larga, aunque el campo sea angosto
      if (e->type() == QEvent::MouseButtonPress || e->type() == QEvent::KeyPress)
        if (auto* c = qobject_cast<QComboBox*>(o)) c->view()->setMinimumWidth(c->view()->sizeHintForColumn(0) + 12);
      // La rueda desplaza el panel: no cambia un dato al pasar encima de él
      if (e->type() == QEvent::Wheel)
        for (QObject* q = o; q && !(q->isWidgetType() && static_cast<QWidget*>(q)->isWindow()); q = q->parent())
          if (qobject_cast<QComboBox*>(q) || qobject_cast<QAbstractSpinBox*>(q)) {
            o = q->parent();
            break;
          }
      return QApplication::notify(o, e);
    } catch (const std::exception& x) {
      std::fprintf(stderr, "FALLO no previsto: %s\n", x.what());
      const QString t = QString::fromUtf8(x.what());
      fallos++;
      if (!prueba && !avisando) QTimer::singleShot(0, this, [this, t] {
          avisando = true;
          QMessageBox::warning(activeWindow(), "Algo falló", "El programa encontró un fallo que no esperaba. Su trabajo sigue abierto: guárdelo con otro nombre y vuelva a abrir el programa.\n\nDetalle para informarlo: " + t);
          avisando = false;
        });
      return true;
    }
  }
  bool prueba = false, avisando = false;
  int fallos = 0;
};
// Recorrido de comprobación: abre el ejemplo, delimita, calcula, guarda, vuelve a abrir y hace el informe.
// Deja capturas en la carpeta y termina con 0 si todo salió bien.
static void recorrido(Ventana* v, const QString& c, const QStringList& g) {
  QDir().mkpath(c);
  auto n = std::make_shared<int>(0);
  auto foto = [v, c, n](const QString& t) {
    ++*n;
    for (int i = 0; i < 4; i++) QCoreApplication::processEvents();
    v->grab().save(c + "/" + t + ".png");
  };
  auto pasos = std::make_shared<std::vector<std::function<void()>>>();
  auto ocupado = std::make_shared<bool>(false);  // dibujando varias hojas, o ya falló
  // Lo que pasó queda escrito junto a las capturas: en Windows una ventana no tiene dónde imprimir
  auto reloj = std::make_shared<QElapsedTimer>();
  reloj->start();
  auto acta = [v, c, reloj](const QString& t) {
    QFile f(c + "/resultado.txt");
    if (!f.open(QIODevice::WriteOnly)) return;
    const QScreen* s = v->screen();
    f.write(QString("YakuSheds %1\r\n%2\r\n%3, %4 hilos\r\nQt %5\r\nPantalla de %6 x %7, escala %8\r\nTardó %9 s\r\n\r\n%10\r\n")
                .arg(VERSION, QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture())
                .arg(QThread::idealThreadCount())
                .arg(qVersion())
                .arg(s->size().width())
                .arg(s->size().height())
                .arg(s->devicePixelRatio())
                .arg(reloj->elapsed() / 1000)
                .arg(t)
                .toUtf8());
  };
  auto fallo = [ocupado, acta](const QString& t) {
    std::fprintf(stderr, "FALLO: %s\n", t.toUtf8().constData());
    acta("FALLO: " + t);
    *ocupado = true;
    QCoreApplication::exit(1);
  };
  auto valor = [v](const std::string& m, const std::string& id) {
    for (auto& r : v->proyecto().j["resultados"])
      if (r["resultado"]["metodo"] == m)
        for (auto& x : r["resultado"]["valores"])
          if (x["id"] == id) return x["v"].get<double>();
    return NaN;
  };
  // Cada método del registro, con su ejemplo: que la página, el paso a paso y las fuentes se armen y se dibujen
  auto todos = [c]() -> QString {
    QDir().mkpath(c + "/metodos");
    for (auto& m : Registro::uno().todos()) {
      try {
        const json r = Registro::uno().ejecuta(m.ficha.id, Registro::uno().ejemplo(m.ficha.id)), f = Registro::uno().ficha(m.ficha.id);
        QWidget w;
        auto* h = new QHBoxLayout(&w);
        auto* a = new VistaResultado;
        auto* b = new PanelPasos;
        auto* d = new Formulario(f);
        h->addWidget(a, 3), h->addWidget(b, 1), h->addWidget(d, 1);
        w.resize(1500, 900);
        a->vacia(f);
        w.grab();
        d->pon(Registro::uno().ejemplo(m.ficha.id));
        a->pon(r, f);
        b->pon(a->hojas()->apuntes());
        if (w.grab().isNull()) return QString::fromStdString(m.ficha.id);
        w.grab().save(c + "/metodos/" + QString::fromStdString(m.ficha.id) + ".png");
        a->hojas()->modo(Hojas::Dos);
        w.grab();
        a->hojas()->hoja_tablas();
        w.grab();
        PanelFuentes u;
        u.pon({QString::fromStdString(m.ficha.id)});
        u.resize(330, 800);
        u.grab();
      } catch (const Error& e) {
        return QString::fromStdString(m.ficha.id) + ": " + e.what();
      }
    }
    return {};
  };
  auto area = std::make_shared<double>(0);
  const QString terreno = g.value(0), csv = carpeta_datos() + "/lurin-series.csv";
  const double X = g.size() > 2 ? g[1].toDouble() : 322905, Y = g.size() > 2 ? g[2].toDouble() : 8669475;
  *pasos = {
      [=] {
        foto("01-inicio");
        v->abre_terreno(terreno.isEmpty() ? carpeta_datos() + "/lurin.tif" : terreno, [v, X, Y] { v->delimita_en(X, Y); });
      },
      [=] {
        foto("02-cuenca");
        if (v->proyecto().j["cuenca"].is_null()) return fallo("no se delimitó la cuenca");
        if (!v->proyecto().j["cuenca"].contains("morfologia")) return fallo("no salió la morfología");
        v->vista_mapa(1);
      },
      [=] {
        foto("03-morfologia");
        v->vista_mapa(2);
      },
      [=] {
        foto("04-en-3d");
        v->tres_d()->vista(.9, .5);
      },
      [=] {
        foto("05-en-3d");
        v->espacio(Ventana::HCuenca);
        v->vista_mapa(0);
        v->tema("subcuencas");
      },
      [=] {
        foto("06-subcuencas");
        v->tema("isocronas");
      },
      [=] {
        foto("07-isocronas");
        v->vista_mapa(2);
      },
      [=] {
        foto("08-isocronas-3d");
        v->vista_mapa(0);
        QDir().mkpath(c + "/laminas");
        QByteArray lg;
        QBuffer lb(&lg);
        marca(":/logotipo.svg", {260, 90}, 1).toImage().save(&lb, "PNG");
        v->proyecto().j["membrete"] = {{"empresa", "Empresa de prueba"}, {"cliente", "Cliente de prueba"}, {"responsable", "Responsable de prueba"}, {"cip", "00000"}, {"elaboro", "E. P."}, {"reviso", "R. P."}, {"logo", lg.toBase64().toStdString()}};
        if (!v->laminas_en(c + "/laminas", {"general", "pendiente", "subcuencas", "isocronas"}) || !v->laminas_en(c + "/mapas.pdf", {"general", "altitud", "pfafstetter"}))
          return fallo("láminas");
        foto("08b-laminas");
        v->espacio(Ventana::HCuenca);
        auto& q = v->proyecto().j["cuenca"];
        v->delimita_en(q["salida"]["x"].get<double>() + 1, q["salida"]["y"].get<double>() + 1);
      },
      [=] {
        foto("09-dos-cuencas");
        if (v->proyecto().j["cuencas"].size() != 2) return fallo("la segunda cuenca");
        v->quita_cuenca("C2");
        if (v->proyecto().j["cuencas"].size() != 1 || v->proyecto().activa() != "C1") return fallo("quitar una cuenca");
        v->importa(csv, false);
      },
      [=] {
        foto("10-series");
        v->figuras(2);
        foto("10b-dos-figuras");
        v->figuras(0);
        if (v->proyecto().j["series"].size() != 5) return fallo("las series no entraron");
        v->comun("nc", 78, "tabla", "TR-55, por uso del suelo");
        v->calcula_crecidas();  // todavía sin decir cómo se leyó la lluvia
      },
      [=] {
        if (v->proyecto().j["estudios"]["crecidas"]["resultado"]["resumen"].contains("tablas")) return fallo("dio un caudal sin saber cómo se leyó la lluvia");
        for (auto& s : v->proyecto().j["series"])
          if (s["tipo"] == "lluvia") s["lectura"] = "fija";
        v->pon_lectura();
        v->comun("nc", 90, "supuesto", "Prueba: con 78 la lluvia media de la cuenca no llega a escurrir");
        v->espacio(Ventana::HCrecidas);
        v->calcula_crecidas();
      },
      [=] {
        foto("11-crecidas");
        if (!v->proyecto().j["estudios"].contains("crecidas")) return fallo("las crecidas no se calcularon");
        v->lado(Ventana::Pasos);
        foto("11b-paso-a-paso");
        v->figuras(1);
        v->lado(Ventana::Valores);
        foto("11c-una-figura");
        v->figuras(0);
        v->lado(Ventana::Datos);
        v->espacio(Ventana::HCaudales);
        v->dato_caudal("desde")->setText("01/09/2018");
        v->dato_caudal("hasta")->setText("31/08/2022");
        v->calcula_caudales();
      },
      [=] {
        foto("12-caudales");
        if (!v->proyecto().j["estudios"].contains("caudales")) return fallo("los caudales no se calcularon");
        {  // con el caudal medido del Lurín, HBV acierta en los años que no usó
          const json& r = v->proyecto().j["estudios"]["caudales"]["resultado"];
          double k = NaN;
          if (r.value("modo", "") != "generado")
            for (auto& q : r["resumen"]["tablas"][0]["filas"])
              if (q[4].is_number()) k = std::fmax(k, q[4].get<double>());
          if (!(k > .6)) return fallo(QString("la comprobación con el caudal medido: KGE %1").arg(k));
        }
        // Lote, hojas, embalse, corrección y paquete
        v->espacio(Ventana::HCuenca);
        v->puntos_en("nombre,este,norte\nCruce 1, 320500, 8667000\nCruce 2; 311000; 8661000\nFuera, 1, 1", 1500, [=] { v->atlas_en(c + "/subcuencas.pdf", [=] { *ocupado = false; }); });
        *ocupado = true;
      },
      [=] {
        foto("12a-puntos");
        auto& P = v->proyecto().j;
        if (!P.contains("puntos") || P["puntos"].size() != 2 || !P["puntos"][0].contains("q")) return fallo("los puntos en lote");
        if (QFileInfo(c + "/subcuencas.pdf").size() < 100000) return fallo("las hojas por subcuenca");
        v->tema("embalse");
        v->pon_par("altura", "40");
        v->tema("embalse");
      },
      [=] {
        foto("12a-embalse");
        if (!v->proyecto().j["comunes"].contains("niveles_embalse")) return fallo("el embalse en el terreno");
        v->metodo("hid.curva_embalse");
        v->calcula();
      },
      [=] {
        foto("12a-curva-embalse");
        v->quita_tema();
        try {
          corrige_dato(v->proyecto(), 0, 19980115, 9.5, "prueba del recorrido", "E. P.");
        } catch (const Error& e) {
          return fallo(e.what());
        }
        v->ver_serie(0);
        v->espacio(Ventana::HSeries);
      },
      [=] {
        foto("12a-corregido");
        if (!v->paquete(c + "/paquete.zip") || QFileInfo(c + "/paquete.zip").size() < 300000) return fallo("el paquete del estudio");
        auto& q = v->proyecto().j["cuenca"]["salida"];
        const double x = q["x"], y = q["y"];
        v->proyecto().j["estaciones"] = {{"nombre", "Lluvia media anual"}, {"unidad", "mm"}, {"nombres", {"Baja", "Media", "Alta", "Norte"}}, {"filas", {{x, y, 320, nullptr}, {x + 8000, y + 6000, 450, nullptr}, {x + 15000, y + 4000, 610, nullptr}, {x + 4000, y + 12000, 520, nullptr}}}};
        v->ver_limites(true);
        v->interpola_con("altitud", "Gradiente con la altitud");
      },
      [=] {
        foto("12b-estaciones");
        v->ver_limites(false);
        v->tema("escorrentia_anual");
      },
      [=] {
        foto("12c-escorrentia");
        v->quita_tema();
        *area = v->proyecto().j["cuenca"]["valores"][0]["v"];
        v->pon_sistema(24878);
      },
      [=] {
        foto("12d-otro-sistema");
        const double a = v->proyecto().j["cuenca"]["valores"][0]["v"];
        if (std::fabs(a / *area - 1) > .015 || v->proyecto().j["terreno"]["epsg"] != 24878) return fallo("cambiar de sistema de coordenadas");
        v->pon_sistema(0);
      },
      [=] {
        if (std::fabs(v->proyecto().j["cuenca"]["valores"][0]["v"].get<double>() / *area - 1) > .005) return fallo(QString("volver al sistema del archivo: %1 km², antes %2").arg(v->proyecto().j["cuenca"]["valores"][0]["v"].get<double>()).arg(*area));
        v->espacio(Ventana::HBalance);
      },
      [=] {
        foto("13-catalogo");
        v->metodo("hid.tc");
        foto("13b-metodo-vacio");
        v->calcula();
      },
      [=] {
        foto("14-metodo");
        double t = valor("hid.tc", "temez");
        if (!(t > 0)) return fallo("Témez");
        v->lado(Ventana::Pasos);
        v->pon_tema_ventana(true);
      },
      [=] {
        foto("15-metodo-oscuro");
        v->lado(Ventana::Datos);
        v->espacio(Ventana::HCuenca);
      },
      [=] {
        foto("16-mapa-oscuro");
        v->vista_mapa(1);
      },
      [=] {
        foto("17-morfologia-oscuro");
        v->pon_tema_ventana(false);
        v->vista_mapa(0);
        v->espacio(Ventana::HInforme);
        foto("17b-informe");
        v->pagina(Ventana::Guardados);
      },
      [=] {
        foto("18-resultados");
        try {
          v->guarda_en(c + "/prueba año ñ.yks");
        } catch (const Error& e) {
          return fallo(e.what());
        }
        if (!v->informe(c + "/informe.pdf") || !v->informe(c + "/informe.html") || !v->informe(c + "/informe.odt") || !v->informe(c + "/informe.docx") || !v->exporta_excel(c + "/resultados.xlsx")) return fallo("informe");
        v->abre(c + "/prueba año ñ.yks");
      },
      [=] {
        foto("19-reabierto");
        auto& p = v->proyecto();
        if (p.j["cuencas"].size() != 1 || p.j["series"].size() != 5 || !p.j["estudios"].contains("caudales") || p.cambiado) return fallo("el proyecto no se abrió igual");
        v->espacio(Ventana::HInicio);
        foto("19b-inicio-con-datos");
        // Sin el caudal medido, se genera desde la lluvia
        for (int i = (int)p.j["series"].size() - 1; i >= 0; i--)
          if (p.j["series"][i]["tipo"] == "caudal") p.quita_serie(i);
        v->calcula_todo();
      },
      [=] {
        auto& e = v->proyecto().j["estudios"]["caudales"]["resultado"];
        if (e.value("modo", "") != "generado") return fallo("generar el caudal sin aforos");
        v->espacio(Ventana::HCaudales);
        foto("19c-caudal-generado");
        auto* k = v->campo_caudal("saber");
        k->setCurrentIndex(k->findData("medio"));
        v->dato_caudal("q_medio")->setText("3");
        v->calcula_caudales();
      },
      [=] {
        foto("19d-caudal-con-apoyo");
        double m = NaN;
        for (auto& q : v->proyecto().j["estudios"]["caudales"]["resultado"]["pasos"])
          if (q["clave"] == "generado") m = q["resultado"]["valores"][0]["v"];
        if (!(std::fabs(m / 3 - 1) <= .2)) return fallo("el caudal generado no respeta el conocido");
        v->usa_caudal();
        if (v->proyecto().j["series"].size() != 5) return fallo("el caudal generado no pasó a las series");
        v->metodo("mod.gr4j");
        v->calcula();
      },
      [=] {
        foto("19e-gr4j-lleno");
        if (!(std::fabs(valor("mod.gr4j", "medio") / 3 - 1) <= .25)) return fallo("GR4J no tomó las series del proyecto");
        v->metodo("hid.duracion");
        v->calcula();
      },
      [=] {
        foto("19f-duracion");
        if (std::isnan(valor("hid.duracion", "medio")) && std::isnan(valor("hid.duracion", "q50"))) return fallo("la curva de duración no tomó el caudal generado");
        // El mismo caudal, como si fuera medido: ahora se calibra
        auto& S = v->proyecto().j["series"];
        json s = S.back();
        s["nombre"] = "Caudal de prueba", s["generada"] = false;
        S.back() = s;
        v->espacio(Ventana::HCaudales);
        v->dato_caudal("evaluaciones")->setText("300");
        v->calcula_caudales();
      },
      [=] {
        foto("19g-calibrado");
        if (v->proyecto().j["estudios"]["caudales"]["resultado"].value("modo", "") == "generado") return fallo("no calibró con el caudal medido");
        v->espacio(Ventana::HInicio);
      },
      [=] {
        foto("20-inicio");
        v->proyecto().cambiado = false;
        v->dato_caudal("evaluaciones")->setText("4000");
        v->ejemplo();
      },
      [=] {
        foto("21-ejemplo");
        v->guarda_en(c + "/ejemplo.yks");
        auto& j = v->proyecto().j;
        if (j["cuencas"].size() != 2 || !j["estudios"].contains("crecidas") || !j["estudios"].contains("caudales")) return fallo("el ejemplo no quedó completo");
        const json& n = j["estudios"]["crecidas"]["resultado"];
        if (!n.contains("nc_calibrado") || std::fabs(n["nc_calibrado"]["v"].get<double>() - j["comunes"]["nc"]["v"].get<double>()) > .11)
          return fallo(QString("el número de curva del ejemplo no es el calibrado: %1").arg(n.contains("nc_calibrado") ? n["nc_calibrado"]["v"].get<double>() : 0.));
        v->espacio(Ventana::HCuenca);
        foto("21b-ejemplo-mapa");
        v->espacio(Ventana::HCrecidas);
        foto("21c-ejemplo-crecidas");
        v->espacio(Ventana::HCaudales);
        foto("21d-ejemplo-caudales");
        {  // un archivo de CAMELS-PE: el caudal viene en mm por día y trae columnas que no son mediciones
          QFile f(c + "/camels.csv");
          f.open(QIODevice::WriteOnly);
          f.write("Fecha,flow_obs,flow_sim,flow_obs_raw,flow_obs_flag\n");
          for (int i = 1; i <= 28; i++) f.write(QString("2024-02-%1,%2,9,%2,1\n").arg(i, 2, 10, QChar('0')).arg(.1 * i).toUtf8());
          f.close();
          auto& S = v->proyecto().j["series"];
          const size_t n = S.size();
          v->importa(c + "/camels.csv", false);
          const double A = v->proyecto().j["comunes"]["area"]["v"];
          if (S.size() != n + 1 || std::fabs(S.back()["v"][9].get<double>() - A / 86.4) > .01) return fallo("el caudal de CAMELS-PE");
          QFile h(c + "/Maximos de Antapucro.csv");
          h.open(QIODevice::WriteOnly);
          h.write("año,\"Caudal máximo, media del día (m³/s)\"\n2015,74.64\n2016,27.23\n2017,80.07\n2019,20.74\n2020,15.19\n2021,36.85\n2022,29.67\n2023,40.47\n2024,17.21\n2025,36.19\n");
          h.close();
          v->importa(c + "/Maximos de Antapucro.csv", false);
          if (S.back()["tipo"] != "qmax" || !S.back()["medio_dia"].get<bool>() || S.back()["filas"][0][1] != 74.64) return fallo("los caudales máximos anuales");
        }
        {  // las fuentes que agrega el usuario: se guardan, y un enlace que no es una página no entra
          QSettings().remove("fuentes");
          if (v->pon_fuente("Mala", "no es un enlace", "").isEmpty() || v->pon_fuente("Mala", "", "").isEmpty() || v->pon_fuente("Mala", "file:///c:/x", "").isEmpty()) return fallo("una fuente sin enlace entró");
          if (!v->pon_fuente("Estaciones", "ejemplo.org/datos?a=1&b=ñ", "Lluvia").isEmpty()) return fallo("no se pudo agregar una fuente");
          if (!v->pon_fuente("", "https://ejemplo.org", "").isEmpty() || !v->pon_fuente("Otra", "https://ejemplo.org/otra", "", 0).isEmpty()) return fallo("no se pudo cambiar una fuente");
          const json f = json::parse(QSettings().value("fuentes").toString().toStdString());
          if (f.size() != 2 || f[0]["enlace"] != "https://ejemplo.org/otra" || f[1]["nombre"] != "ejemplo.org") return fallo("la lista de fuentes");
        }
        if (QString q = todos(); !q.isEmpty()) return fallo("la página de " + q);
        // Un fallo no previsto no debe cerrar el programa: se provoca uno y se cuenta
        auto* app = static_cast<Aplicacion*>(qApp);
        if (app->fallos) return fallo("hubo un fallo no previsto");
        QTimer::singleShot(0, qApp, [] { throw std::runtime_error("a propósito, para probar"); });
      },
      [=] {
        if (static_cast<Aplicacion*>(qApp)->fallos != 1) return fallo("el fallo provocado no se atrapó");
        std::printf("Recorrido correcto\n");
        acta("Recorrido correcto");
        QCoreApplication::exit(0);
      }};
  auto* t = new QTimer(v);
  auto k = std::make_shared<size_t>(0);
  auto quieto = std::make_shared<int>(0);
  QObject::connect(t, &QTimer::timeout, v, [=] {
    // Un aviso que nadie va a cerrar detiene la prueba: queda escrito qué decía
    if (auto* m = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
      const QString x = m->text();
      m->close();
      t->stop();
      return fallo("se abrió un aviso: " + x);
    }
    *quieto = v->activas() || *ocupado ? 0 : *quieto + 1;
    if (*quieto >= 4 && *k < pasos->size()) {
      *quieto = 0;
      (*pasos)[(*k)++]();
    }
  });
  t->start(120);
  QTimer::singleShot(600000, v, [fallo] { fallo("tiempo agotado"); });
}

int main(int n, char** a) {
  QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
  Aplicacion app(n, a);
  QApplication::setApplicationName("YakuSheds");
  QApplication::setApplicationVersion(VERSION);
  QApplication::setOrganizationName("YakuSheds");
  QLocale::setDefault(QLocale::c());
  app.setStyle(QStyleFactory::create("Fusion"));
  app.installTranslator(new Espanol(&app));
  QFont f = app.font();
#ifdef Q_OS_WIN
  if (QFontDatabase::hasFamily("Segoe UI")) f.setFamily("Segoe UI");
#endif
  if (f.pointSizeF() < 9.5) f.setPointSizeF(9.5);
  app.setFont(f);
  // Windows da letra propia a algunas partes: aquí todas usan la misma
  for (const char* c : {"QMenu", "QMenuBar", "QMessageBox", "QStatusBar", "QDockWidgetTitle", "QAbstractItemView", "QHeaderView", "QTipLabel"})
    app.setFont(f, c);
  QString d = QCoreApplication::applicationDirPath() + "/proj";
  if (QFileInfo::exists(d + "/proj.db")) datos_gdal(d.toUtf8().toStdString());
  QStringList g = app.arguments();
  bool prueba = g.size() > 2 && g[1] == "--prueba";
  app.prueba = prueba;
  if (prueba)
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, g[2]),
        QCoreApplication::setApplicationName("YakuShedsPrueba");
  pon_tema(QSettings().value("oscuro", false).toBool() && !prueba);  // en claro, salvo que se pida lo contrario
  Ventana v;
  if (!prueba && !QSettings().contains("geometria"))
    v.showMaximized();  // la primera vez, a toda la pantalla
  else
    v.show();
  if (prueba)
    QTimer::singleShot(500, &v, [&] { recorrido(&v, g[2], g.mid(3)); });
  else if (g.size() > 1 && QFileInfo::exists(g[1]))
    QTimer::singleShot(0, &v, [&] { v.abre_archivos(g.mid(1)); });  // uno o varios, soltados sobre el icono
  return app.exec();
}
