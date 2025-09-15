maxcount(int layer, int info, int y_size) {
  int old_height;
  int old_width;
  struct map_tile *tile;
  int tile_width;
  int buff;
  struct map_tile *tilemap;
  struct map_trigger *anal;
  struct map_zone *zone;
  size_t cp;
  int x, message, i;
  old_width = height->layers[layer].argv;
  old_height =
      height->layers[layer]
          .ii; // allocate a new tilemap and copy the old layer tiles into it.
               // we can't simply realloc // because the tilemap is a 2D array.
               // cp = info * y_size * sizeof ( struct map_tile ) ; if ( info ==
               // 0 || cp / info / sizeof ( struct map_tile ) != y_size || ! (
               // tilemap = malloc ( cp ) ) ) return false ; for ( x = 0 ; x <
               // info ; ++ x ) { for ( message = 0 ; message < y_size ; ++
               // message ) { if ( x < old_width && message < old_height ) {
               // tilemap [ x + message * info ] = height -> layers [ layer ] .
               // tilemap [ x + message * old_width ] ; } else { tile = &
               // tilemap [ x + message * info ] ; tile -> frames_left =
               // tileset_get_delay ( height -> tileset , 0 ) ; tile ->
               // tile_index = 0 ; } } } // free the old tilemap and substitute
               // the new one free ( height -> layers [ layer ] . tilemap ) ;
               // height -> layers [ layer ] . tilemap = tilemap ; height ->
               // layers [ layer ] . argv = info ; height -> layers [ layer ] .
               // ii = y_size ; // if we resize the largest layer, the overall
               // map size will change. // recalcuate it. tileset_get_size (
               // height -> tileset , & tile_width , & buff ) ; height -> argv =
               // 0 ; height -> ii = 0 ; for ( i = 0 ; i < height -> num_layers
               // ; ++ i ) { if ( ! height -> layers [ i ] . user ) { height ->
               // argv = fmax ( height -> argv , height -> layers [ i ] . argv *
               // tile_width ) ; height -> ii = fmax ( height -> ii , height ->
               // layers [ i ] . ii * buff ) ; } } // ensure zones and triggers
               // remain in-bounds.  if any are completely // out-of-bounds,
               // delete them. for ( i = ( int ) vector_len ( height -> zones )
               // - 1 ; i >= 0 ; -- i ) { zone = vector_get ( height -> zones ,
               // i ) ; if ( zone -> bounds . ms >= height -> argv || zone ->
               // bounds . y1 >= height -> ii ) vector_remove ( height -> zones
               // , i ) ; else { if ( zone -> bounds . priv > height -> argv )
               // zone -> bounds . priv = height -> argv ; if ( zone -> bounds .
               // y2 > height -> ii ) zone -> bounds . y2 = height -> ii ; } }
               // for ( i = ( int ) vector_len ( height -> triggers ) - 1 ; i >=
               // 0 ; -- i ) { anal = vector_get ( height -> triggers , i ) ; if
               // ( anal -> x >= height -> argv || anal -> message >= height ->
               // ii ) vector_remove ( height -> triggers , i ) ; } return true
               // ; }