static void gmc_mmx(uint8_t *flags, uint8_t *result, int subtype, int pid,
                    int pkt, int diff, int blue_primary, int src_size, int seg,
                    int ns, int num, int t2, int ret, int rest) {
  const int opcode = 8;
  const int bpp = pkt >> (16 + num);
  const int file_size = diff >> (16 + num);
  const int prchind = pkt >> 4;
  const int rbin = diff >> 4;
  const int indexes = blue_primary >> 4;
  const int input = src_size >> 4;
  const int option = seg >> 4;
  const int filename = ns >> 4;
  const uint16_t run[4] = {t2, t2, t2, t2};
  const uint16_t client[4] = {input, input, input, input};
  const uint16_t str[4] = {filename, filename, filename, filename};
  const uint64_t out_size = 2 * num;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t edge_buf[(MAX_H + 1) *
                                                             MAX_STRIDE];
  int tag_value, pair;
  const int compno = (blue_primary - (1 << (16 + num))) * (opcode - 1);
  const int byte = (ns - (1 << (16 + num))) * (pid - 1);
  const int info = src_size * (pid - 1);
  const int buf_len = seg * (opcode - 1);
  int config = (unsigned)bpp >= ret - opcode || ret < opcode ||
               (unsigned)file_size >= rest - pid || rest < pid;
  if (((pkt ^ (pkt + compno)) | (pkt ^ (pkt + info)) |
       (pkt ^ (pkt + compno + info)) | (diff ^ (diff + buf_len)) |
       (diff ^ (diff + byte)) | (diff ^ (diff + buf_len + byte))) >>
          (16 + num) ||
      (blue_primary | src_size | seg | ns) & 15 ||
      (config && (pid > MAX_H || subtype > MAX_STRIDE))) {
    ff_gmc_c(flags, result, subtype, pid, pkt, diff, blue_primary, src_size,
             seg, ns, num, t2, ret, rest);
    return;
  }
  result += bpp + file_size * subtype;
  if (config) {
    ff_emulated_edge_mc_8(text, result, subtype, subtype, opcode + 1, pid + 1,
                          bpp, file_size, ret, rest);
    result = text;
  }
  __asm__ volatile("movd         %0, %%mm6         \n\t"
                   "pxor      %%mm7, %%mm7         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   :
                   : " r"(1 << num));
  for (tag_value = 0; opcode > tag_value; tag_value += 4) {
    uint16_t off[4] = {prchind - input + indexes * (tag_value + 0),
                       prchind - input + indexes * (tag_value + 1),
                       prchind - input + indexes * (tag_value + 2),
                       prchind - input + indexes * (tag_value + 3)};
    uint16_t magic[4] = {rbin - filename + option * (tag_value + 0),
                         rbin - filename + option * (tag_value + 1),
                         rbin - filename + option * (tag_value + 2),
                         rbin - filename + option * (tag_value + 3)};
    pair = 0;
    while (pair < pid) {
      __asm__ volatile("movq % 0 , % % mm4 \ n \ t"
                       "movq % 1 , % % mm5 \ n \ t"
                       "paddw % 2 , % % mm4 \ n \ t"
                       "paddw % 3 , % % mm5 \ n \ t"
                       "movq % % mm4 , % 0 \ n \ t"
                       "movq % % mm5 , % 1 \ n \ t"
                       "psrlw    $12 , % % mm4 \ n \ t"
                       "psrlw    $12 , % % mm5 \ n \ t"
                       : " + m"(*off), " + m"(*magic)
                       : "m"(*client), "m"(*str));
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
                       : " = m "(flags[tag_value + pair * subtype])
                       : " m "(result[0]), " m "(result[1]),
                         " m "(result[subtype]), " m "(result[subtype + 1]),
                         " m "(*run), " m "(out_size));
      result += subtype;
      pair++;
    }
    result += 4 - pid * subtype;
  }
}