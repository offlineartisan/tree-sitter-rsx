#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <string>
#include <vector>

#include "tag.h"
#include "tree_sitter/parser.h"
#include "tree_sitter_rsx_rattle.h"

extern "C" {
void *tree_sitter_rsx_external_scanner_create(void);
void tree_sitter_rsx_external_scanner_destroy(void *payload);
unsigned tree_sitter_rsx_external_scanner_serialize(void *payload, char *buffer);
void tree_sitter_rsx_external_scanner_deserialize(void *payload, const char *buffer, unsigned length);
bool tree_sitter_rsx_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols);
}

static const uint64_t FFI_TAG_KEYS[123] = {
  0x0000000000000041ULL, 0x0000000000000042ULL, 0x0000000000000049ULL,
  0x0000000000000050ULL, 0x0000000000000051ULL, 0x0000000000000053ULL,
  0x0000000000000055ULL, 0x0000000000004252ULL, 0x0000000000004444ULL,
  0x000000000000444cULL, 0x0000000000004454ULL, 0x000000000000454dULL,
  0x0000000000004831ULL, 0x0000000000004832ULL, 0x0000000000004833ULL,
  0x0000000000004834ULL, 0x0000000000004835ULL, 0x0000000000004836ULL,
  0x0000000000004852ULL, 0x0000000000004c49ULL, 0x0000000000004f4cULL,
  0x0000000000005242ULL, 0x0000000000005250ULL, 0x0000000000005254ULL,
  0x0000000000005444ULL, 0x0000000000005448ULL, 0x0000000000005452ULL,
  0x000000000000554cULL, 0x0000000000424449ULL, 0x000000000042444fULL,
  0x0000000000434f4cULL, 0x000000000044454cULL, 0x000000000044464eULL,
  0x0000000000444956ULL, 0x0000000000494d47ULL, 0x0000000000494e53ULL,
  0x00000000004b4244ULL, 0x00000000004d4150ULL, 0x00000000004e4156ULL,
  0x0000000000505245ULL, 0x0000000000525443ULL, 0x0000000000535542ULL,
  0x0000000000535550ULL, 0x0000000000535647ULL, 0x0000000000564152ULL,
  0x0000000000574252ULL, 0x0000000041424252ULL, 0x0000000041524541ULL,
  0x0000000042415345ULL, 0x00000000424f4459ULL, 0x0000000043495445ULL,
  0x00000000434f4445ULL, 0x0000000044415441ULL, 0x00000000464f524dULL,
  0x0000000048454144ULL, 0x0000000048544d4cULL, 0x000000004c494e4bULL,
  0x000000004d41494eULL, 0x000000004d41524bULL, 0x000000004d415448ULL,
  0x000000004d454e55ULL, 0x000000004d455441ULL, 0x0000000052554259ULL,
  0x0000000053414d50ULL, 0x00000000534c4f54ULL, 0x000000005350414eULL,
  0x0000000054494d45ULL, 0x0000004153494445ULL, 0x000000415544494fULL,
  0x000000454d424544ULL, 0x0000004652414d45ULL, 0x000000494d414745ULL,
  0x000000494e505554ULL, 0x0000004c4142454cULL, 0x0000004d45544552ULL,
  0x000000504152414dULL, 0x000000534d414c4cULL, 0x0000005354594c45ULL,
  0x0000005441424c45ULL, 0x00000054424f4459ULL, 0x00000054464f4f54ULL,
  0x0000005448454144ULL, 0x0000005449544c45ULL, 0x000000545241434bULL,
  0x000000564944454fULL, 0x0000425554544f4eULL, 0x000043414e564153ULL,
  0x00004449414c4f47ULL, 0x0000464947555245ULL, 0x0000464f4f544552ULL,
  0x0000484541444552ULL, 0x00004847524f5550ULL, 0x0000494652414d45ULL,
  0x00004b455947454eULL, 0x00004c4547454e44ULL, 0x00004e4558544944ULL,
  0x00004f424a454354ULL, 0x00004f5054494f4eULL, 0x00004f5554505554ULL,
  0x0000534352495054ULL, 0x000053454c454354ULL, 0x0000534f55524345ULL,
  0x00005354524f4e47ULL, 0x0041444452455353ULL, 0x0041525449434c45ULL,
  0x004247534f554e44ULL, 0x0043415054494f4eULL, 0x00434f4d4d414e44ULL,
  0x0044455441494c53ULL, 0x004953494e444558ULL, 0x0050494354555245ULL,
  0x0053454354494f4eULL, 0x0053554d4d415259ULL, 0x42415345464f4e54ULL,
  0x434f4c47524f5550ULL, 0x444154414c495354ULL, 0x4649454c44534554ULL,
  0x4d454e554954454dULL, 0x4e4f534352495054ULL, 0x4f505447524f5550ULL,
  0x50524f4752455353ULL, 0x54454d504c415445ULL, 0x5445585441524541ULL,
};

