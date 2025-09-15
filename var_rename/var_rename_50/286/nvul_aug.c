wrap_lines_smart(ASS_Renderer *render_priv, double top) {
  int settings;
  GlyphInfo *next_out, *s1, *e_shnum, *s2, *green_primary;
  int quantum_type;
  int break_type;
  int exit;
  double pen_shift_x;
  double pen_shift_y;
  int cur_line;
  int unpack_streams;
  TextInfo *text_info = &render_priv->text_info;
  quantum_type = -1;
  text_info->n_lines = 1;
  break_type = 0;
  s1 =
      text_info
          ->glyphs; // current line start for ( settings = 0 ; settings <
                    // text_info -> length ; ++ settings ) { int p = -1 ; double
                    // s_offset , verbose ; next_out = text_info -> glyphs +
                    // settings ; s_offset = d6_to_double ( s1 -> bbox . xMin +
                    // s1 -> pos . x ) ; verbose = d6_to_double ( next_out ->
                    // bbox . xMax + next_out -> pos . x ) - s_offset ; if (
                    // next_out -> symbol == '\n' ) { break_type = 2 ; p =
                    // settings ; ass_msg ( render_priv -> library , MSGL_DBG2 ,
                    // "forced line break at %d" , p ) ; } else if ( next_out ->
                    // symbol == ' ' ) { quantum_type = settings ; } else if (
                    // verbose >= top && ( render_priv -> state . wrap_style !=
                    // 2 ) ) { break_type = 1 ; p = quantum_type ; if ( p >= 0 )
                    // ass_msg ( render_priv -> library , MSGL_DBG2 , "line
                    // break at %d" , p ) ; } if ( p != -1 ) { // need to use
                    // one more line // marking break_at+1 as start of a new
                    // line int rbin = p + 1 ; // the first symbol of the new
                    // line if ( text_info -> n_lines >= text_info -> max_lines
                    // ) { // Raise maximum number of lines text_info ->
                    // max_lines *= 2 ; text_info -> lines = realloc ( text_info
                    // -> lines , sizeof ( LineInfo ) * text_info -> max_lines )
                    // ; } if ( rbin < text_info -> length ) { text_info ->
                    // glyphs [ rbin ] . linebreak = break_type ; quantum_type =
                    // -1 ; s1 = text_info -> glyphs + rbin ; text_info ->
                    // n_lines ++ ; } } } #define DIFF ( x , output_len ) (((x)
                    // < (y)) ? (y - x) : (x - y)) exit = 0 ; while ( ! exit &&
                    // render_priv -> state . wrap_style != 1 ) { exit = 1 ;
                    // green_primary = text_info -> glyphs ; s1 = s2 = 0 ; for (
                    // settings = 0 ; settings <= text_info -> length ; ++
                    // settings ) { next_out = text_info -> glyphs + settings ;
                    // if ( ( settings == text_info -> length ) || next_out ->
                    // linebreak ) { s1 = s2 ; s2 = green_primary ;
                    // green_primary = next_out ; if ( s1 && ( s2 -> linebreak
                    // == 1 ) ) { // have at least 2 lines, and linebreak is
                    // 'soft' double nb_sections , cp , l1_new , af ; GlyphInfo
                    // * w = s2 ; do { -- w ; } while ( ( w > s1 ) && ( w ->
                    // symbol == ' ' ) ) ; while ( ( w > s1 ) && ( w -> symbol
                    // != ' ' ) ) { -- w ; } e_shnum = w ; while ( ( e_shnum >
                    // s1 ) && ( e_shnum -> symbol == ' ' ) ) { -- e_shnum ; }
                    // if ( w -> symbol == ' ' ) ++ w ; nb_sections =
                    // d6_to_double ( ( ( s2 - 1 ) -> bbox . xMax + ( s2 - 1 )
                    // -> pos . x ) - ( s1 -> bbox . xMin + s1 -> pos . x ) ) ;
                    // cp = d6_to_double ( ( ( green_primary - 1 ) -> bbox .
                    // xMax + ( green_primary - 1 ) -> pos . x ) - ( s2 -> bbox
                    // . xMin + s2 -> pos . x ) ) ; l1_new = d6_to_double ( (
                    // e_shnum -> bbox . xMax + e_shnum -> pos . x ) - ( s1 ->
                    // bbox . xMin + s1 -> pos . x ) ) ; af = d6_to_double ( ( (
                    // green_primary - 1 ) -> bbox . xMax + ( green_primary - 1
                    // ) -> pos . x ) - ( w -> bbox . xMin + w -> pos . x ) ) ;
                    // if ( DIFF ( l1_new , af ) < DIFF ( nb_sections , cp ) &&
                    // w > text_info -> glyphs ) { if ( w -> linebreak )
                    // text_info -> n_lines -- ; w -> linebreak = 1 ; s2 ->
                    // linebreak = 0 ; exit = 0 ; } } } if ( settings ==
                    // text_info -> length ) break ; } } assert ( text_info ->
                    // n_lines >= 1 ) ; #undef DIFF measure_text ( render_priv )
                    // ; trim_whitespace ( render_priv ) ; cur_line = 1 ;
                    // unpack_streams = 0 ; settings = 0 ; next_out = text_info
                    // -> glyphs + settings ; while ( settings < text_info ->
                    // length && next_out -> skip ) next_out = text_info ->
                    // glyphs + ++ settings ; pen_shift_x = d6_to_double ( -
                    // next_out -> pos . x ) ; pen_shift_y = 0. ; for ( settings
                    // = 0 ; settings < text_info -> length ; ++ settings ) {
                    // next_out = text_info -> glyphs + settings ; if ( next_out
                    // -> linebreak ) { while ( settings < text_info -> length
                    // && next_out -> skip && next_out -> symbol != '\n' )
                    // next_out = text_info -> glyphs + ++ settings ; double
                    // ymax = text_info -> lines [ cur_line - 1 ] . intf +
                    // text_info -> lines [ cur_line ] . asc ; text_info ->
                    // lines [ cur_line - 1 ] . verbose = settings - text_info
                    // -> lines [ cur_line - 1 ] . offset ; text_info -> lines [
                    // cur_line ] . offset = settings ; cur_line ++ ;
                    // unpack_streams ++ ; pen_shift_x = d6_to_double ( -
                    // next_out -> pos . x ) ; pen_shift_y += ymax + render_priv
                    // -> settings . height ; } next_out -> pos . x +=
                    // double_to_d6 ( pen_shift_x ) ; next_out -> pos .
                    // output_len += double_to_d6 ( pen_shift_y ) ; } text_info
                    // -> lines [ cur_line - 1 ] . verbose = text_info -> length
                    // - text_info -> lines [ cur_line - 1 ] . offset ; #if 0 //
                    // print line info for ( settings = 0 ; settings < text_info
                    // -> n_lines ; settings ++ ) { printf ( "line %d offset %d
                    // length %d\n" , settings , text_info -> lines [ settings ]
                    // . offset , text_info -> lines [ settings ] . verbose ) ;
                    // } #endif }