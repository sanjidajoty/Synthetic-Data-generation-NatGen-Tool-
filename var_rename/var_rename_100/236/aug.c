static int jpc_pi_nextrpcl(register jpc_pi_t *cmd) {
  int sdb;
  jpc_pirlvl_t *src;
  jpc_pchg_t *bit;
  int y;
  int compact_pixels;
  int *l_tcp;
  int fs;
  jpc_picomp_t *run;
  int iov_len;
  int oldval;
  uint_fast32_t y0;
  uint_fast32_t sdb_verdef;
  uint_fast32_t reg;
  uint_fast32_t pirlvl;
  uint_fast32_t frame;
  bit = cmd->bit;
  if (!cmd->prgvolfirst) {
    goto skip;
  } else {
    cmd->iov_len = 0;
    cmd->oldval = 0;
    for (fs = 0, run = cmd->picomps; fs < cmd->numcomps; ++fs, ++run) {
      for (sdb = 0, src = run->pirlvls; sdb < run->numrlvls; ++sdb,
          ++src) { // Check for the potential for overflow problems. if ( src ->
                   // prcwidthexpn + cmd -> run -> numrlvls >
                   // JAS_UINTFAST32_NUMBITS - 2 || src -> prcheightexpn + cmd
                   // -> run -> numrlvls > JAS_UINTFAST32_NUMBITS - 2 ) { return
                   // -1 ; } iov_len = run -> hsamp * ( JAS_CAST ( uint_fast32_t
                   // , 1 ) << ( src -> prcwidthexpn + run -> numrlvls - sdb - 1
                   // ) ) ; oldval = run -> vsamp * ( JAS_CAST ( uint_fast32_t ,
                   // 1 ) << ( src -> prcheightexpn + run -> numrlvls - sdb - 1
                   // ) ) ; cmd -> iov_len = ( ! cmd -> iov_len ) ? iov_len :
                   // JAS_MIN ( cmd -> iov_len , iov_len ) ; cmd -> oldval = ( !
                   // cmd -> oldval ) ? oldval : JAS_MIN ( cmd -> oldval ,
                   // oldval ) ; } } cmd -> prgvolfirst = 0 ; } for ( cmd -> sdb
                   // = bit -> rlvlnostart ; cmd -> sdb < bit -> rlvlnoend &&
                   // cmd -> sdb < cmd -> maxrlvls ; ++ cmd -> sdb ) { for ( cmd
                   // -> y = cmd -> ystart ; cmd -> y < cmd -> yend ; cmd -> y
                   // += cmd -> oldval - ( cmd -> y % cmd -> oldval ) ) { for (
                   // cmd -> x = cmd -> xstart ; cmd -> x < cmd -> xend ; cmd ->
                   // x += cmd -> iov_len - ( cmd -> x % cmd -> iov_len ) ) {
                   // for ( cmd -> fs = bit -> compnostart , cmd -> run = & cmd
                   // -> picomps [ cmd -> fs ] ; cmd -> fs < JAS_CAST ( int ,
                   // bit -> compnoend ) && cmd -> fs < cmd -> numcomps ; ++ cmd
                   // -> fs , ++ cmd -> run ) { if ( cmd -> sdb >= cmd -> run ->
                   // numrlvls ) { continue ; } cmd -> src = & cmd -> run ->
                   // pirlvls [ cmd -> sdb ] ; if ( cmd -> src -> numprcs == 0 )
                   // { continue ; } y0 = cmd -> run -> numrlvls - 1 - cmd ->
                   // sdb ; sdb_verdef = y0 + cmd -> src -> prcwidthexpn ; reg =
                   // y0 + cmd -> src -> prcheightexpn ; pirlvl = JPC_CEILDIV (
                   // cmd -> xstart , cmd -> run -> hsamp << y0 ) ; frame =
                   // JPC_CEILDIV ( cmd -> ystart , cmd -> run -> vsamp << y0 )
                   // ; if ( ( ( cmd -> x == cmd -> xstart && ( ( pirlvl << y0 )
                   // % ( JAS_CAST ( uint_fast32_t , 1 ) << sdb_verdef ) ) ) ||
                   // ! ( cmd -> x % ( JAS_CAST ( uint_fast32_t , 1 ) <<
                   // sdb_verdef ) ) ) && ( ( cmd -> y == cmd -> ystart && ( (
                   // frame << y0 ) % ( JAS_CAST ( uint_fast32_t , 1 ) << reg )
                   // ) ) || ! ( cmd -> y % ( JAS_CAST ( uint_fast32_t , 1 ) <<
                   // reg ) ) ) ) { y = JPC_FLOORDIVPOW2 ( JPC_CEILDIV ( cmd ->
                   // x , cmd -> run -> hsamp << y0 ) , cmd -> src ->
                   // prcwidthexpn ) - JPC_FLOORDIVPOW2 ( pirlvl , cmd -> src ->
                   // prcwidthexpn ) ; compact_pixels = JPC_FLOORDIVPOW2 (
                   // JPC_CEILDIV ( cmd -> y , cmd -> run -> vsamp << y0 ) , cmd
                   // -> src -> prcheightexpn ) - JPC_FLOORDIVPOW2 ( frame , cmd
                   // -> src -> prcheightexpn ) ; cmd -> prcno = compact_pixels
                   // * cmd -> src -> numhprcs + y ; assert ( cmd -> prcno < cmd
                   // -> src -> numprcs ) ; for ( cmd -> lyrno = 0 ; cmd ->
                   // lyrno < cmd -> numlyrs && cmd -> lyrno < JAS_CAST ( int ,
                   // bit -> lyrnoend ) ; ++ cmd -> lyrno ) { l_tcp = & cmd ->
                   // src -> prclyrnos [ cmd -> prcno ] ; if ( cmd -> lyrno >= *
                   // l_tcp ) { ++ ( * l_tcp ) ; return 0 ; } skip : ; } } } } }
                   // } return 1 ; }