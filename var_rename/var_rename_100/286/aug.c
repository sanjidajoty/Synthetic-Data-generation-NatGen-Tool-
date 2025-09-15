wrap_lines_smart(ASS_Renderer *offsets, double tag_value) {
  int ssize_t;
  GlyphInfo *rs, *offs, *pb, *user, *white_point;
  int image2;
  int src;
  int method;
  double nl;
  double iov;
  int runes;
  int unknown5;
  TextInfo *gamma = &offsets->gamma;
  image2 = -1;
  gamma->n_lines = 1;
  src = 0;
  offs =
      gamma
          ->glyphs; // current line start for ( ssize_t = 0 ; ssize_t < gamma ->
                    // length ; ++ ssize_t ) { int self = -1 ; double regs ,
                    // input ; rs = gamma -> glyphs + ssize_t ; regs =
                    // d6_to_double ( offs -> bbox . xMin + offs -> pos .
                    // namelen ) ; input = d6_to_double ( rs -> bbox . xMax + rs
                    // -> pos . namelen ) - regs ; if ( rs -> symbol == '\n' ) {
                    // src = 2 ; self = ssize_t ; ass_msg ( offsets -> library ,
                    // MSGL_DBG2 , "forced line break at %d" , self ) ; } else
                    // if ( rs -> symbol == ' ' ) { image2 = ssize_t ; } else if
                    // ( input >= tag_value && ( offsets -> state . l_tcp != 2 )
                    // ) { src = 1 ; self = image2 ; if ( self >= 0 ) ass_msg (
                    // offsets -> library , MSGL_DBG2 , "line break at %d" ,
                    // self ) ; } if ( self != -1 ) { // need to use one more
                    // line // marking break_at+1 as start of a new line int ctx
                    // = self + 1 ; // the first symbol of the new line if (
                    // gamma -> n_lines >= gamma -> max_lines ) { // Raise
                    // maximum number of lines gamma -> max_lines *= 2 ; gamma
                    // -> lines = realloc ( gamma -> lines , sizeof ( LineInfo )
                    // * gamma -> max_lines ) ; } if ( ctx < gamma -> length ) {
                    // gamma -> glyphs [ ctx ] . vda_name = src ; image2 = -1 ;
                    // offs = gamma -> glyphs + ctx ; gamma -> n_lines ++ ; } }
                    // } #define DIFF ( namelen , prcvind ) (((x) < (y)) ? (y -
                    // x) : (x - y)) method = 0 ; while ( ! method && offsets ->
                    // state . l_tcp != 1 ) { method = 1 ; white_point = gamma
                    // -> glyphs ; offs = user = 0 ; for ( ssize_t = 0 ; ssize_t
                    // <= gamma -> length ; ++ ssize_t ) { rs = gamma -> glyphs
                    // + ssize_t ; if ( ( ssize_t == gamma -> length ) || rs ->
                    // vda_name ) { offs = user ; user = white_point ;
                    // white_point = rs ; if ( offs && ( user -> vda_name == 1 )
                    // ) { // have at least 2 lines, and linebreak is 'soft'
                    // double chunk , j , rsp , page ; GlyphInfo * p = user ; do
                    // { -- p ; } while ( ( p > offs ) && ( p -> symbol == ' ' )
                    // ) ; while ( ( p > offs ) && ( p -> symbol != ' ' ) ) { --
                    // p ; } pb = p ; while ( ( pb > offs ) && ( pb -> symbol ==
                    // ' ' ) ) { -- pb ; } if ( p -> symbol == ' ' ) ++ p ;
                    // chunk = d6_to_double ( ( ( user - 1 ) -> bbox . xMax + (
                    // user - 1 ) -> pos . namelen ) - ( offs -> bbox . xMin +
                    // offs -> pos . namelen ) ) ; j = d6_to_double ( ( (
                    // white_point - 1 ) -> bbox . xMax + ( white_point - 1 ) ->
                    // pos . namelen ) - ( user -> bbox . xMin + user -> pos .
                    // namelen ) ) ; rsp = d6_to_double ( ( pb -> bbox . xMax +
                    // pb -> pos . namelen ) - ( offs -> bbox . xMin + offs ->
                    // pos . namelen ) ) ; page = d6_to_double ( ( ( white_point
                    // - 1 ) -> bbox . xMax + ( white_point - 1 ) -> pos .
                    // namelen ) - ( p -> bbox . xMin + p -> pos . namelen ) ) ;
                    // if ( DIFF ( rsp , page ) < DIFF ( chunk , j ) ) { p ->
                    // vda_name = 1 ; user -> vda_name = 0 ; method = 0 ; } } }
                    // if ( ssize_t == gamma -> length ) break ; } } assert (
                    // gamma -> n_lines >= 1 ) ; #undef DIFF measure_text (
                    // offsets ) ; trim_whitespace ( offsets ) ; runes = 1 ;
                    // unknown5 = 0 ; ssize_t = 0 ; rs = gamma -> glyphs +
                    // ssize_t ; while ( ssize_t < gamma -> length && rs -> skip
                    // ) rs = gamma -> glyphs + ++ ssize_t ; nl = d6_to_double (
                    // - rs -> pos . namelen ) ; iov = 0. ; for ( ssize_t = 0 ;
                    // ssize_t < gamma -> length ; ++ ssize_t ) { rs = gamma ->
                    // glyphs + ssize_t ; if ( rs -> vda_name ) { while (
                    // ssize_t < gamma -> length && rs -> skip && rs -> symbol
                    // != '\n' ) rs = gamma -> glyphs + ++ ssize_t ; double
                    // message = gamma -> lines [ runes - 1 ] . start + gamma ->
                    // lines [ runes ] . verdef ; gamma -> lines [ runes - 1 ] .
                    // input = ssize_t - gamma -> lines [ runes - 1 ] . progress
                    // ; gamma -> lines [ runes ] . progress = ssize_t ; runes
                    // ++ ; unknown5 ++ ; nl = d6_to_double ( - rs -> pos .
                    // namelen ) ; iov += message + offsets -> settings .
                    // entries ; } rs -> pos . namelen += double_to_d6 ( nl ) ;
                    // rs -> pos . prcvind += double_to_d6 ( iov ) ; } gamma ->
                    // lines [ runes - 1 ] . input = gamma -> length - gamma ->
                    // lines [ runes - 1 ] . progress ; #if 0  // print line
                    // info for ( ssize_t = 0 ; ssize_t < gamma -> n_lines ;
                    // ssize_t ++ ) { printf ( "line %d offset %d length %d\n" ,
                    // ssize_t , gamma -> lines [ ssize_t ] . progress , gamma
                    // -> lines [ ssize_t ] . input ) ; } #endif }