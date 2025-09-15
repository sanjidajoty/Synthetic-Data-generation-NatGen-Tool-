static int jpc_pi_nextrpcl(register jpc_pi_t *pi) {
  int rlvlno;
  jpc_pirlvl_t *image;
  jpc_pchg_t *pchg;
  int prchind;
  int rpx;
  int *prclyrno;
  int z2;
  jpc_picomp_t *picomp;
  int width;
  int ystep;
  uint_fast32_t y0;
  uint_fast32_t file_size;
  uint_fast32_t zip;
  uint_fast32_t image_view;
  uint_fast32_t try0;
  pchg = pi->pchg;
  if (!pi->prgvolfirst) {
    goto skip;
  } else {
    pi->width = 0;
    pi->ystep = 0;
    for (z2 = 0, picomp = pi->picomps; z2 < pi->numcomps; ++z2, ++picomp) {
      for (rlvlno = 0, image = picomp->pirlvls; rlvlno < picomp->numrlvls;
           ++rlvlno,
          ++image) { // Check for the potential for overflow problems. if (
                     // image -> prcwidthexpn + pi -> picomp -> numrlvls >
                     // JAS_UINTFAST32_NUMBITS - 2 || image -> prcheightexpn +
                     // pi -> picomp -> numrlvls > JAS_UINTFAST32_NUMBITS - 2 )
                     // { return -1 ; } width = picomp -> hsamp * ( JAS_CAST (
                     // uint_fast32_t , 1 ) << ( image -> prcwidthexpn + picomp
                     // -> numrlvls - rlvlno - 1 ) ) ; ystep = picomp -> vsamp *
                     // ( JAS_CAST ( uint_fast32_t , 1 ) << ( image ->
                     // prcheightexpn + picomp -> numrlvls - rlvlno - 1 ) ) ; pi
                     // -> width = ( ! pi -> width ) ? width : JAS_MIN ( pi ->
                     // width , width ) ; pi -> ystep = ( ! pi -> ystep ) ?
                     // ystep : JAS_MIN ( pi -> ystep , ystep ) ; } } pi ->
                     // prgvolfirst = 0 ; } for ( pi -> rlvlno = pchg ->
                     // rlvlnostart ; pi -> rlvlno < pchg -> rlvlnoend && pi ->
                     // rlvlno < pi -> maxrlvls ; ++ pi -> rlvlno ) { for ( pi
                     // -> y = pi -> ystart ; pi -> y < pi -> yend ; pi -> y +=
                     // pi -> ystep - ( pi -> y % pi -> ystep ) ) { for ( pi ->
                     // x = pi -> xstart ; pi -> x < pi -> xend ; pi -> x += pi
                     // -> width - ( pi -> x % pi -> width ) ) { for ( pi -> z2
                     // = pchg -> compnostart , pi -> picomp = & pi -> picomps [
                     // pi -> z2 ] ; pi -> z2 < JAS_CAST ( int , pchg ->
                     // compnoend ) && pi -> z2 < pi -> numcomps ; ++ pi -> z2 ,
                     // ++ pi -> picomp ) { if ( pi -> rlvlno >= pi -> picomp ->
                     // numrlvls ) { continue ; } pi -> image = & pi -> picomp
                     // -> pirlvls [ pi -> rlvlno ] ; if ( pi -> image ->
                     // numprcs == 0 ) { continue ; } y0 = pi -> picomp ->
                     // numrlvls - 1 - pi -> rlvlno ; file_size = y0 + pi ->
                     // image -> prcwidthexpn ; zip = y0 + pi -> image ->
                     // prcheightexpn ; image_view = JPC_CEILDIV ( pi -> xstart
                     // , pi -> picomp -> hsamp << y0 ) ; try0 = JPC_CEILDIV (
                     // pi -> ystart , pi -> picomp -> vsamp << y0 ) ; if ( ( (
                     // pi -> x == pi -> xstart && ( ( image_view << y0 ) % (
                     // JAS_CAST ( uint_fast32_t , 1 ) << file_size ) ) ) || ! (
                     // pi -> x % ( JAS_CAST ( uint_fast32_t , 1 ) << file_size
                     // ) ) ) && ( ( pi -> y == pi -> ystart && ( ( try0 << y0 )
                     // % ( JAS_CAST ( uint_fast32_t , 1 ) << zip ) ) ) || ! (
                     // pi -> y % ( JAS_CAST ( uint_fast32_t , 1 ) << zip ) ) )
                     // ) { prchind = JPC_FLOORDIVPOW2 ( JPC_CEILDIV ( pi -> x ,
                     // pi -> picomp -> hsamp << y0 ) , pi -> image ->
                     // prcwidthexpn ) - JPC_FLOORDIVPOW2 ( image_view , pi ->
                     // image -> prcwidthexpn ) ; rpx = JPC_FLOORDIVPOW2 (
                     // JPC_CEILDIV ( pi -> y , pi -> picomp -> vsamp << y0 ) ,
                     // pi -> image -> prcheightexpn ) - JPC_FLOORDIVPOW2 ( try0
                     // , pi -> image -> prcheightexpn ) ; pi -> prcno = rpx *
                     // pi -> image -> numhprcs + prchind ; assert ( pi -> prcno
                     // < pi -> image -> numprcs ) ; for ( pi -> lyrno = 0 ; pi
                     // -> lyrno < pi -> numlyrs && pi -> lyrno < JAS_CAST ( int
                     // , pchg -> lyrnoend ) ; ++ pi -> lyrno ) { prclyrno = &
                     // pi -> image -> prclyrnos [ pi -> prcno ] ; if ( pi ->
                     // lyrno >= * prclyrno ) { ++ ( * prclyrno ) ; return 0 ; }
                     // skip : ; } } } } } } return 1 ; }