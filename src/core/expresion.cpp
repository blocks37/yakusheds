#include "expresion.h"
#include <algorithm>
#include <cctype>
namespace ys {
enum { NUM, VAR, MAS, MENOS, POR, ENTRE, POT, NEG, MENOR, MAYOR, MENORI, MAYORI, IGUAL, DISTINTO, RAIZ, EXP, LN, LOG10, ABS, SEN, COS, TAN, MIN, MAX, PISO, TECHO, SI };
static const std::map<std::string, std::pair<int, int>> FUN{{"raiz", {RAIZ, 1}}, {"raíz", {RAIZ, 1}}, {"sqrt", {RAIZ, 1}}, {"exp", {EXP, 1}}, {"ln", {LN, 1}}, {"log", {LN, 1}}, {"log10", {LOG10, 1}}, {"abs", {ABS, 1}}, {"sen", {SEN, 1}}, {"sin", {SEN, 1}},
                                                            {"cos", {COS, 1}}, {"tan", {TAN, 1}}, {"min", {MIN, 2}}, {"max", {MAX, 2}}, {"piso", {PISO, 1}}, {"floor", {PISO, 1}}, {"techo", {TECHO, 1}}, {"ceil", {TECHO, 1}}, {"si", {SI, 3}}, {"if", {SI, 3}}};
struct Lector {
  Expresion& e;
  const std::string s;
  size_t p = 0;
  int hondo = 0;
  [[noreturn]] void falla(const std::string& m) const { throw Error("ecuacion", "No se entiende la ecuación «" + e.t_ + "»: " + m); }
  void blancos() {
    while (p < s.size() && std::isspace((unsigned char)s[p])) p++;
  }
  bool come(const char* t) {
    blancos();
    const size_t n = std::char_traits<char>::length(t);
    if (s.compare(p, n, t)) return false;
    p += n;
    return true;
  }
  int pon(int op, int a = -1, int b = -1, int c = -1, double v = 0) {
    Expresion::Nodo q;
    q.op = op, q.a = a, q.b = b, q.c = c, q.v = v;
    e.n_.push_back(q);
    return (int)e.n_.size() - 1;
  }
  int compara() {
    int a = suma();
    for (;;) {
      int op = come("<=") ? MENORI : come(">=") ? MAYORI : come("==") ? IGUAL : come("!=") ? DISTINTO : come("<") ? MENOR : come(">") ? MAYOR : -1;
      if (op < 0) return a;
      a = pon(op, a, suma());
    }
  }
  int suma() {
    int a = producto();
    for (;;)
      if (come("+")) a = pon(MAS, a, producto());
      else if (come("-")) a = pon(MENOS, a, producto());
      else return a;
  }
  int producto() {
    int a = signo();
    for (;;)
      if (come("*")) a = pon(POR, a, signo());
      else if (come("/")) a = pon(ENTRE, a, signo());
      else return a;
  }
  int signo() {
    if (come("-")) return pon(NEG, signo());
    if (come("+")) return signo();
    return potencia();
  }
  int potencia() {
    int a = base();
    return come("^") ? pon(POT, a, signo()) : a;  // 2^3^2 = 2^(3^2)
  }
  int base() {
    if (++hondo > 200) falla("tiene demasiados paréntesis.");
    blancos();
    if (p >= s.size()) falla("le falta algo al final.");
    const unsigned char c = s[p];
    int r;
    if (come("(")) {
      r = compara();
      if (!come(")")) falla("falta cerrar un paréntesis.");
    } else if (std::isdigit(c) || c == '.') {
      size_t i = p;
      while (i < s.size() && (std::isdigit((unsigned char)s[i]) || s[i] == '.')) i++;
      if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
        size_t k = i + 1;
        if (k < s.size() && (s[k] == '+' || s[k] == '-')) k++;
        if (k < s.size() && std::isdigit((unsigned char)s[k])) {
          while (k < s.size() && std::isdigit((unsigned char)s[k])) k++;
          i = k;
        }
      }
      const std::string t = s.substr(p, i - p);
      if (std::count(t.begin(), t.end(), '.') > 1) falla("«" + t + "» no es un número.");
      p = i;
      r = pon(NUM, -1, -1, -1, std::stod(t));
    } else if (std::isalpha(c) || c == '_' || c >= 0x80) {
      size_t i = p;
      while (i < s.size() && (std::isalnum((unsigned char)s[i]) || s[i] == '_' || (unsigned char)s[i] >= 0x80)) i++;
      const std::string n = s.substr(p, i - p);
      p = i;
      blancos();
      if (p < s.size() && s[p] == '(') {
        auto f = FUN.find(n);
        if (f == FUN.end()) falla("no existe la función «" + n + "».");
        p++;
        int a[3] = {-1, -1, -1}, k = 0;
        do {
          if (k == 3) falla("«" + n + "» tiene demasiados datos.");
          a[k++] = compara();
        } while (come(",") || come(";"));
        if (!come(")")) falla("falta cerrar el paréntesis de «" + n + "».");
        const int pide = f->second.second;
        if (k != pide) falla("«" + n + "» pide " + std::to_string(pide) + (pide == 1 ? " dato." : " datos."));
        r = pon(f->second.first, a[0], a[1], a[2]);
      } else if (n == "pi" || n == "π")
        r = pon(NUM, -1, -1, -1, 3.14159265358979323846);
      else {
        auto q = std::find(e.v_.begin(), e.v_.end(), n);
        const int i2 = q - e.v_.begin();
        if (q == e.v_.end()) e.v_.push_back(n);
        r = pon(VAR, i2);
      }
    } else
      falla("sobra «" + s.substr(p, 1) + "».");
    hondo--;
    return r;
  }
};
static std::string limpia(std::string s) {
  for (auto [a, b] : {std::pair<const char*, const char*>{"·", "*"}, {"×", "*"}, {"−", "-"}, {"–", "-"}, {"÷", "/"}, {"**", "^"}, {"²", "^2"}, {"³", "^3"}, {"≤", "<="}, {"≥", ">="}, {"√(", "raiz("}})
    for (size_t p = 0; (p = s.find(a, p)) != std::string::npos; p += std::char_traits<char>::length(b)) s.replace(p, std::char_traits<char>::length(a), b);
  return s;
}
Expresion::Expresion(const std::string& texto) : t_(texto) {
  Lector l{*this, limpia(texto)};
  raiz_ = l.compara();
  l.blancos();
  if (l.p < l.s.size()) l.falla("sobra «" + l.s.substr(l.p, 12) + "».");
}
void Expresion::ordena(const std::vector<std::string>& nombres) {
  std::vector<int> m;
  for (auto& v : v_) {
    auto q = std::find(nombres.begin(), nombres.end(), v);
    if (q == nombres.end()) {
      std::string l;
      for (auto& n : nombres) l += (l.empty() ? "" : ", ") + n;
      throw Error("ecuacion", "En «" + t_ + "» no se sabe qué es «" + v + "». Se conocen: " + l + ".");
    }
    m.push_back(q - nombres.begin());
  }
  for (auto& n : n_)
    if (n.op == VAR) n.a = m[n.a];
  v_ = nombres;
}
double Expresion::eval(int i, const double* x) const {
  const Nodo& n = n_[i];
  auto A = [&] { return eval(n.a, x); };
  auto B = [&] { return eval(n.b, x); };
  switch (n.op) {
    case NUM: return n.v;
    case VAR: return x[n.a];
    case MAS: return A() + B();
    case MENOS: return A() - B();
    case POR: return A() * B();
    case ENTRE: return A() / B();
    case POT: return std::pow(A(), B());
    case NEG: return -A();
    case MENOR: return A() < B();
    case MAYOR: return A() > B();
    case MENORI: return A() <= B();
    case MAYORI: return A() >= B();
    case IGUAL: return A() == B();
    case DISTINTO: return A() != B();
    case RAIZ: return std::sqrt(A());
    case EXP: return std::exp(A());
    case LN: return std::log(A());
    case LOG10: return std::log10(A());
    case ABS: return std::fabs(A());
    case SEN: return std::sin(A());
    case COS: return std::cos(A());
    case TAN: return std::tan(A());
    case MIN: return std::min(A(), B());
    case MAX: return std::max(A(), B());
    case PISO: return std::floor(A());
    case TECHO: return std::ceil(A());
    default: return A() != 0 ? B() : eval(n.c, x);
  }
}
}  // namespace ys
