#include "oficina.h"
#include "zip.h"
#include <QAbstractTextDocumentLayout>
#include <QBuffer>
#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QSet>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextList>
#include <QTextTable>
#include <QUrl>
#include <array>
#include <cmath>
namespace ys {
namespace {
const char* XML = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n";
QString esc(QString t) {
  for (int i = t.size() - 1; i >= 0; i--)
    if (t[i].unicode() < 32 && t[i] != '\t') t.remove(i, 1);
  return t.toHtmlEscaped();
}
struct Docx {
  Zip z;
  QString cuerpo;
  QString rel;
  int img = 0;
  const QTextDocument& d;
  explicit Docx(const QTextDocument& q) : d(q) {}
  static QString hex(const QColor& c) { return c.name().mid(1).toUpper(); }
  QString imagen(const QTextImageFormat& f) {
    QImage i = qvariant_cast<QImage>(d.resource(QTextDocument::ImageResource, QUrl(f.name())));
    if (i.isNull()) return {};
    QByteArray b;
    QBuffer u(&b);
    u.open(QIODevice::WriteOnly);
    i.save(&u, "PNG");
    const int n = ++img;
    z.pon(QString("word/media/imagen%1.png").arg(n), b, false);
    rel += QString("<Relationship Id=\"rImg%1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image\" Target=\"media/imagen%1.png\"/>").arg(n);
    double w = f.width() > 0 ? f.width() : i.width(), h = f.height() > 0 ? f.height() : w * i.height() / i.width();
    if (const double mx = 640; w > mx) h *= mx / w, w = mx;
    const qint64 cx = std::llround(w * 9525), cy = std::llround(h * 9525);
    return QString("<w:r><w:drawing><wp:inline distT=\"0\" distB=\"0\" distL=\"0\" distR=\"0\"><wp:extent cx=\"%1\" cy=\"%2\"/><wp:docPr id=\"%3\" name=\"Figura %3\"/><a:graphic xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\"><a:graphicData uri=\"http://schemas.openxmlformats.org/drawingml/2006/picture\"><pic:pic xmlns:pic=\"http://schemas.openxmlformats.org/drawingml/2006/picture\"><pic:nvPicPr><pic:cNvPr id=\"%3\" name=\"imagen%3.png\"/><pic:cNvPicPr/></pic:nvPicPr><pic:blipFill><a:blip r:embed=\"rImg%3\"/><a:stretch><a:fillRect/></a:stretch></pic:blipFill><pic:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"%1\" cy=\"%2\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></pic:spPr></pic:pic></a:graphicData></a:graphic></wp:inline></w:drawing></w:r>")
        .arg(cx)
        .arg(cy)
        .arg(n);
  }
  QString parrafo(const QTextBlock& b, bool tabla) {
    const QTextBlockFormat bf = b.blockFormat();
    QString p = "<w:p><w:pPr>";
    const int nv = bf.headingLevel();
    if (nv) p += QString("<w:pStyle w:val=\"Titulo%1\"/>").arg(nv);
    if (b.textList()) p += "<w:numPr><w:ilvl w:val=\"0\"/><w:numId w:val=\"1\"/></w:numPr>";
    if (!nv) p += QString("<w:spacing w:before=\"%1\" w:after=\"%2\"/>").arg(tabla ? 20 : 0).arg(tabla ? 20 : 100);
    const auto al = bf.alignment();
    if (al & Qt::AlignRight) p += "<w:jc w:val=\"right\"/>";
    if (al & Qt::AlignHCenter) p += "<w:jc w:val=\"center\"/>";
    p += "</w:pPr>";
    for (auto it = b.begin(); !it.atEnd(); ++it) {
      const QTextFragment f = it.fragment();
      if (!f.isValid()) continue;
      const QTextCharFormat c = f.charFormat();
      if (c.isImageFormat()) {
        p += imagen(c.toImageFormat());
        continue;
      }
      QString r;
      if (c.fontWeight() >= QFont::DemiBold && !nv) r += "<w:b/>";
      if (c.fontItalic()) r += "<w:i/>";
      if (!nv && c.foreground().style() != Qt::NoBrush) r += "<w:color w:val=\"" + hex(c.foreground().color()) + "\"/>";
      double pt = c.fontPointSize() > 0 ? c.fontPointSize() : d.defaultFont().pointSizeF();
      if (!nv) r += QString("<w:sz w:val=\"%1\"/>").arg((int)std::lround(2 * pt));
      if (c.verticalAlignment() == QTextCharFormat::AlignSuperScript) r += "<w:vertAlign w:val=\"superscript\"/>";
      if (c.verticalAlignment() == QTextCharFormat::AlignSubScript) r += "<w:vertAlign w:val=\"subscript\"/>";
      QStringList L = f.text().split(QChar::LineSeparator);
      for (int i = 0; i < L.size(); i++) p += QString("<w:r><w:rPr>%1</w:rPr>%2<w:t xml:space=\"preserve\">%3</w:t></w:r>").arg(r, i ? "<w:br/>" : "", esc(L[i]));
    }
    return p + "</w:p>";
  }
  QString tabla(const QTextTable* t) {
    const int nc = t->columns(), ancho = 9640;
    QString o = QString("<w:tbl><w:tblPr><w:tblW w:w=\"%1\" w:type=\"dxa\"/><w:tblBorders><w:bottom w:val=\"single\" w:sz=\"4\" w:color=\"B9C7C6\"/><w:insideH w:val=\"single\" w:sz=\"2\" w:color=\"DDE5E4\"/></w:tblBorders><w:tblLayout w:type=\"autofit\"/></w:tblPr><w:tblGrid>").arg(ancho);
    for (int c = 0; c < nc; c++) o += QString("<w:gridCol w:w=\"%1\"/>").arg(ancho / nc);
    o += "</w:tblGrid>";
    for (int f = 0; f < t->rows(); f++) {
      o += QString("<w:tr><w:trPr><w:cantSplit/>%1</w:trPr>").arg(!f && t->rows() > 3 ? "<w:tblHeader/>" : "");
      for (int c = 0; c < nc; c++) {
        const QTextTableCell q = t->cellAt(f, c);
        if (q.column() != c || q.row() != f) continue;
        const QBrush fo = q.format().background().style() != Qt::NoBrush ? q.format().background() : QBrush();
        o += QString("<w:tc><w:tcPr><w:tcW w:w=\"%1\" w:type=\"dxa\"/>%2%3</w:tcPr>").arg(ancho / nc * q.columnSpan()).arg(q.columnSpan() > 1 ? QString("<w:gridSpan w:val=\"%1\"/>").arg(q.columnSpan()) : "", fo.style() != Qt::NoBrush ? "<w:shd w:val=\"clear\" w:color=\"auto\" w:fill=\"" + hex(fo.color()) + "\"/>" : "");
        QString x = marco(q.begin(), q.end(), true);
        o += (x.isEmpty() ? "<w:p/>" : x) + "</w:tc>";
      }
      o += "</w:tr>";
    }
    return o + "</w:tbl><w:p><w:pPr><w:spacing w:before=\"0\" w:after=\"60\"/></w:pPr></w:p>";
  }
  QString marco(QTextFrame::iterator i, QTextFrame::iterator fin, bool en_tabla) {
    QString o;
    for (; i != fin; ++i) {
      if (auto* f = i.currentFrame()) {
        if (auto* t = qobject_cast<QTextTable*>(f))
          o += tabla(t);
        else
          o += marco(f->begin(), f->end(), en_tabla);
      } else if (i.currentBlock().isValid())
        o += parrafo(i.currentBlock(), en_tabla);
    }
    return o;
  }
};
}  // namespace
void escribe_docx(const QTextDocument& d, const QString& ruta, const QString& titulo, const QString& autor) {
  Docx x(d);
  const QString c = x.marco(d.rootFrame()->begin(), d.rootFrame()->end(), false);
  const QString ns = "xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\"";
  const QString R = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
  auto& z = x.z;
  z.pon("[Content_Types].xml", (QString(XML) + "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Default Extension=\"xml\" ContentType=\"application/xml\"/><Default Extension=\"png\" ContentType=\"image/png\"/><Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/><Override PartName=\"/word/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.styles+xml\"/><Override PartName=\"/word/numbering.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.numbering+xml\"/><Override PartName=\"/word/footer1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.footer+xml\"/><Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\"/></Types>").toUtf8());
  z.pon("_rels/.rels", (QString(XML) + "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"r1\" Type=\"" + R + "officeDocument\" Target=\"word/document.xml\"/><Relationship Id=\"r2\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/></Relationships>").toUtf8());
  z.pon("docProps/core.xml", (QString(XML) + "<cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:dcterms=\"http://purl.org/dc/terms/\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"><dc:title>" + esc(titulo) + "</dc:title><dc:creator>" + esc(autor) + "</dc:creator><dcterms:created xsi:type=\"dcterms:W3CDTF\">" + QDateTime::currentDateTimeUtc().toString("yyyy-MM-ddTHH:mm:ssZ") + "</dcterms:created></cp:coreProperties>").toUtf8());
  z.pon("word/_rels/document.xml.rels", (QString(XML) + "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"rEst\" Type=\"" + R + "styles\" Target=\"styles.xml\"/><Relationship Id=\"rNum\" Type=\"" + R + "numbering\" Target=\"numbering.xml\"/><Relationship Id=\"rPie\" Type=\"" + R + "footer\" Target=\"footer1.xml\"/>" + x.rel + "</Relationships>").toUtf8());
  auto est = [](int n, int pt, const char* color, int antes) {
    return QString("<w:style w:type=\"paragraph\" w:styleId=\"Titulo%1\"><w:name w:val=\"heading %1\"/><w:basedOn w:val=\"Normal\"/><w:next w:val=\"Normal\"/><w:qFormat/><w:pPr><w:keepNext/><w:spacing w:before=\"%4\" w:after=\"80\"/><w:outlineLvl w:val=\"%5\"/></w:pPr><w:rPr><w:b/><w:color w:val=\"%3\"/><w:sz w:val=\"%2\"/></w:rPr></w:style>").arg(n).arg(2 * pt).arg(color).arg(antes).arg(n - 1);
  };
  z.pon("word/styles.xml", (QString(XML) + "<w:styles " + ns + "><w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii=\"Calibri\" w:hAnsi=\"Calibri\" w:cs=\"Calibri\"/><w:color w:val=\"15211F\"/><w:sz w:val=\"21\"/><w:lang w:val=\"es-PE\"/></w:rPr></w:rPrDefault></w:docDefaults><w:style w:type=\"paragraph\" w:default=\"1\" w:styleId=\"Normal\"><w:name w:val=\"Normal\"/><w:qFormat/></w:style>" + est(1, 20, "0B535E", 120) + est(2, 15, "0B535E", 360) + est(3, 12, "15211F", 240) + "</w:styles>").toUtf8());
  z.pon("word/numbering.xml", (QString(XML) + "<w:numbering " + ns + "><w:abstractNum w:abstractNumId=\"0\"><w:lvl w:ilvl=\"0\"><w:start w:val=\"1\"/><w:numFmt w:val=\"bullet\"/><w:lvlText w:val=\"•\"/><w:lvlJc w:val=\"left\"/><w:pPr><w:ind w:left=\"360\" w:hanging=\"240\"/></w:pPr></w:lvl></w:abstractNum><w:num w:numId=\"1\"><w:abstractNumId w:val=\"0\"/></w:num></w:numbering>").toUtf8());
  z.pon("word/footer1.xml", (QString(XML) + "<w:ftr " + ns + "><w:p><w:pPr><w:jc w:val=\"center\"/></w:pPr><w:r><w:rPr><w:color w:val=\"4D5C5A\"/><w:sz w:val=\"17\"/></w:rPr><w:t xml:space=\"preserve\">" + esc(titulo) + " · página </w:t></w:r><w:r><w:rPr><w:sz w:val=\"17\"/></w:rPr><w:fldChar w:fldCharType=\"begin\"/></w:r><w:r><w:rPr><w:sz w:val=\"17\"/></w:rPr><w:instrText xml:space=\"preserve\"> PAGE </w:instrText></w:r><w:r><w:rPr><w:sz w:val=\"17\"/></w:rPr><w:fldChar w:fldCharType=\"end\"/></w:r></w:p></w:ftr>").toUtf8());
  z.pon("word/document.xml", (QString(XML) + "<w:document " + ns + "><w:body>" + c + "<w:sectPr><w:footerReference w:type=\"default\" r:id=\"rPie\"/><w:pgSz w:w=\"11906\" w:h=\"16838\"/><w:pgMar w:top=\"1134\" w:right=\"1134\" w:bottom=\"1134\" w:left=\"1134\" w:header=\"567\" w:footer=\"567\" w:gutter=\"0\"/></w:sectPr></w:body></w:document>").toUtf8());
  z.guarda(ruta);
}

static QString columna(int c) {
  QString o;
  for (c++; c; c = (c - 1) / 26) o.prepend(QChar('A' + (c - 1) % 26));
  return o;
}
void escribe_xlsx(const QVector<HojaXlsx>& H, const QString& ruta) {
  Zip z;
  QString tipos, rel, hojas;
  QSet<QString> ya;
  const QString NS = "xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"", R = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
  for (int k = 0; k < H.size(); k++) {
    auto& h = H[k];
    QString n = h.nombre;
    for (const char* p = ":\\/?*[]"; *p; p++) n.remove(*p);
    n = n.left(31).trimmed();
    if (n.isEmpty()) n = "Hoja";
    for (int i = 2; ya.contains(n.toLower()); i++) n = n.left(28 - QString::number(i).size()) + " " + QString::number(i);
    ya << n.toLower();
    QString s;
    int f = 1;
    auto texto = [&](int c, const QString& t, int est) { return QString("<c r=\"%1%2\" t=\"inlineStr\" s=\"%3\"><is><t xml:space=\"preserve\">%4</t></is></c>").arg(columna(c)).arg(f).arg(est).arg(esc(t)); };
    for (auto& a : h.antes) s += QString("<row r=\"%1\">").arg(f) + texto(0, a, f == 1 ? 2 : 3) + "</row>", f++;
    if (!h.antes.isEmpty()) f++;
    const int cab = f;
    std::vector<int> an(h.cabecera.size(), 8);
    s += QString("<row r=\"%1\">").arg(f);
    for (int c = 0; c < h.cabecera.size(); c++) {
      s += texto(c, h.cabecera[c], 1);
      an[c] = std::clamp((int)h.cabecera[c].size() + 2, 9, 46);
    }
    s += "</row>";
    f++;
    for (auto& r : h.filas) {
      s += QString("<row r=\"%1\">").arg(f);
      for (int c = 0; c < (int)r.size(); c++) {
        if (r[c].is_number())
          s += QString("<c r=\"%1%2\"><v>%3</v></c>").arg(columna(c)).arg(f).arg(QString::number(r[c].get<double>(), 'g', 12));
        else if (r[c].is_string()) {
          const QString t = QString::fromStdString(r[c].get<std::string>());
          s += texto(c, t, 0);
          if (c < (int)an.size()) an[c] = std::max(an[c], std::min(46, (int)t.size() + 2));
        }
      }
      s += "</row>";
      f++;
    }
    QString cols;
    for (size_t c = 0; c < an.size(); c++) cols += QString("<col min=\"%1\" max=\"%1\" width=\"%2\" customWidth=\"1\"/>").arg(c + 1).arg(an[c]);
    z.pon(QString("xl/worksheets/sheet%1.xml").arg(k + 1), (QString(XML) + "<worksheet " + NS + "><sheetViews><sheetView workbookViewId=\"0\"" + (k ? "" : " tabSelected=\"1\"") + QString("><pane ySplit=\"%1\" topLeftCell=\"A%2\" activePane=\"bottomLeft\" state=\"frozen\"/></sheetView></sheetViews>").arg(cab).arg(cab + 1) + (cols.isEmpty() ? "" : "<cols>" + cols + "</cols>") + "<sheetData>" + s + "</sheetData></worksheet>").toUtf8());
    tipos += QString("<Override PartName=\"/xl/worksheets/sheet%1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>").arg(k + 1);
    rel += QString("<Relationship Id=\"r%1\" Type=\"%2worksheet\" Target=\"worksheets/sheet%1.xml\"/>").arg(k + 1).arg(R);
    hojas += QString("<sheet name=\"%1\" sheetId=\"%2\" r:id=\"r%2\"/>").arg(esc(n)).arg(k + 1);
  }
  z.pon("[Content_Types].xml", (QString(XML) + "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Default Extension=\"xml\" ContentType=\"application/xml\"/><Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/><Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>" + tipos + "</Types>").toUtf8());
  z.pon("_rels/.rels", (QString(XML) + "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"r1\" Type=\"" + R + "officeDocument\" Target=\"xl/workbook.xml\"/></Relationships>").toUtf8());
  z.pon("xl/workbook.xml", (QString(XML) + "<workbook " + NS + "><sheets>" + hojas + "</sheets></workbook>").toUtf8());
  z.pon("xl/_rels/workbook.xml.rels", (QString(XML) + "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">" + rel + "<Relationship Id=\"rEst\" Type=\"" + R + "styles\" Target=\"styles.xml\"/></Relationships>").toUtf8());
  z.pon("xl/styles.xml", (QString(XML) + "<styleSheet " + NS + "><fonts count=\"4\"><font><sz val=\"11\"/><name val=\"Calibri\"/></font><font><b/><color rgb=\"FF0B535E\"/><sz val=\"11\"/><name val=\"Calibri\"/></font><font><b/><sz val=\"14\"/><name val=\"Calibri\"/></font><font><color rgb=\"FF4D5C5A\"/><sz val=\"10\"/><name val=\"Calibri\"/></font></fonts><fills count=\"3\"><fill><patternFill patternType=\"none\"/></fill><fill><patternFill patternType=\"gray125\"/></fill><fill><patternFill patternType=\"solid\"><fgColor rgb=\"FFDCECEE\"/></patternFill></fill></fills><borders count=\"1\"><border/></borders><cellStyleXfs count=\"1\"><xf/></cellStyleXfs><cellXfs count=\"4\"><xf/><xf fontId=\"1\" fillId=\"2\" applyFont=\"1\" applyFill=\"1\"/><xf fontId=\"2\" applyFont=\"1\"/><xf fontId=\"3\" applyFont=\"1\"/></cellXfs><cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles></styleSheet>").toUtf8());
  z.guarda(ruta);
}
}  // namespace ys
