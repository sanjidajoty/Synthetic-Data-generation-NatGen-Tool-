static void gmc_mmx(uint8_t *aux, uint8_t *iter, int r, int noff, int ox,
                    int clone_info, int dxx, int dxy, int mid, int dyy,
                    int shift, int ci, int width, int height) {
  const int w = 8;
  const int mod = ox >> (16 + shift);
  const int iy = clone_info >> (16 + shift);
  const int oxs = ox >> 4;
  const int mrb = clone_info >> 4;
  const int dxxs = dxx >> 4;
  const int si = dxy >> 4;
  const int rotated_image = mid >> 4;
  const int avctx = dyy >> 4;
  const uint16_t plane[4] = {ci, ci, ci, ci};
  const uint16_t quantum_info[4] = {si, si, si, si};
  const uint16_t dyy4[4] = {avctx, avctx, avctx, avctx};
  const uint64_t shift2 = 2 * shift;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t edge_buf[(MAX_H + 1) *
                                                             MAX_STRIDE];
  int str_start, y;
  const int dxw = (dxx - (1 << (16 + shift))) * (w - 1);
  const int size_offset = (dyy - (1 << (16 + shift))) * (noff - 1);
  const int fmt = dxy * (noff - 1);
  const int dyw = mid * (w - 1);
  int vma = (unsigned)mod >= width - w || (unsigned)iy >= height - noff; if ( // non-constant fullpel offset (3% of blocks) ( ( ox ^ ( ox + dxw ) ) | ( ox ^ ( ox + fmt ) ) | ( ox ^ ( ox + dxw + fmt ) ) | ( clone_info ^ ( clone_info + dyw ) ) | ( clone_info ^ ( clone_info + size_offset ) ) | ( clone_info ^ ( clone_info + dyw + size_offset ) ) ) >> ( 16 + shift ) || // uses more than 16 bits of subpel mv (only at huge resolution) ( dxx | dxy | mid | dyy ) & 15 || ( vma && ( noff > MAX_H || r > MAX_STRIDE ) ) ) { // FIXME could still use mmx for some of the rows ff_gmc_c ( aux , iter , r , noff , ox , clone_info , dxx , dxy , mid , dyy , shift , ci , width , height ) ; return ; } iter += mod + iy * r ; if ( vma ) { ff_emulated_edge_mc_8 ( edge_buf , iter , r , r , w + 1 , noff + 1 , mod , iy , width , height ) ; iter = edge_buf ; } __asm__ volatile ( "movd         %0, %%mm6         \n\t" "pxor      %%mm7, %%mm7         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" : : "r" ( 1 << shift ) ) ; for ( str_start = 0 ; str_start < w ; str_start += 4 ) { uint16_t dx4 [ 4 ] = { oxs - si + dxxs * ( str_start + 0 ) , oxs - si + dxxs * ( str_start + 1 ) , oxs - si + dxxs * ( str_start + 2 ) , oxs - si + dxxs * ( str_start + 3 ) } ; uint16_t temp [ 4 ] = { mrb - avctx + rotated_image * ( str_start + 0 ) , mrb - avctx + rotated_image * ( str_start + 1 ) , mrb - avctx + rotated_image * ( str_start + 2 ) , mrb - avctx + rotated_image * ( str_start + 3 ) } ; for ( y = 0 ; y < noff ; y ++ ) { __asm__ volatile ( "movq      %0, %%mm4    \n\t" "movq      %1, %%mm5    \n\t" "paddw     %2, %%mm4    \n\t" "paddw     %3, %%mm5    \n\t" "movq   %%mm4, %0       \n\t" "movq   %%mm5, %1       \n\t" "psrlw    $12, %%mm4    \n\t" "psrlw    $12, %%mm5    \n\t" : "+m" ( * dx4 ) , "+m" ( * temp ) : "m" ( * quantum_info ) , "m" ( * dyy4 ) ) ; __asm__ volatile ( "movq      %%mm6, %%mm2 \n\t" "movq      %%mm6, %%mm1 \n\t" "psubw     %%mm4, %%mm2 \n\t" "psubw     %%mm5, %%mm1 \n\t" "movq      %%mm2, %%mm0 \n\t" "movq      %%mm4, %%mm3 \n\t" "pmullw    %%mm1, %%mm0 \n\t" // (s - dx) * (s - dy) "pmullw    %%mm5, %%mm3 \n\t" // dx * dy "pmullw    %%mm5, %%mm2 \n\t" // (s - dx) * dy "pmullw    %%mm4, %%mm1 \n\t" // dx * (s - dy) "movd         %4, %%mm5 \n\t" "movd         %3, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm3 \n\t" // src[1, 1] * dx * dy "pmullw    %%mm4, %%mm2 \n\t" // src[0, 1] * (s - dx) * dy "movd         %2, %%mm5 \n\t" "movd         %1, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm1 \n\t" // src[1, 0] * dx * (s - dy) "pmullw    %%mm4, %%mm0 \n\t" // src[0, 0] * (s - dx) * (s - dy) "paddw        %5, %%mm1 \n\t" "paddw     %%mm3, %%mm2 \n\t" "paddw     %%mm1, %%mm0 \n\t" "paddw     %%mm2, %%mm0 \n\t" "psrlw        %6, %%mm0 \n\t" "packuswb  %%mm0, %%mm0 \n\t" "movd      %%mm0, %0    \n\t" : "=m" ( aux [ str_start + y * r ] ) : "m" ( iter [ 0 ] ) , "m" ( iter [ 1 ] ) , "m" ( iter [ r ] ) , "m" ( iter [ r + 1 ] ) , "m" ( * plane ) , "m" ( shift2 ) ) ; iter += r ; } iter += 4 - noff * r ; } }