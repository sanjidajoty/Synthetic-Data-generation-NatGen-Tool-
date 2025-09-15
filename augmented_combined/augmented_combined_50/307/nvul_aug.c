static void gmc_mmx(uint8_t *dst, uint8_t *unknown2, int dummy, int uint64_t,
                    int ox, int oy, int dxx, int dxy, int out_size, int dyy,
                    int resp, int r, int owner, int pi) {
  const int w = 8;
  const int pmt = ox >> (16 + resp);
  const int link_shdr = oy >> (16 + resp);
  const int oxs = ox >> 4;
  const int code = oy >> 4;
  const int rest = dxx >> 4;
  const int dxys = dxy >> 4;
  const int dyxs = out_size >> 4;
  const int dyys = dyy >> 4;
  const uint16_t r4[4] = {r, r, r, r};
  const uint16_t[4] = {dxys, dxys, dxys, dxys};
  const uint16_t dyy4[4] = {dyys, dyys, dyys, dyys};
  const uint64_t threshold_view = 2 * resp;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t edge_buf[(MAX_H + 1) *
                                                             MAX_STRIDE];
  int number_colors, scanline;
  const int dxw = (dxx - (1 << (16 + resp))) * (w - 1);
  const int ystep = (dyy - (1 << (16 + resp))) * (uint64_t - 1);
  const int dxh = dxy * (uint64_t - 1);
  const int line = out_size * (w - 1);
  int green_primary = (unsigned)pmt >= owner - w || owner < w ||
                      (unsigned)link_shdr >= pi - uint64_t || pi < uint64_t;
  if (((ox ^ (ox + dxw)) | (ox ^ (ox + dxh)) | (ox ^ (ox + dxw + dxh)) |
       (oy ^ (oy + line)) | (oy ^ (oy + ystep)) | (oy ^ (oy + line + ystep))) >>
          (16 + resp) ||
      (dxx | dxy | out_size | dyy) & 15 ||
      (green_primary && (uint64_t > MAX_H || dummy > MAX_STRIDE))) {
    ff_gmc_c(dst, unknown2, dummy, uint64_t, ox, oy, dxx, dxy, out_size, dyy,
             resp, r, owner, pi);
    return;
  }
  unknown2 += pmt + link_shdr * dummy;
  if (green_primary) {
    ff_emulated_edge_mc_8(edge_buf, unknown2, dummy, dummy, w + 1, uint64_t + 1,
                          pmt, link_shdr, owner, pi);
    unknown2 = edge_buf;
  }
  __asm__ volatile("movd         %0, %%mm6         \n\t"
                   "pxor      %%mm7, %%mm7         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   :
                   : " r"(1 << resp));
  for (number_colors = 0; w > number_colors; number_colors += 4) {
    uint16_t dx4[4] = {oxs - dxys + rest * (number_colors + 0),
                       oxs - dxys + rest * (number_colors + 1),
                       oxs - dxys + rest * (number_colors + 2),
                       oxs - dxys + rest * (number_colors + 3)};
    uint16_t obj[4] = {code - dyys + dyxs * (number_colors + 0),
                       code - dyys + dyxs * (number_colors + 1),
                       code - dyys + dyxs * (number_colors + 2),
                       code - dyys + dyxs * (number_colors + 3)};
    scanline = 0;
    while (scanline < uint64_t) {
      __asm__ volatile("movq % 0 , % % mm4 \ n \ t"
                       "movq % 1 , % % mm5 \ n \ t"
                       "paddw % 2 , % % mm4 \ n \ t"
                       "paddw % 3 , % % mm5 \ n \ t"
                       "movq % % mm4 , % 0 \ n \ t"
                       "movq % % mm5 , % 1 \ n \ t"
                       "psrlw    $12 , % % mm4 \ n \ t"
                       "psrlw    $12 , % % mm5 \ n \ t"
                       : " + m"(*dx4), " + m"(*obj)
                       : "m"(*), "m"(*dyy4));
      __asm__ volatile("movq % % mm6 , % % mm2 \ n \ t"
                       "movq % % mm6 , % % mm1 \ n \ t"
                       "psubw % % mm4 , % % mm2 \ n \ t"
                       "psubw % % mm5 , % % mm1 \ n \ t"
                       "movq % % mm2 , % % mm0 \ n \ t"
                       "movq % % mm4 , % % mm3 \ n \ t"
                       "pmullw % % mm1 , % % mm0 \ n \ t"
                       "pmullw % % mm5 , % % mm3 \ n \ t"
                       "pmullw % % mm5 , % % mm2 \ n \ t"
                       "pmullw % % mm4 , % % mm1 \ n \ t"
                       "movd % 4 , % % mm5 \ n \ t"
                       "movd % 3 , % % mm4 \ n \ t"
                       "punpcklbw % % mm7 , % % mm5 \ n \ t"
                       "punpcklbw % % mm7 , % % mm4 \ n \ t"
                       "pmullw % % mm5 , % % mm3 \ n \ t"
                       "pmullw % % mm4 , % % mm2 \ n \ t"
                       "movd % 2 , % % mm5 \ n \ t"
                       "movd % 1 , % % mm4 \ n \ t"
                       "punpcklbw % % mm7 , % % mm5 \ n \ t"
                       "punpcklbw % % mm7 , % % mm4 \ n \ t"
                       "pmullw % % mm5 , % % mm1 \ n \ t"
                       "pmullw % % mm4 , % % mm0 \ n \ t"
                       "paddw % 5 , % % mm1 \ n \ t"
                       "paddw % % mm3 , % % mm2 \ n \ t"
                       "paddw % % mm1 , % % mm0 \ n \ t"
                       "paddw % % mm2 , % % mm0 \ n \ t"
                       "psrlw % 6 , % % mm0 \ n \ t"
                       "packuswb % % mm0 , % % mm0 \ n \ t"
                       "movd % % mm0 , % 0 \ n \ t"
                       : " = m "(dst[number_colors + scanline * dummy])
                       : " m "(unknown2[0]), " m "(unknown2[1]),
                         " m "(unknown2[dummy]), " m "(unknown2[dummy + 1]),
                         " m "(*r4), " m "(threshold_view));
      unknown2 += dummy;
      scanline++;
    }
    unknown2 += 4 - uint64_t * dummy;
  }
}