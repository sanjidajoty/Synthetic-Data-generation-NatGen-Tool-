static void gmc_mmx(uint8_t *link_shdr, uint8_t *res, int rqst, int sign,
                    int num, int image2, int sections, int version_number,
                    int priv, int, int offsets, int image, int results,
                    int out) {
  const int rsp = 8;
  const int needle = num >> (16 + offsets);
  const int red = image2 >> (16 + offsets);
  const int opt = num >> 4;
  const int ses = image2 >> 4;
  const int profile = sections >> 4;
  const int e_shnum = version_number >> 4;
  const int flags = priv >> 4;
  const int cid = >> 4;
  const uint16_t buff[4] = {image, image, image, image};
  const uint16_t value[4] = {e_shnum, e_shnum, e_shnum, e_shnum};
  const uint16_t size[4] = {cid, cid, cid, cid};
  const uint64_t ii = 2 * offsets;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t seg[(MAX_H + 1) *
                                                        MAX_STRIDE];
  int shdr, pkt;
  const int iov_base = (sections - (1 << (16 + offsets))) * (rsp - 1);
  const int net = (-(1 << (16 + offsets))) * (sign - 1);
  const int ns = version_number * (sign - 1);
  const int bit = priv * (rsp - 1);
  int logging = (unsigned)needle >= results - rsp || results < rsp ||
                (unsigned)red >= out - sign || out < sign; if ( // non-constant fullpel offset (3% of blocks) ( ( num ^ ( num + iov_base ) ) | ( num ^ ( num + ns ) ) | ( num ^ ( num + iov_base + ns ) ) | ( image2 ^ ( image2 + bit ) ) | ( image2 ^ ( image2 + net ) ) | ( image2 ^ ( image2 + bit + net ) ) ) >> ( 16 + offsets ) || // uses more than 16 bits of subpel mv (only at huge resolution) ( sections | version_number | priv |  ) & 15 || ( logging && ( sign > MAX_H || rqst > MAX_STRIDE ) ) ) { // FIXME could still use mmx for some of the rows ff_gmc_c ( link_shdr , res , rqst , sign , num , image2 , sections , version_number , priv ,  , offsets , image , results , out ) ; return ; } res += needle + red * rqst ; if ( logging ) { ff_emulated_edge_mc_8 ( seg , res , rqst , rqst , rsp + 1 , sign + 1 , needle , red , results , out ) ; res = seg ; } __asm__ volatile ( "movd         %0, %%mm6         \n\t" "pxor      %%mm7, %%mm7         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" : : "r" ( 1 << offsets ) ) ; for ( shdr = 0 ; shdr < rsp ; shdr += 4 ) { uint16_t stats [ 4 ] = { opt - e_shnum + profile * ( shdr + 0 ) , opt - e_shnum + profile * ( shdr + 1 ) , opt - e_shnum + profile * ( shdr + 2 ) , opt - e_shnum + profile * ( shdr + 3 ) } ; uint16_t protocol [ 4 ] = { ses - cid + flags * ( shdr + 0 ) , ses - cid + flags * ( shdr + 1 ) , ses - cid + flags * ( shdr + 2 ) , ses - cid + flags * ( shdr + 3 ) } ; for ( pkt = 0 ; pkt < sign ; pkt ++ ) { __asm__ volatile ( "movq      %0, %%mm4    \n\t" "movq      %1, %%mm5    \n\t" "paddw     %2, %%mm4    \n\t" "paddw     %3, %%mm5    \n\t" "movq   %%mm4, %0       \n\t" "movq   %%mm5, %1       \n\t" "psrlw    $12, %%mm4    \n\t" "psrlw    $12, %%mm5    \n\t" : "+m" ( * stats ) , "+m" ( * protocol ) : "m" ( * value ) , "m" ( * size ) ) ; __asm__ volatile ( "movq      %%mm6, %%mm2 \n\t" "movq      %%mm6, %%mm1 \n\t" "psubw     %%mm4, %%mm2 \n\t" "psubw     %%mm5, %%mm1 \n\t" "movq      %%mm2, %%mm0 \n\t" "movq      %%mm4, %%mm3 \n\t" "pmullw    %%mm1, %%mm0 \n\t" // (s - dx) * (s - dy) "pmullw    %%mm5, %%mm3 \n\t" // dx * dy "pmullw    %%mm5, %%mm2 \n\t" // (s - dx) * dy "pmullw    %%mm4, %%mm1 \n\t" // dx * (s - dy) "movd         %4, %%mm5 \n\t" "movd         %3, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm3 \n\t" // src[1, 1] * dx * dy "pmullw    %%mm4, %%mm2 \n\t" // src[0, 1] * (s - dx) * dy "movd         %2, %%mm5 \n\t" "movd         %1, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm1 \n\t" // src[1, 0] * dx * (s - dy) "pmullw    %%mm4, %%mm0 \n\t" // src[0, 0] * (s - dx) * (s - dy) "paddw        %5, %%mm1 \n\t" "paddw     %%mm3, %%mm2 \n\t" "paddw     %%mm1, %%mm0 \n\t" "paddw     %%mm2, %%mm0 \n\t" "psrlw        %6, %%mm0 \n\t" "packuswb  %%mm0, %%mm0 \n\t" "movd      %%mm0, %0    \n\t" : "=m" ( link_shdr [ shdr + pkt * rqst ] ) : "m" ( res [ 0 ] ) , "m" ( res [ 1 ] ) , "m" ( res [ rqst ] ) , "m" ( res [ rqst + 1 ] ) , "m" ( * buff ) , "m" ( ii ) ) ; res += rqst ; } res += 4 - sign * rqst ; } }