static const uint8_t FFI_TAG_VALS[123] = {
  A, B, I, P, Q, S, U,
  BR, DD, DL, DT, EM, H1, H2, H3, H4, H5, H6, HR, LI, OL, RB, RP, RT, TD, TH, TR, UL,
  BDI, BDO, COL, DEL, DFN, DIV, IMG, INS, KBD, MAP, NAV, PRE, RTC, SUB, SUP, SVG, VAR, WBR,
  ABBR, AREA, BASE, BODY, CITE, CODE, DATA, FORM, HEAD, HTML, LINK, MAIN, MARK, MATH, MENU, META, RUBY, SAMP, SLOT, SPAN, TIME,
  ASIDE, AUDIO, EMBED, FRAME, IMAGE, INPUT, LABEL, METER, PARAM, SMALL, STYLE, TABLE, TBODY, TFOOT, THEAD, TITLE, TRACK, VIDEO,
  BUTTON, CANVAS, DIALOG, FIGURE, FOOTER, HEADER, HGROUP, IFRAME, KEYGEN, LEGEND, NEXTID, OBJECT, OPTION, OUTPUT, SCRIPT, SELECT, SOURCE, STRONG,
  ADDRESS, ARTICLE, BGSOUND, CAPTION, COMMAND, DETAILS, ISINDEX, PICTURE, SECTION, SUMMARY,
  BASEFONT, COLGROUP, DATALIST, FIELDSET, MENUITEM, NOSCRIPT, OPTGROUP, PROGRESS, TEMPLATE, TEXTAREA,
};

static const uint8_t FFI_TAG_OFFSETS[10] = {0, 0, 7, 28, 46, 67, 85, 103, 113, 123};

static uint8_t rattle_tag_lookup(const std::string &name, bool use_opt) {
  size_t len = name.size();
  if (len == 0 || len == 9 || len > 10) return CUSTOM;
  if (len == 10) {
    if (std::memcmp(name.data(), "BLOCKQUOTE", 10) == 0) return BLOCKQUOTE;
    if (std::memcmp(name.data(), "FIGCAPTION", 10) == 0) return FIGCAPTION;
    return CUSTOM;
  }
  const uint8_t *bs = reinterpret_cast<const uint8_t *>(name.data());
  uint64_t k = use_opt
    ? ts_rsx_rattle_pack_u64_be_opt(bs, len)
    : ts_rsx_rattle_pack_u64_be_base(bs, len);
  size_t lo = FFI_TAG_OFFSETS[len];
  size_t hi = FFI_TAG_OFFSETS[len + 1];
  return use_opt
    ? ts_rsx_rattle_lookup_u64_range_opt(FFI_TAG_KEYS, 123, FFI_TAG_VALS, 123, lo, hi, k, CUSTOM)
    : ts_rsx_rattle_lookup_u64_range_base(FFI_TAG_KEYS, 123, FFI_TAG_VALS, 123, lo, hi, k, CUSTOM);
}

