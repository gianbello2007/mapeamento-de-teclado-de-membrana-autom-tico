#include "textutil.h"
#include <string.h>
#include <stdint.h>

static uint32_t nextCodepoint(const std::string& s, size_t& i) {
  uint8_t c = (uint8_t)s[i++];
  if (c < 0x80) return c;
  int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
  if (!extra) return '?';
  uint32_t cp = c & (0x3F >> extra);
  for (int k = 0; k < extra; k++) {
    if (i >= s.size() || ((uint8_t)s[i] & 0xC0) != 0x80) return '?';
    cp = (cp << 6) | ((uint8_t)s[i++] & 0x3F);
  }
  return cp;
}

static const char* mapCodepoint(uint32_t cp) {
  // letras acentuadas (Latin-1)
  if (cp >= 0xC0 && cp <= 0xFF) {
    static const char* L1 =
      "AAAAAAACEEEEIIII" "DNOOOOOxOUUUUYTs"   // C0..DF
      "aaaaaaaceeeeiiii" "dnooooo/ouuuuyty";  // E0..FF
    static char one[2];
    char ch = L1[cp - 0xC0];
    if (cp == 0xD7) return "\x86";            // multiplicacao
    if (cp == 0xF7) return "\x87";            // divisao
    if (cp == 0xC6) return "AE";
    if (cp == 0xE6) return "ae";
    if (cp == 0xDF) return "ss";
    one[0] = ch; one[1] = 0;
    return one;
  }
  switch (cp) {
    case 0xA0: return " ";
    case 0xB0: case 0xBA: case 0x2218: return "\x85";   // grau
    case 0xB2: return "\x82";
    case 0xB3: return "\x83";
    case 0xB9: return "^1";
    case 0xB7: case 0x22C5: case 0x2219: return "\x86";
    case 0xBD: return "1/2";
    case 0xBC: return "1/4";
    case 0xBE: return "3/4";
    case 0xB1: return "+/-";
    case 0xAB: case 0xBB: return "\"";
    case 0x3C0: return "\x80";                           // pi
    case 0x221A: return "\x81";                          // raiz
    case 0x221B: return "\x83\x81";
    case 0x2212: case 0x2013: case 0x2014: case 0x2010: case 0x2011: return "-";
    case 0x2018: case 0x2019: case 0x2032: return "'";
    case 0x201C: case 0x201D: case 0x2033: return "\"";
    case 0x2026: return "...";
    case 0x2022: case 0x25CF: case 0x25AA: return "-";
    case 0x2264: return "<=";
    case 0x2265: return ">=";
    case 0x2260: return "!=";
    case 0x2248: return "~";
    case 0x2261: return "==";
    case 0x221E: return "inf";
    case 0x2192: case 0x27F6: return "->";
    case 0x2190: return "<-";
    case 0x21D2: return "=>";
    case 0x21D4: case 0x2194: return "<=>";
    case 0x222B: return "int";
    case 0x2211: return "soma";
    case 0x220F: return "prod";
    case 0x2202: return "d";
    case 0x2206: case 0x394: return "Delta";
    case 0x3B1: return "alfa";
    case 0x3B2: return "beta";
    case 0x3B3: return "gama";
    case 0x3B4: return "delta";
    case 0x3B5: return "eps";
    case 0x3B8: return "teta";
    case 0x3BB: return "lambda";
    case 0x3BC: return "mi";
    case 0x3C1: return "rho";
    case 0x3C3: return "sigma";
    case 0x3C6: return "fi";
    case 0x3C9: return "omega";
    case 0x3A9: return "Omega";
    case 0x2070: return "^0";
    case 0x2074: return "^4"; case 0x2075: return "^5"; case 0x2076: return "^6";
    case 0x2077: return "^7"; case 0x2078: return "^8"; case 0x2079: return "^9";
    case 0x207B: return "^-";
    case 0x207F: return "^n";
    case 0x2080: return "0"; case 0x2081: return "1"; case 0x2082: return "2"; case 0x2083: return "3";
    case 0x2084: return "4"; case 0x2085: return "5"; case 0x2086: return "6"; case 0x2087: return "7";
    case 0x2088: return "8"; case 0x2089: return "9";
    case 0x2229: return " inter ";
    case 0x222A: return " uniao ";
    case 0x2208: return " em ";
    case 0x2200: return "para todo ";
    case 0x2203: return "existe ";
    case 0x2234: return "logo ";
    case 0x2713: case 0x2714: return "ok";
    case 0x2717: case 0x2718: return "x";
    case 0xFEFF: case 0x200B: case 0x200C: case 0x200D: return "";
  }
  if (cp >= 0x1F000) return "";       // emojis
  if (cp >= 0x2600 && cp <= 0x27BF) return "";   // simbolos diversos / dingbats (sol, check verde...)
  if (cp >= 0xFE00 && cp <= 0xFE0F) return "";   // seletores de variacao
  if (cp >= 0x2500 && cp <= 0x257F) return "-";  // desenho de caixa
  return "?";
}

