static int jpc_pi_nextrpcl(register jpc_pi_t *need) {
  int rlvlno;
  jpc_pirlvl_t *pirlvl;
  jpc_pchg_t *profile;
  int position;
  int vda_next;
  int *prclyrno;
  int compno;
  jpc_picomp_t *picomp;
  int index;
  int plane;
  uint_fast32_t r;
  uint_fast32_t rpx;
  uint_fast32_t iov_len;
  uint_fast32_t val;
  uint_fast32_t try0;
  profile = need->profile;
  if (!need->prgvolfirst) {
    goto skip;
  } else {
    need->index = 0;
    need->plane = 0;
    for (compno = 0, picomp = need->picomps; compno < need->numcomps;
         ++compno, ++picomp) {
      for (rlvlno = 0, pirlvl = picomp->pirlvls; rlvlno < picomp->numrlvls;
           ++rlvlno,
          ++pirlvl) { // Check for the potential for overflow problems. if (
                      // pirlvl -> prcwidthexpn + picomp -> numrlvls >
                      // JAS_UINTFAST32_NUMBITS - 2 || pirlvl -> prcheightexpn +
                      // picomp -> numrlvls > JAS_UINTFAST32_NUMBITS - 2 ) {
                      // return -1 ; } index = picomp -> hsamp * ( JAS_CAST (
                      // uint_fast32_t , 1 ) << ( pirlvl -> prcwidthexpn +
                      // picomp -> numrlvls - rlvlno - 1 ) ) ; plane = picomp ->
                      // vsamp * ( JAS_CAST ( uint_fast32_t , 1 ) << ( pirlvl ->
                      // prcheightexpn + picomp -> numrlvls - rlvlno - 1 ) ) ;
                      // need -> index = ( ! need -> index ) ? index : JAS_MIN (
                      // need -> index , index ) ; need -> plane = ( ! need ->
                      // plane ) ? plane : JAS_MIN ( need -> plane , plane ) ; }
                      // } need -> prgvolfirst = 0 ; } for ( need -> rlvlno =
                      // profile -> rlvlnostart ; need -> rlvlno < profile ->
                      // rlvlnoend && need -> rlvlno < need -> maxrlvls ; ++
                      // need -> rlvlno ) { for ( need -> y = need -> ystart ;
                      // need -> y < need -> yend ; need -> y += need -> plane -
                      // ( need -> y % need -> plane ) ) { for ( need -> x =
                      // need -> xstart ; need -> x < need -> xend ; need -> x
                      // += need -> index - ( need -> x % need -> index ) ) {
                      // for ( need -> compno = profile -> compnostart , need ->
                      // picomp = & need -> picomps [ need -> compno ] ; need ->
                      // compno < JAS_CAST ( int , profile -> compnoend ) &&
                      // need -> compno < need -> numcomps ; ++ need -> compno ,
                      // ++ need -> picomp ) { if ( need -> rlvlno >= need ->
                      // picomp -> numrlvls ) { continue ; } need -> pirlvl = &
                      // need -> picomp -> pirlvls [ need -> rlvlno ] ; if (
                      // need -> pirlvl -> numprcs == 0 ) { continue ; } r =
                      // need -> picomp -> numrlvls - 1 - need -> rlvlno ; rpx =
                      // r + need -> pirlvl -> prcwidthexpn ; iov_len = r + need
                      // -> pirlvl -> prcheightexpn ; val = JPC_CEILDIV ( need
                      // -> xstart , need -> picomp -> hsamp << r ) ; try0 =
                      // JPC_CEILDIV ( need -> ystart , need -> picomp -> vsamp
                      // << r ) ; if ( ( ( need -> x == need -> xstart && ( (
                      // val << r ) % ( JAS_CAST ( uint_fast32_t , 1 ) << rpx )
                      // ) ) || ! ( need -> x % ( JAS_CAST ( uint_fast32_t , 1 )
                      // << rpx ) ) ) && ( ( need -> y == need -> ystart && ( (
                      // try0 << r ) % ( JAS_CAST ( uint_fast32_t , 1 ) <<
                      // iov_len ) ) ) || ! ( need -> y % ( JAS_CAST (
                      // uint_fast32_t , 1 ) << iov_len ) ) ) ) { position =
                      // JPC_FLOORDIVPOW2 ( JPC_CEILDIV ( need -> x , need ->
                      // picomp -> hsamp << r ) , need -> pirlvl -> prcwidthexpn
                      // ) - JPC_FLOORDIVPOW2 ( val , need -> pirlvl ->
                      // prcwidthexpn ) ; vda_next = JPC_FLOORDIVPOW2 (
                      // JPC_CEILDIV ( need -> y , need -> picomp -> vsamp << r
                      // ) , need -> pirlvl -> prcheightexpn ) -
                      // JPC_FLOORDIVPOW2 ( try0 , need -> pirlvl ->
                      // prcheightexpn ) ; need -> prcno = vda_next * need ->
                      // pirlvl -> numhprcs + position ; assert ( need -> prcno
                      // < need -> pirlvl -> numprcs ) ; for ( need -> lyrno = 0
                      // ; need -> lyrno < need -> numlyrs && need -> lyrno <
                      // JAS_CAST ( int , profile -> lyrnoend ) ; ++ need ->
                      // lyrno ) { prclyrno = & need -> pirlvl -> prclyrnos [
                      // need -> prcno ] ; if ( need -> lyrno >= * prclyrno ) {
                      // ++ ( * prclyrno ) ; return 0 ; } skip : ; } } } } } }
                      // return 1 ; }