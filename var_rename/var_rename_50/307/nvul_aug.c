static void gmc_mmx(uint8_t *ystep, uint8_t *proc, int vda_next, int h, int ox,
                    int oy, int nb, int col, int dyx, int unknown1, int rpx,
                    int total_len, int uc, int zalloc) {
  const int w = 8;
  const int ix = ox >> (16 + rpx);
  const int tmp = oy >> (16 + rpx);
  const int ii = ox >> 4;
  const int oys = oy >> 4;
  const int dxxs = nb >> 4;
  const int uint32_t = col >> 4;
  const int dyxs = dyx >> 4;
  const int af = unknown1 >> 4;
  const uint16_t pid[4] = {total_len, total_len, total_len, total_len};
  const uint16_t dxy4[4] = {uint32_t, uint32_t, uint32_t, uint32_t};
  const uint16_t x0[4] = {af, af, af, af};
  const uint64_t shift2 = 2 * rpx;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t edge_buf[(MAX_H + 1) *
                                                             MAX_STRIDE];
  int x, nbytes;
  const int dxw = (nb - (1 << (16 + rpx))) * (w - 1);
  const int scanline = (unknown1 - (1 << (16 + rpx))) * (h - 1);
  const int dxh = col * (h - 1);
  const int dyw = dyx * (w - 1);
  int need_emu = (unsigned)ix >= uc - w || uc < w ||
                 (unsigned)tmp >= zalloc - h || zalloc < h; if ( // non-constant fullpel offset (3% of blocks) ( ( ox ^ ( ox + dxw ) ) | ( ox ^ ( ox + dxh ) ) | ( ox ^ ( ox + dxw + dxh ) ) | ( oy ^ ( oy + dyw ) ) | ( oy ^ ( oy + scanline ) ) | ( oy ^ ( oy + dyw + scanline ) ) ) >> ( 16 + rpx ) || // uses more than 16 bits of subpel mv (only at huge resolution) ( nb | col | dyx | unknown1 ) & 15 || ( need_emu && ( h > MAX_H || vda_next > MAX_STRIDE ) ) ) { // FIXME could still use mmx for some of the rows ff_gmc_c ( ystep , proc , vda_next , h , ox , oy , nb , col , dyx , unknown1 , rpx , total_len , uc , zalloc ) ; return ; } proc += ix + tmp * vda_next ; if ( need_emu ) { ff_emulated_edge_mc_8 ( edge_buf , proc , vda_next , vda_next , w + 1 , h + 1 , ix , tmp , uc , zalloc ) ; proc = edge_buf ; } __asm__ volatile ( "movd         %0, %%mm6         \n\t" "pxor      %%mm7, %%mm7         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" : : "r" ( 1 << rpx ) ) ; for ( x = 0 ; x < w ; x += 4 ) { uint16_t runes [ 4 ] = { ii - uint32_t + dxxs * ( x + 0 ) , ii - uint32_t + dxxs * ( x + 1 ) , ii - uint32_t + dxxs * ( x + 2 ) , ii - uint32_t + dxxs * ( x + 3 ) } ; uint16_t dy4 [ 4 ] = { oys - af + dyxs * ( x + 0 ) , oys - af + dyxs * ( x + 1 ) , oys - af + dyxs * ( x + 2 ) , oys - af + dyxs * ( x + 3 ) } ; for ( nbytes = 0 ; nbytes < h ; nbytes ++ ) { __asm__ volatile ( "movq      %0, %%mm4    \n\t" "movq      %1, %%mm5    \n\t" "paddw     %2, %%mm4    \n\t" "paddw     %3, %%mm5    \n\t" "movq   %%mm4, %0       \n\t" "movq   %%mm5, %1       \n\t" "psrlw    $12, %%mm4    \n\t" "psrlw    $12, %%mm5    \n\t" : "+m" ( * runes ) , "+m" ( * dy4 ) : "m" ( * dxy4 ) , "m" ( * x0 ) ) ; __asm__ volatile ( "movq      %%mm6, %%mm2 \n\t" "movq      %%mm6, %%mm1 \n\t" "psubw     %%mm4, %%mm2 \n\t" "psubw     %%mm5, %%mm1 \n\t" "movq      %%mm2, %%mm0 \n\t" "movq      %%mm4, %%mm3 \n\t" "pmullw    %%mm1, %%mm0 \n\t" // (s - dx) * (s - dy) "pmullw    %%mm5, %%mm3 \n\t" // dx * dy "pmullw    %%mm5, %%mm2 \n\t" // (s - dx) * dy "pmullw    %%mm4, %%mm1 \n\t" // dx * (s - dy) "movd         %4, %%mm5 \n\t" "movd         %3, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm3 \n\t" // src[1, 1] * dx * dy "pmullw    %%mm4, %%mm2 \n\t" // src[0, 1] * (s - dx) * dy "movd         %2, %%mm5 \n\t" "movd         %1, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm1 \n\t" // src[1, 0] * dx * (s - dy) "pmullw    %%mm4, %%mm0 \n\t" // src[0, 0] * (s - dx) * (s - dy) "paddw        %5, %%mm1 \n\t" "paddw     %%mm3, %%mm2 \n\t" "paddw     %%mm1, %%mm0 \n\t" "paddw     %%mm2, %%mm0 \n\t" "psrlw        %6, %%mm0 \n\t" "packuswb  %%mm0, %%mm0 \n\t" "movd      %%mm0, %0    \n\t" : "=m" ( ystep [ x + nbytes * vda_next ] ) : "m" ( proc [ 0 ] ) , "m" ( proc [ 1 ] ) , "m" ( proc [ vda_next ] ) , "m" ( proc [ vda_next + 1 ] ) , "m" ( * pid ) , "m" ( shift2 ) ) ; proc += vda_next ; } proc += 4 - h * vda_next ; } }