std::string utf8ToLcd(const std::string& in) {
  std::string out;
  out.reserve(in.size());
  size_t i = 0;
  bool lineStart = true;
  while (i < in.size()) {
    // --- limpeza de markdown / LaTeX ---
    if (in.compare(i, 2, "**") == 0 || in.compare(i, 2, "__") == 0) { i += 2; continue; }
    if (in.compare(i, 3, "```") == 0) { i += 3; continue; }
    if (in[i] == '`') { i++; continue; }
    if (in.compare(i, 2, "\\(") == 0 || in.compare(i, 2, "\\)") == 0 ||
        in.compare(i, 2, "\\[") == 0 || in.compare(i, 2, "\\]") == 0) { i += 2; continue; }
    if (in.compare(i, 2, "$$") == 0) { i += 2; continue; }
    if (lineStart && in[i] == '#') {                       // titulos markdown
      while (i < in.size() && (in[i] == '#')) i++;
      while (i < in.size() && in[i] == ' ') i++;
      continue;
    }
    if (in[i] == '\\') {                                    // comandos LaTeX comuns
      static const struct { const char* k; const char* v; } TEX[] = {
        {"\\cdot", "\x86"}, {"\\times", "\x86"}, {"\\div", "\x87"}, {"\\pi", "\x80"}, {"\\sqrt", "\x81"},
        {"\\frac", ""}, {"\\left", ""}, {"\\right", ""}, {"\\le", "<="}, {"\\ge", ">="}, {"\\neq", "!="},
        {"\\infty", "inf"}, {"\\int", "int"}, {"\\sum", "soma"}, {"\\to", "->"}, {"\\Rightarrow", "=>"},
        {"\\theta", "teta"}, {"\\alpha", "alfa"}, {"\\beta", "beta"}, {"\\Delta", "Delta"}, {"\\pm", "+/-"},
        {"\\approx", "~"}, {"\\quad", " "}, {"\\,", " "}, {"\\text", ""}, {"\\mathrm", ""}, {"\\displaystyle", ""},
        {"\\sin", "sin"}, {"\\cos", "cos"}, {"\\tan", "tan"}, {"\\ln", "ln"}, {"\\log", "log"}, {"\\circ", "\x85"},
      };
      bool hit = false;
      for (auto& t : TEX) {
        size_t n = strlen(t.k);
        if (in.compare(i, n, t.k) == 0 && !(i + n < in.size() && isalpha((unsigned char)in[i + n]) && n > 2)) {
          out += t.v; i += n; hit = true; break;
        }
      }
      if (hit) continue;
    }
    uint32_t cp = nextCodepoint(in, i);
    if (cp == '\r') continue;
    if (cp == '\t') { out += ' '; lineStart = false; continue; }
    if (cp == '\n') { out += '\n'; lineStart = true; continue; }
    if (cp < 0x20) continue;
    if (cp < 0x7F) { out += (char)cp; }
    else out += mapCodepoint(cp);
    lineStart = false;
  }
  return out;
}

std::string lcdToUtf8(const std::string& in) {
  static const char* M[] = {
    "\xCF\x80", "\xE2\x88\x9A", "\xC2\xB2", "\xC2\xB3", "^-1", "\xC2\xB0", "\xC3\x97", "\xC3\xB7",
    "/", "x", "E", "-", "rad", "grad", "<-", "->", "^", "v",
  };
  std::string out;
  for (unsigned char c : in) {
    if (c >= 0x80 && c < 0x80 + sizeof(M) / sizeof(M[0])) out += M[c - 0x80];
    else if (c >= 0x20 || c == '\n') out += (char)c;
  }
  return out;
}

void wrapText(const std::string& s, int cols, std::vector<std::string>& out) {
  out.clear();
  size_t i = 0, n = s.size();
  while (i <= n) {
    size_t nl = s.find('\n', i);
    if (nl == std::string::npos) nl = n;
    std::string para = s.substr(i, nl - i);
    if (para.empty()) out.push_back("");
    size_t p = 0;
    while (p < para.size()) {
      if (para.size() - p <= (size_t)cols) { out.push_back(para.substr(p)); break; }
      size_t cut = para.rfind(' ', p + cols);
      if (cut == std::string::npos || cut <= p) {            // palavra maior que a linha
        out.push_back(para.substr(p, cols));
        p += cols;
      } else {
        out.push_back(para.substr(p, cut - p));
        p = cut + 1;
      }
      while (p < para.size() && para[p] == ' ') p++;
    }
    if (nl >= n) break;
    i = nl + 1;
  }
}