int main() {
  // 1. Exhaustive can_contain parity over all 127 x 127 TagType pairs
  for (int p = 0; p < 127; p++) {
    Tag parent(static_cast<TagType>(p), std::string());
    for (int c = 0; c < 127; c++) {
      Tag child(static_cast<TagType>(c), std::string());
      uint8_t want = parent.can_contain(child) ? 1 : 0;
      uint8_t base = ts_rsx_rattle_can_contain_base(static_cast<uint8_t>(p), static_cast<uint8_t>(c));
      uint8_t opt = ts_rsx_rattle_can_contain_opt(static_cast<uint8_t>(p), static_cast<uint8_t>(c));
      if (want != base || want != opt) {
        std::fprintf(stderr, "FAIL can_contain(%d, %d): cpp=%u base=%u opt=%u\n", p, c, want, base, opt);
        return 1;
      }
    }
  }

  // 2. Exhaustive ascii_tag_upper parity over all 128 ASCII code points
  for (uint32_t c = 0; c < 128; c++) {
    uint32_t want = (std::iswalnum(c) || c == '-' || c == ':') ? static_cast<uint32_t>(std::towupper(c)) : 0;
    uint32_t base = ts_rsx_rattle_ascii_tag_upper_base(c);
    uint32_t opt = ts_rsx_rattle_ascii_tag_upper_opt(c);
    if (want != base || want != opt) {
      std::fprintf(stderr, "FAIL ascii_tag_upper(%u): cpp=%u base=%u opt=%u\n", c, want, base, opt);
      return 1;
    }
  }

  // 3. Exhaustive tag lookup parity over all 125 known HTML tags + boundary misses
  const char *all_names[] = {
    "AREA","BASE","BASEFONT","BGSOUND","BR","COL","COMMAND","EMBED","FRAME","HR",
    "IMAGE","IMG","INPUT","ISINDEX","KEYGEN","LINK","MENUITEM","META","NEXTID","PARAM",
    "SOURCE","TRACK","WBR","A","ABBR","ADDRESS","ARTICLE","ASIDE","AUDIO","B",
    "BDI","BDO","BLOCKQUOTE","BODY","BUTTON","CANVAS","CAPTION","CITE","CODE","COLGROUP",
    "DATA","DATALIST","DD","DEL","DETAILS","DFN","DIALOG","DIV","DL","DT",
    "EM","FIELDSET","FIGCAPTION","FIGURE","FOOTER","FORM","H1","H2","H3","H4",
    "H5","H6","HEAD","HEADER","HGROUP","HTML","I","IFRAME","INS","KBD",
    "LABEL","LEGEND","LI","MAIN","MAP","MARK","MATH","MENU","METER","NAV",
    "NOSCRIPT","OBJECT","OL","OPTGROUP","OPTION","OUTPUT","P","PICTURE","PRE","PROGRESS",
    "Q","RB","RP","RT","RTC","RUBY","S","SAMP","SCRIPT","SECTION",
    "SELECT","SLOT","SMALL","SPAN","STRONG","STYLE","SUB","SUMMARY","SUP","SVG",
    "TABLE","TBODY","TD","TEMPLATE","TEXTAREA","TFOOT","TH","THEAD","TIME","TITLE",
    "TR","U","UL","VAR","VIDEO",
    // Misses / boundary / custom tags:
    "","@","C","Z","AA","ZZ","DIVV","SPAN1","SCRIPT2","BLOCKQUOTF","FIGCAPTIOA",
    "MYCOMPONENT","CUSTOM-TAG","SVG:PATH","NINECHARS","ELEVENCHARS"
  };
  for (const char *s : all_names) {
    std::string name(s);
    Tag cpp = Tag::for_name(name);
    uint8_t base = rattle_tag_lookup(name, false);
    uint8_t opt = rattle_tag_lookup(name, true);
    if (static_cast<uint8_t>(cpp.type) != base || static_cast<uint8_t>(cpp.type) != opt) {
      std::fprintf(stderr, "FAIL tag_lookup(%s): cpp=%u base=%u opt=%u\n",
                   s, static_cast<unsigned>(cpp.type), base, opt);
      return 1;
    }
  }

  std::printf("PASS: tree-sitter-rsx FFI parity (16129 can_contain + 128 ascii + %zu tag lookups, 0 diffs)\n",
              sizeof(all_names) / sizeof(all_names[0]));
  return 0;
}
