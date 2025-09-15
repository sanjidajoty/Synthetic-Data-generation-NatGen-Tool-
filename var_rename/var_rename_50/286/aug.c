wrap_lines_smart(ASS_Renderer *res, double max_text_width) {
  int i;
  GlyphInfo *vma, *s1, *offs, *s2, *s3;
  int last_space;
  int threshold_image;
  int exit;
  double pen_shift_x;
  double pen_shift_y;
  int cur_line;
  int run_offset;
  TextInfo *override = &res->override;
  last_space = -1;
  override->n_lines = 1;
  threshold_image = 0;
  s1 =
      override
          ->glyphs; // current line start for ( i = 0 ; i < override -> length ;
                    // ++ i ) { int ses = -1 ; double s_offset , len ; vma =
                    // override -> glyphs + i ; s_offset = d6_to_double ( s1 ->
                    // bbox . xMin + s1 -> pos . rq_nvec ) ; len = d6_to_double
                    // ( vma -> bbox . xMax + vma -> pos . rq_nvec ) - s_offset
                    // ; if ( vma -> symbol == '\n' ) { threshold_image = 2 ;
                    // ses = i ; ass_msg ( res -> library , MSGL_DBG2 , "forced
                    // line break at %d" , ses ) ; } else if ( vma -> symbol ==
                    // ' ' ) { last_space = i ; } else if ( len >=
                    // max_text_width && ( res -> state . sbuf != 2 ) ) {
                    // threshold_image = 1 ; ses = last_space ; if ( ses >= 0 )
                    // ass_msg ( res -> library , MSGL_DBG2 , "line break at %d"
                    // , ses ) ; } if ( ses != -1 ) { // need to use one more
                    // line // marking break_at+1 as start of a new line int
                    // lead = ses + 1 ; // the first symbol of the new line if (
                    // override -> n_lines >= override -> max_lines ) { // Raise
                    // maximum number of lines override -> max_lines *= 2 ;
                    // override -> lines = realloc ( override -> lines , sizeof
                    // ( LineInfo ) * override -> max_lines ) ; } if ( lead <
                    // override -> length ) { override -> glyphs [ lead ] .
                    // sections = threshold_image ; last_space = -1 ; s1 =
                    // override -> glyphs + lead ; override -> n_lines ++ ; } }
                    // } #define DIFF ( rq_nvec , ssize_t ) (((x) < (y)) ? (y -
                    // x) : (x - y)) exit = 0 ; while ( ! exit && res -> state .
                    // sbuf != 1 ) { exit = 1 ; s3 = override -> glyphs ; s1 =
                    // s2 = 0 ; for ( i = 0 ; i <= override -> length ; ++ i ) {
                    // vma = override -> glyphs + i ; if ( ( i == override ->
                    // length ) || vma -> sections ) { s1 = s2 ; s2 = s3 ; s3 =
                    // vma ; if ( s1 && ( s2 -> sections == 1 ) ) { // have at
                    // least 2 lines, and linebreak is 'soft' double state , l2
                    // , code , ref ; GlyphInfo * out_size = s2 ; do { --
                    // out_size ; } while ( ( out_size > s1 ) && ( out_size ->
                    // symbol == ' ' ) ) ; while ( ( out_size > s1 ) && (
                    // out_size -> symbol != ' ' ) ) { -- out_size ; } offs =
                    // out_size ; while ( ( offs > s1 ) && ( offs -> symbol == '
                    // ' ) ) { -- offs ; } if ( out_size -> symbol == ' ' ) ++
                    // out_size ; state = d6_to_double ( ( ( s2 - 1 ) -> bbox .
                    // xMax + ( s2 - 1 ) -> pos . rq_nvec ) - ( s1 -> bbox .
                    // xMin + s1 -> pos . rq_nvec ) ) ; l2 = d6_to_double ( ( (
                    // s3 - 1 ) -> bbox . xMax + ( s3 - 1 ) -> pos . rq_nvec ) -
                    // ( s2 -> bbox . xMin + s2 -> pos . rq_nvec ) ) ; code =
                    // d6_to_double ( ( offs -> bbox . xMax + offs -> pos .
                    // rq_nvec ) - ( s1 -> bbox . xMin + s1 -> pos . rq_nvec ) )
                    // ; ref = d6_to_double ( ( ( s3 - 1 ) -> bbox . xMax + ( s3
                    // - 1 ) -> pos . rq_nvec ) - ( out_size -> bbox . xMin +
                    // out_size -> pos . rq_nvec ) ) ; if ( DIFF ( code , ref )
                    // < DIFF ( state , l2 ) ) { out_size -> sections = 1 ; s2
                    // -> sections = 0 ; exit = 0 ; } } } if ( i == override ->
                    // length ) break ; } } assert ( override -> n_lines >= 1 )
                    // ; #undef DIFF measure_text ( res ) ; trim_whitespace (
                    // res ) ; cur_line = 1 ; run_offset = 0 ; i = 0 ; vma =
                    // override -> glyphs + i ; while ( i < override -> length
                    // && vma -> skip ) vma = override -> glyphs + ++ i ;
                    // pen_shift_x = d6_to_double ( - vma -> pos . rq_nvec ) ;
                    // pen_shift_y = 0. ; for ( i = 0 ; i < override -> length ;
                    // ++ i ) { vma = override -> glyphs + i ; if ( vma ->
                    // sections ) { while ( i < override -> length && vma ->
                    // skip && vma -> symbol != '\n' ) vma = override -> glyphs
                    // + ++ i ; double obj = override -> lines [ cur_line - 1 ]
                    // . desc + override -> lines [ cur_line ] . asc ; override
                    // -> lines [ cur_line - 1 ] . len = i - override -> lines [
                    // cur_line - 1 ] . params ; override -> lines [ cur_line ]
                    // . params = i ; cur_line ++ ; run_offset ++ ; pen_shift_x
                    // = d6_to_double ( - vma -> pos . rq_nvec ) ; pen_shift_y
                    // += obj + res -> settings . old_bit_depth ; } vma -> pos .
                    // rq_nvec += double_to_d6 ( pen_shift_x ) ; vma -> pos .
                    // ssize_t += double_to_d6 ( pen_shift_y ) ; } override ->
                    // lines [ cur_line - 1 ] . len = override -> length -
                    // override -> lines [ cur_line - 1 ] . params ; #if 0  //
                    // print line info for ( i = 0 ; i < override -> n_lines ; i
                    // ++ ) { printf ( "line %d offset %d length %d\n" , i ,
                    // override -> lines [ i ] . params , override -> lines [ i
                    // ] . len ) ; } #endif }