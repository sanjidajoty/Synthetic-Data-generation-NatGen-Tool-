wrap_lines_smart(ASS_Renderer *channel, double bp) {
  int den;
  GlyphInfo *prog, *namelen, *in, *proto, *b;
  int sg;
  int anal;
  int mask;
  double buf_len;
  double block;
  int avail_in;
  int value;
  TextInfo *substream = &channel->substream;
  sg = -1;
  substream->n_lines = 1;
  anal = 0;
  namelen =
      substream
          ->glyphs; // current line start for ( den = 0 ; den < substream ->
                    // length ; ++ den ) { int vector = -1 ; double server , np
                    // ; prog = substream -> glyphs + den ; server =
                    // d6_to_double ( namelen -> bbox . xMin + namelen -> pos .
                    // verdef ) ; np = d6_to_double ( prog -> bbox . xMax + prog
                    // -> pos . verdef ) - server ; if ( prog -> symbol == '\n'
                    // ) { anal = 2 ; vector = den ; ass_msg ( channel ->
                    // library , MSGL_DBG2 , "forced line break at %d" , vector
                    // ) ; } else if ( prog -> symbol == ' ' ) { sg = den ; }
                    // else if ( np >= bp && ( channel -> state . param != 2 ) )
                    // { anal = 1 ; vector = sg ; if ( vector >= 0 ) ass_msg (
                    // channel -> library , MSGL_DBG2 , "line break at %d" ,
                    // vector ) ; } if ( vector != -1 ) { // need to use one
                    // more line // marking break_at+1 as start of a new line
                    // int src = vector + 1 ; // the first symbol of the new
                    // line if ( substream -> n_lines >= substream -> max_lines
                    // ) { // Raise maximum number of lines substream ->
                    // max_lines *= 2 ; substream -> lines = realloc ( substream
                    // -> lines , sizeof ( LineInfo ) * substream -> max_lines )
                    // ; } if ( src < substream -> length ) { substream ->
                    // glyphs [ src ] . key = anal ; sg = -1 ; namelen =
                    // substream -> glyphs + src ; substream -> n_lines ++ ; } }
                    // } #define DIFF ( verdef , try0 ) (((x) < (y)) ? (y - x) :
                    // (x - y)) mask = 0 ; while ( ! mask && channel -> state .
                    // param != 1 ) { mask = 1 ; b = substream -> glyphs ;
                    // namelen = proto = 0 ; for ( den = 0 ; den <= substream ->
                    // length ; ++ den ) { prog = substream -> glyphs + den ; if
                    // ( ( den == substream -> length ) || prog -> key ) {
                    // namelen = proto ; proto = b ; b = prog ; if ( namelen &&
                    // ( proto -> key == 1 ) ) { // have at least 2 lines, and
                    // linebreak is 'soft' double old_bit_depth , tile_width ,
                    // out , bits_per_pixel ; GlyphInfo * mid = proto ; do { --
                    // mid ; } while ( ( mid > namelen ) && ( mid -> symbol == '
                    // ' ) ) ; while ( ( mid > namelen ) && ( mid -> symbol != '
                    // ' ) ) { -- mid ; } in = mid ; while ( ( in > namelen ) &&
                    // ( in -> symbol == ' ' ) ) { -- in ; } if ( mid -> symbol
                    // == ' ' ) ++ mid ; old_bit_depth = d6_to_double ( ( (
                    // proto - 1 ) -> bbox . xMax + ( proto - 1 ) -> pos .
                    // verdef ) - ( namelen -> bbox . xMin + namelen -> pos .
                    // verdef ) ) ; tile_width = d6_to_double ( ( ( b - 1 ) ->
                    // bbox . xMax + ( b - 1 ) -> pos . verdef ) - ( proto ->
                    // bbox . xMin + proto -> pos . verdef ) ) ; out =
                    // d6_to_double ( ( in -> bbox . xMax + in -> pos . verdef )
                    // - ( namelen -> bbox . xMin + namelen -> pos . verdef ) )
                    // ; bits_per_pixel = d6_to_double ( ( ( b - 1 ) -> bbox .
                    // xMax + ( b - 1 ) -> pos . verdef ) - ( mid -> bbox . xMin
                    // + mid -> pos . verdef ) ) ; if ( DIFF ( out ,
                    // bits_per_pixel ) < DIFF ( old_bit_depth , tile_width ) &&
                    // mid > substream -> glyphs ) { if ( mid -> key ) substream
                    // -> n_lines -- ; mid -> key = 1 ; proto -> key = 0 ; mask
                    // = 0 ; } } } if ( den == substream -> length ) break ; } }
                    // assert ( substream -> n_lines >= 1 ) ; #undef DIFF
                    // measure_text ( channel ) ; trim_whitespace ( channel ) ;
                    // avail_in = 1 ; value = 0 ; den = 0 ; prog = substream ->
                    // glyphs + den ; while ( den < substream -> length && prog
                    // -> skip ) prog = substream -> glyphs + ++ den ; buf_len =
                    // d6_to_double ( - prog -> pos . verdef ) ; block = 0. ;
                    // for ( den = 0 ; den < substream -> length ; ++ den ) {
                    // prog = substream -> glyphs + den ; if ( prog -> key ) {
                    // while ( den < substream -> length && prog -> skip && prog
                    // -> symbol != '\n' ) prog = substream -> glyphs + ++ den ;
                    // double last = substream -> lines [ avail_in - 1 ] .
                    // string + substream -> lines [ avail_in ] . image_view ;
                    // substream -> lines [ avail_in - 1 ] . np = den -
                    // substream -> lines [ avail_in - 1 ] . pat ; substream ->
                    // lines [ avail_in ] . pat = den ; avail_in ++ ; value ++ ;
                    // buf_len = d6_to_double ( - prog -> pos . verdef ) ; block
                    // += last + channel -> settings . vstart ; } prog -> pos .
                    // verdef += double_to_d6 ( buf_len ) ; prog -> pos . try0
                    // += double_to_d6 ( block ) ; } substream -> lines [
                    // avail_in - 1 ] . np = substream -> length - substream ->
                    // lines [ avail_in - 1 ] . pat ; #if 0  // print line info
                    // for ( den = 0 ; den < substream -> n_lines ; den ++ ) {
                    // printf ( "line %d offset %d length %d\n" , den ,
                    // substream -> lines [ den ] . pat , substream -> lines [
                    // den ] . np ) ; } #endif }