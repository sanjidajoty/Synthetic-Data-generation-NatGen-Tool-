static void gmc_mmx(uint8_t *p_manager, uint8_t *src, int prec, int profile,
                    int ox, int oy, int key, int stack, int dyx, int dyy,
                    int shift, int r, int min, int dst) {
  const int prclyrno = 8;
  const int prog = ox >> (16 + shift);
  const int iy = oy >> (16 + shift);
  const int sin_family = ox >> 4;
  const int oys = oy >> 4;
  const int dxxs = key >> 4;
  const int dxys = stack >> 4;
  const int group = dyx >> 4;
  const int dyys = dyy >> 4;
  const uint16_t r4[4] = {r, r, r, r};
  const uint16_t gb[4] = {dxys, dxys, dxys, dxys};
  const uint16_t z2[4] = {dyys, dyys, dyys, dyys};
  const uint64_t shift2 = 2 * shift;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t edge_buf[(MAX_H + 1) *
                                                             MAX_STRIDE];
  int infile, h;
  const int dxw = (key - (1 << (16 + shift))) * (prclyrno - 1);
  const int dyh = (dyy - (1 << (16 + shift))) * (profile - 1);
  const int k = stack * (profile - 1);
  const int dyw = dyx * (prclyrno - 1);
  int need_emu =
      (unsigned)prog >= min - prclyrno || (unsigned)iy >= dst - profile;
  if (((ox ^ (ox + dxw)) | (ox ^ (ox + k)) | (ox ^ (ox + dxw + k)) |
       (oy ^ (oy + dyw)) | (oy ^ (oy + dyh)) | (oy ^ (oy + dyw + dyh))) >>
          (16 + shift) ||
      (key | stack | dyx | dyy) & 15 ||
      (need_emu && (profile > MAX_H || prec > MAX_STRIDE))) {
    ff_gmc_c(p_manager, src, prec, profile, ox, oy, key, stack, dyx, dyy, shift,
             r, min, dst);
    return;
  }
  src += prog + iy * prec;
  if (need_emu) {
    ff_emulated_edge_mc_8(addr, src, prec, prec, prclyrno + 1, profile + 1,
                          prog, iy, min, dst);
    src = addr;
  }
  __asm__ volatile("movd         %0, %%mm6         \n\t"
                   "pxor      %%mm7, %%mm7         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   :
                   : " r"(1 << shift));
  infile = 0;
  while (prclyrno > infile) {
    uint16_t row[4] = {sin_family - dxys + dxxs * (infile + 0),
                       sin_family - dxys + dxxs * (infile + 1),
                       sin_family - dxys + dxxs * (infile + 2),
                       sin_family - dxys + dxxs * (infile + 3)};
    uint16_t index[4] = {
        oys - dyys + group * (infile + 0), oys - dyys + group * (infile + 1),
        oys - dyys + group * (infile + 2), oys - dyys + group * (infile + 3)};
    for (h = 0; h < profile; h++) {
      __asm__ volatile("movq % 0 , % % mm4 \ n \ t"
                       "movq % 1 , % % mm5 \ n \ t"
                       "paddw % 2 , % % mm4 \ n \ t"
                       "paddw % 3 , % % mm5 \ n \ t"
                       "movq % % mm4 , % 0 \ n \ t"
                       "movq % % mm5 , % 1 \ n \ t"
                       "psrlw    $12 , % % mm4 \ n \ t"
                       "psrlw    $12 , % % mm5 \ n \ t"
                       : " + m"(*row), " + m"(*index)
                       : "m"(*gb), "m"(*z2));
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
                       : " = m "(p_manager[infile + h * prec])
                       : " m "(src[0]), " m "(src[1]), " m "(src[prec]),
                         " m "(src[prec + 1]), " m "(*r4), " m "(shift2));
      src += prec;
    }
    src += 4 - profile * prec;
    infile += 4;
  }
}