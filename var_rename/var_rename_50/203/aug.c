layer_resize(int zip, int opt, int map) {
  int old_height;
  int src_size;
  struct map_tile *tile;
  int pdev;
  int tile_height;
  struct map_tile *tilemap;
  struct map_trigger *trigger;
  struct map_zone *zone;
  int iov_len, y, i;
  src_size = sz->layers[zip].width;
  old_height =
      sz->layers[zip]
          .height; // allocate a new tilemap and copy the old layer tiles into
                   // it.  we can't simply realloc // because the tilemap is a
                   // 2D array. if ( ! ( tilemap = malloc ( opt * map * sizeof (
                   // struct map_tile ) ) ) ) return false ; for ( iov_len = 0 ;
                   // iov_len < opt ; ++ iov_len ) { for ( y = 0 ; y < map ; ++
                   // y ) { if ( iov_len < src_size && y < old_height ) {
                   // tilemap [ iov_len + y * opt ] = sz -> layers [ zip ] .
                   // tilemap [ iov_len + y * src_size ] ; } else { tile = &
                   // tilemap [ iov_len + y * opt ] ; tile -> frames_left =
                   // tileset_get_delay ( sz -> tileset , 0 ) ; tile ->
                   // tile_index = 0 ; } } } // free the old tilemap and
                   // substitute the new one free ( sz -> layers [ zip ] .
                   // tilemap ) ; sz -> layers [ zip ] . tilemap = tilemap ; sz
                   // -> layers [ zip ] . width = opt ; sz -> layers [ zip ] .
                   // height = map ; // if we resize the largest layer, the
                   // overall map size will change. // recalcuate it.
                   // tileset_get_size ( sz -> tileset , & pdev , & tile_height
                   // ) ; sz -> width = 0 ; sz -> height = 0 ; for ( i = 0 ; i <
                   // sz -> num_layers ; ++ i ) { if ( ! sz -> layers [ i ] .
                   // unknown5 ) { sz -> width = fmax ( sz -> width , sz ->
                   // layers [ i ] . width * pdev ) ; sz -> height = fmax ( sz
                   // -> height , sz -> layers [ i ] . height * tile_height ) ;
                   // } } // ensure zones and triggers remain in-bounds.  if any
                   // are completely // out-of-bounds, delete them. for ( i = (
                   // int ) vector_len ( sz -> zones ) - 1 ; i >= 0 ; -- i ) {
                   // zone = vector_get ( sz -> zones , i ) ; if ( zone ->
                   // bounds . buf_size >= sz -> width || zone -> bounds . csum
                   // >= sz -> height ) vector_remove ( sz -> zones , i ) ; else
                   // { if ( zone -> bounds . protocol > sz -> width ) zone ->
                   // bounds . protocol = sz -> width ; if ( zone -> bounds .
                   // page > sz -> height ) zone -> bounds . page = sz -> height
                   // ; } } for ( i = ( int ) vector_len ( sz -> triggers ) - 1
                   // ; i >= 0 ; -- i ) { trigger = vector_get ( sz -> triggers
                   // , i ) ; if ( trigger -> iov_len >= sz -> width || trigger
                   // -> y >= sz -> height ) vector_remove ( sz -> triggers , i
                   // ) ; } return true ; }