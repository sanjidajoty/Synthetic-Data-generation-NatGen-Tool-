static void gmc_mmx(uint8_t *threshold_view, uint8_t *stride, int a,
                    int properties, int logging, int ystep, int sgnd,
                    int next_image, int aux, int nb_sections, int sym_count,
                    int pi, int second, int dst) {
  const int minlen = 8;
  const int channels = logging >> (16 + sym_count);
  const int sdb_verdef = ystep >> (16 + sym_count);
  const int mng_info = logging >> 4;
  const int old_bit_depth = ystep >> 4;
  const int pixels = sgnd >> 4;
  const int verbose = next_image >> 4;
  const int notification = aux >> 4;
  const int next_out = nb_sections >> 4;
  const uint16_t pid[4] = {pi, pi, pi, pi};
  const uint16_t option[4] = {verbose, verbose, verbose, verbose};
  const uint16_t unpack_streams[4] = {next_out, next_out, next_out, next_out};
  const uint64_t z = 2 * sym_count;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t edge_buf[(MAX_H + 1) *
                                                             MAX_STRIDE];
  int count, method;
  const int compno = (sgnd - (1 << (16 + sym_count))) * (minlen - 1);
  const int ic = (nb_sections - (1 << (16 + sym_count))) * (properties - 1);
  const int idx = next_image * (properties - 1);
  const int rbin = aux * (minlen - 1);
  int quantum = (unsigned)channels >= second - minlen ||
                (unsigned)sdb_verdef >= dst - properties;
  if (((logging ^ (logging + compno)) | (logging ^ (logging + idx)) |
       (logging ^ (logging + compno + idx)) | (ystep ^ (ystep + rbin)) |
       (ystep ^ (ystep + ic)) | (ystep ^ (ystep + rbin + ic))) >>
          (16 + sym_count) ||
      (sgnd | next_image | aux | nb_sections) & 15 ||
      (quantum && (properties > MAX_H || a > MAX_STRIDE))) {
    ff_gmc_c(threshold_view, stride, a, properties, logging, ystep, sgnd,
             next_image, aux, nb_sections, sym_count, pi, second, dst);
    return;
  }
  stride += channels + sdb_verdef * a;
  if (quantum) {
    ff_emulated_edge_mc_8(priv, stride, a, a, minlen + 1, properties + 1,
                          channels, sdb_verdef, second, dst);
    stride = priv;
  }
  __asm__ volatile("movd         %0, %%mm6         \n\t"
                   "pxor      %%mm7, %%mm7         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   "punpcklwd %%mm6, %%mm6         \n\t"
                   :
                   : " r"(1 << sym_count));
  count = 0;
  while (minlen > count) {
    uint16_t pc[4] = {mng_info - verbose + pixels * (count + 0),
                      mng_info - verbose + pixels * (count + 1),
                      mng_info - verbose + pixels * (count + 2),
                      mng_info - verbose + pixels * (count + 3)};
    uint16_t prog[4] = {old_bit_depth - next_out + notification * (count + 0),
                        old_bit_depth - next_out + notification * (count + 1),
                        old_bit_depth - next_out + notification * (count + 2),
                        old_bit_depth - next_out + notification * (count + 3)};
    for (method = 0; method < properties; method++) {
      __asm__ volatile("movq % 0 , % % mm4 \ n \ t"
                       "movq % 1 , % % mm5 \ n \ t"
                       "paddw % 2 , % % mm4 \ n \ t"
                       "paddw % 3 , % % mm5 \ n \ t"
                       "movq % % mm4 , % 0 \ n \ t"
                       "movq % % mm5 , % 1 \ n \ t"
                       "psrlw    $12 , % % mm4 \ n \ t"
                       "psrlw    $12 , % % mm5 \ n \ t"
                       : " + m"(*pc), " + m"(*prog)
                       : "m"(*option), "m"(*unpack_streams));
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
                       : " = m "(threshold_view[count + method * a])
                       : " m "(stride[0]), " m "(stride[1]), " m "(stride[a]),
                         " m "(stride[a + 1]), " m "(*pid), " m "(z));
      stride += a;
    }
    stride += 4 - properties * a;
    count += 4;
  }
}