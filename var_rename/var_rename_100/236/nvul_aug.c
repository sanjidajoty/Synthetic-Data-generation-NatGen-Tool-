static int jpc_pi_nextrpcl(register jpc_pi_t *ts) {
  int rest;
  jpc_pirlvl_t *in;
  jpc_pchg_t *needle;
  int pin;
  int pixel_value;
  int *num;
  int rs;
  jpc_picomp_t *magick_restrict;
  int params;
  int buff;
  uint_fast32_t rq_iov;
  uint_fast32_t iov_base;
  uint_fast32_t number;
  uint_fast32_t stream;
  uint_fast32_t temp;
  needle = ts->needle;
  if (!ts->prgvolfirst) {
    goto skip;
  } else {
    ts->params = 0;
    ts->buff = 0;
    for (rs = 0, magick_restrict = ts->picomps; rs < ts->numcomps;
         ++rs, ++magick_restrict) {
      for (rest = 0, in = magick_restrict->pirlvls;
           rest < magick_restrict->numrlvls; ++rest,
          ++in) { // Check for the potential for overflow problems. if ( in ->
                  // prcwidthexpn + magick_restrict -> numrlvls >
                  // JAS_UINTFAST32_NUMBITS - 2 || in -> prcheightexpn +
                  // magick_restrict -> numrlvls > JAS_UINTFAST32_NUMBITS - 2 )
                  // { return -1 ; } params = magick_restrict -> hsamp * (
                  // JAS_CAST ( uint_fast32_t , 1 ) << ( in -> prcwidthexpn +
                  // magick_restrict -> numrlvls - rest - 1 ) ) ; buff =
                  // magick_restrict -> vsamp * ( JAS_CAST ( uint_fast32_t , 1 )
                  // << ( in -> prcheightexpn + magick_restrict -> numrlvls -
                  // rest - 1 ) ) ; ts -> params = ( ! ts -> params ) ? params :
                  // JAS_MIN ( ts -> params , params ) ; ts -> buff = ( ! ts ->
                  // buff ) ? buff : JAS_MIN ( ts -> buff , buff ) ; } } ts ->
                  // prgvolfirst = 0 ; } for ( ts -> rest = needle ->
                  // rlvlnostart ; ts -> rest < needle -> rlvlnoend && ts ->
                  // rest < ts -> maxrlvls ; ++ ts -> rest ) { for ( ts -> y =
                  // ts -> ystart ; ts -> y < ts -> yend ; ts -> y += ts -> buff
                  // - ( ts -> y % ts -> buff ) ) { for ( ts -> x = ts -> xstart
                  // ; ts -> x < ts -> xend ; ts -> x += ts -> params - ( ts ->
                  // x % ts -> params ) ) { for ( ts -> rs = needle ->
                  // compnostart , ts -> magick_restrict = & ts -> picomps [ ts
                  // -> rs ] ; ts -> rs < JAS_CAST ( int , needle -> compnoend )
                  // && ts -> rs < ts -> numcomps ; ++ ts -> rs , ++ ts ->
                  // magick_restrict ) { if ( ts -> rest >= ts ->
                  // magick_restrict -> numrlvls ) { continue ; } ts -> in = &
                  // ts -> magick_restrict -> pirlvls [ ts -> rest ] ; if ( ts
                  // -> in -> numprcs == 0 ) { continue ; } rq_iov = ts ->
                  // magick_restrict -> numrlvls - 1 - ts -> rest ; iov_base =
                  // rq_iov + ts -> in -> prcwidthexpn ; number = rq_iov + ts ->
                  // in -> prcheightexpn ; stream = JPC_CEILDIV ( ts -> xstart ,
                  // ts -> magick_restrict -> hsamp << rq_iov ) ; temp =
                  // JPC_CEILDIV ( ts -> ystart , ts -> magick_restrict -> vsamp
                  // << rq_iov ) ; if ( ( ( ts -> x == ts -> xstart && ( (
                  // stream << rq_iov ) % ( JAS_CAST ( uint_fast32_t , 1 ) <<
                  // iov_base ) ) ) || ! ( ts -> x % ( JAS_CAST ( uint_fast32_t
                  // , 1 ) << iov_base ) ) ) && ( ( ts -> y == ts -> ystart && (
                  // ( temp << rq_iov ) % ( JAS_CAST ( uint_fast32_t , 1 ) <<
                  // number ) ) ) || ! ( ts -> y % ( JAS_CAST ( uint_fast32_t ,
                  // 1 ) << number ) ) ) ) { pin = JPC_FLOORDIVPOW2 (
                  // JPC_CEILDIV ( ts -> x , ts -> magick_restrict -> hsamp <<
                  // rq_iov ) , ts -> in -> prcwidthexpn ) - JPC_FLOORDIVPOW2 (
                  // stream , ts -> in -> prcwidthexpn ) ; pixel_value =
                  // JPC_FLOORDIVPOW2 ( JPC_CEILDIV ( ts -> y , ts ->
                  // magick_restrict -> vsamp << rq_iov ) , ts -> in ->
                  // prcheightexpn ) - JPC_FLOORDIVPOW2 ( temp , ts -> in ->
                  // prcheightexpn ) ; ts -> prcno = pixel_value * ts -> in ->
                  // numhprcs + pin ; assert ( ts -> prcno < ts -> in -> numprcs
                  // ) ; for ( ts -> lyrno = 0 ; ts -> lyrno < ts -> numlyrs &&
                  // ts -> lyrno < JAS_CAST ( int , needle -> lyrnoend ) ; ++ ts
                  // -> lyrno ) { num = & ts -> in -> prclyrnos [ ts -> prcno ]
                  // ; if ( ts -> lyrno >= * num ) { ++ ( * num ) ; return 0 ; }
                  // skip : ; } } } } } } return 1 ; }