#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cwctype>
#include <string>
#include <vector>

#include "tag.h"
#include "tree_sitter_rsx_rattle.h"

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

static double now_ns() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1e9 + ts.tv_nsec;
}

static double median(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}

int main() {
  const char *workload[] = {
    "DIV","SPAN","P","UL","LI","A","H2","SECTION","HEADER","BUTTON",
    "TABLE","THEAD","TBODY","TR","TD","TH","INPUT","BR","IMG","FORM",
    "LABEL","SCRIPT","STYLE","BLOCKQUOTE","MYCOMPONENT","CUSTOMCHILD"
  };
  constexpr size_t NW = sizeof(workload) / sizeof(workload[0]);
  std::vector<std::string> wstrings;
  for (size_t i = 0; i < NW; i++) wstrings.emplace_back(workload[i]);

  constexpr int ROUNDS = 25;
  constexpr int ITERS = 4000;
  std::vector<double> t_cpp, t_rbase, t_ropt;
  volatile uint64_t sink = 0;

  for (int r = -3; r < ROUNDS; r++) {
    // Arm 1: C++ Tag::for_name + Tag::can_contain
    {
      double t0 = now_ns();
      uint64_t acc = 0;
      Tag parent_p(P, std::string());
      for (int it = 0; it < ITERS; it++) {
        for (size_t i = 0; i < NW; i++) {
          Tag t = Tag::for_name(wstrings[i]);
          acc += static_cast<uint64_t>(t.type) + (parent_p.can_contain(t) ? 1 : 0);
        }
      }
      double dt = now_ns() - t0;
      sink += acc;
      if (r >= 0) t_cpp.push_back(dt / (ITERS * NW));
    }
    // Arm 2: Rattle base FFI
    {
      double t0 = now_ns();
      uint64_t acc = 0;
      for (int it = 0; it < ITERS; it++) {
        for (size_t i = 0; i < NW; i++) {
          size_t len = wstrings[i].size();
          uint8_t ty = CUSTOM;
          if (len >= 1 && len <= 8) {
            uint64_t k = ts_rsx_rattle_pack_u64_be_base(
                reinterpret_cast<const uint8_t *>(wstrings[i].data()), len);
            ty = ts_rsx_rattle_lookup_u64_range_base(
                FFI_TAG_KEYS, 123, FFI_TAG_VALS, 123, FFI_TAG_OFFSETS[len], FFI_TAG_OFFSETS[len + 1], k, CUSTOM);
          } else if (len == 10 && std::memcmp(wstrings[i].data(), "BLOCKQUOTE", 10) == 0) {
            ty = BLOCKQUOTE;
          }
          acc += ty + ts_rsx_rattle_can_contain_base(P, ty);
        }
      }
      double dt = now_ns() - t0;
      sink += acc;
      if (r >= 0) t_rbase.push_back(dt / (ITERS * NW));
    }
    // Arm 3: Rattle opt FFI
    {
      double t0 = now_ns();
      uint64_t acc = 0;
      for (int it = 0; it < ITERS; it++) {
        for (size_t i = 0; i < NW; i++) {
          size_t len = wstrings[i].size();
          uint8_t ty = CUSTOM;
          if (len >= 1 && len <= 8) {
            uint64_t k = ts_rsx_rattle_pack_u64_be_opt(
                reinterpret_cast<const uint8_t *>(wstrings[i].data()), len);
            ty = ts_rsx_rattle_lookup_u64_range_opt(
                FFI_TAG_KEYS, 123, FFI_TAG_VALS, 123, FFI_TAG_OFFSETS[len], FFI_TAG_OFFSETS[len + 1], k, CUSTOM);
          } else if (len == 10 && std::memcmp(wstrings[i].data(), "BLOCKQUOTE", 10) == 0) {
            ty = BLOCKQUOTE;
          }
          acc += ty + ts_rsx_rattle_can_contain_opt(P, ty);
        }
      }
      double dt = now_ns() - t0;
      sink += acc;
      if (r >= 0) t_ropt.push_back(dt / (ITERS * NW));
    }
  }

  double m_cpp = median(t_cpp);
  double m_rb = median(t_rbase);
  double m_ro = median(t_ropt);
  std::printf("C++ Tag::for_name+can_contain: %.2f ns/op\n", m_cpp);
  std::printf("rattle-base FFI:               %.2f ns/op (%.2fx vs C++)\n", m_rb, m_cpp / m_rb);
  std::printf("rattle-opt  FFI:               %.2f ns/op (%.2fx vs C++)\n", m_ro, m_cpp / m_ro);
  return 0;
}
