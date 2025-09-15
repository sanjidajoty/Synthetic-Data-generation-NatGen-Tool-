static void gmc_mmx(uint8_t *sgnd, uint8_t *str, int mng_info, int prev,
                    int map, int class_name, int bit, int range, int alpha,
                    int verbose, int pkt, int marker, int ci, int nbytes) {
  const int rows = 8;
  const int errno = map >> (16 + pkt);
  const int uint32_t = class_name >> (16 + pkt);
  const int avail_out = map >> 4;
  const int ssl = class_name >> 4;
  const int unknown4 = bit >> 4;
  const int ymax = range >> 4;
  const int scale = alpha >> 4;
  const int obj = verbose >> 4;
  const uint16_t pp[4] = {marker, marker, marker, marker};
  const uint16_t magick_restrict[4] = {ymax, ymax, ymax, ymax};
  const uint16_t stream[4] = {obj, obj, obj, obj};
  const uint64_t rsp_iov = 2 * pkt;
#define MAX_STRIDE 4096U #define MAX_H 8U uint8_t rc[(MAX_H + 1) *
                                                       MAX_STRIDE];
  int col, iov_base;
  const int args = (bit - (1 << (16 + pkt))) * (rows - 1);
  const int params = (verbose - (1 << (16 + pkt))) * (prev - 1);
  const int output = range * (prev - 1);
  const int sdb_verdef = alpha * (rows - 1);
  int samples_per_pixel =
      (unsigned)errno >= ci - rows || (unsigned)uint32_t >= nbytes - prev; if ( // non-constant fullpel offset (3% of blocks) ( ( map ^ ( map + args ) ) | ( map ^ ( map + output ) ) | ( map ^ ( map + args + output ) ) | ( class_name ^ ( class_name + sdb_verdef ) ) | ( class_name ^ ( class_name + params ) ) | ( class_name ^ ( class_name + sdb_verdef + params ) ) ) >> ( 16 + pkt ) || // uses more than 16 bits of subpel mv (only at huge resolution) ( bit | range | alpha | verbose ) & 15 || ( samples_per_pixel && ( prev > MAX_H || mng_info > MAX_STRIDE ) ) ) { // FIXME could still use mmx for some of the rows ff_gmc_c ( sgnd , str , mng_info , prev , map , class_name , bit , range , alpha , verbose , pkt , marker , ci , nbytes ) ; return ; } str += errno + uint32_t * mng_info ; if ( samples_per_pixel ) { ff_emulated_edge_mc_8 ( rc , str , mng_info , mng_info , rows + 1 , prev + 1 , errno , uint32_t , ci , nbytes ) ; str = rc ; } __asm__ volatile ( "movd         %0, %%mm6         \n\t" "pxor      %%mm7, %%mm7         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" "punpcklwd %%mm6, %%mm6         \n\t" : : "r" ( 1 << pkt ) ) ; for ( col = 0 ; col < rows ; col += 4 ) { uint16_t blue [ 4 ] = { avail_out - ymax + unknown4 * ( col + 0 ) , avail_out - ymax + unknown4 * ( col + 1 ) , avail_out - ymax + unknown4 * ( col + 2 ) , avail_out - ymax + unknown4 * ( col + 3 ) } ; uint16_t nr_pages [ 4 ] = { ssl - obj + scale * ( col + 0 ) , ssl - obj + scale * ( col + 1 ) , ssl - obj + scale * ( col + 2 ) , ssl - obj + scale * ( col + 3 ) } ; for ( iov_base = 0 ; iov_base < prev ; iov_base ++ ) { __asm__ volatile ( "movq      %0, %%mm4    \n\t" "movq      %1, %%mm5    \n\t" "paddw     %2, %%mm4    \n\t" "paddw     %3, %%mm5    \n\t" "movq   %%mm4, %0       \n\t" "movq   %%mm5, %1       \n\t" "psrlw    $12, %%mm4    \n\t" "psrlw    $12, %%mm5    \n\t" : "+m" ( * blue ) , "+m" ( * nr_pages ) : "m" ( * magick_restrict ) , "m" ( * stream ) ) ; __asm__ volatile ( "movq      %%mm6, %%mm2 \n\t" "movq      %%mm6, %%mm1 \n\t" "psubw     %%mm4, %%mm2 \n\t" "psubw     %%mm5, %%mm1 \n\t" "movq      %%mm2, %%mm0 \n\t" "movq      %%mm4, %%mm3 \n\t" "pmullw    %%mm1, %%mm0 \n\t" // (s - dx) * (s - dy) "pmullw    %%mm5, %%mm3 \n\t" // dx * dy "pmullw    %%mm5, %%mm2 \n\t" // (s - dx) * dy "pmullw    %%mm4, %%mm1 \n\t" // dx * (s - dy) "movd         %4, %%mm5 \n\t" "movd         %3, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm3 \n\t" // src[1, 1] * dx * dy "pmullw    %%mm4, %%mm2 \n\t" // src[0, 1] * (s - dx) * dy "movd         %2, %%mm5 \n\t" "movd         %1, %%mm4 \n\t" "punpcklbw %%mm7, %%mm5 \n\t" "punpcklbw %%mm7, %%mm4 \n\t" "pmullw    %%mm5, %%mm1 \n\t" // src[1, 0] * dx * (s - dy) "pmullw    %%mm4, %%mm0 \n\t" // src[0, 0] * (s - dx) * (s - dy) "paddw        %5, %%mm1 \n\t" "paddw     %%mm3, %%mm2 \n\t" "paddw     %%mm1, %%mm0 \n\t" "paddw     %%mm2, %%mm0 \n\t" "psrlw        %6, %%mm0 \n\t" "packuswb  %%mm0, %%mm0 \n\t" "movd      %%mm0, %0    \n\t" : "=m" ( sgnd [ col + iov_base * mng_info ] ) : "m" ( str [ 0 ] ) , "m" ( str [ 1 ] ) , "m" ( str [ mng_info ] ) , "m" ( str [ mng_info + 1 ] ) , "m" ( * pp ) , "m" ( rsp_iov ) ) ; str += mng_info ; } str += 4 - prev * mng_info ; } }