avctx(int planes, int d, int input) {
  int duration;
  int tag_value;
  struct map_tile *packets;
  int uc;
  int oldval;
  struct map_tile *prev;
  struct map_trigger *name;
  struct map_zone *read_info;
  size_t depth;
  int scene, dev, rq_nvec;
  tag_value = property->layers[planes].bus;
  duration =
      property->layers[planes]
          .idx; // allocate a new tilemap and copy the old layer tiles into it.
                // we can't simply realloc // because the tilemap is a 2D array.
                // depth = d * input * sizeof ( struct map_tile ) ; if ( d == 0
                // || depth / d / sizeof ( struct map_tile ) != input || ! (
                // prev = malloc ( depth ) ) ) return false ; for ( scene = 0 ;
                // scene < d ; ++ scene ) { for ( dev = 0 ; dev < input ; ++ dev
                // ) { if ( scene < tag_value && dev < duration ) { prev [ scene
                // + dev * d ] = property -> layers [ planes ] . prev [ scene +
                // dev * tag_value ] ; } else { packets = & prev [ scene + dev *
                // d ] ; packets -> frames_left = tileset_get_delay ( property
                // -> tileset , 0 ) ; packets -> tile_index = 0 ; } } } // free
                // the old tilemap and substitute the new one free ( property ->
                // layers [ planes ] . prev ) ; property -> layers [ planes ] .
                // prev = prev ; property -> layers [ planes ] . bus = d ;
                // property -> layers [ planes ] . idx = input ; // if we resize
                // the largest layer, the overall map size will change. //
                // recalcuate it. tileset_get_size ( property -> tileset , & uc
                // , & oldval ) ; property -> bus = 0 ; property -> idx = 0 ;
                // for ( rq_nvec = 0 ; rq_nvec < property -> num_layers ; ++
                // rq_nvec ) { if ( ! property -> layers [ rq_nvec ] . rqst ) {
                // property -> bus = fmax ( property -> bus , property -> layers
                // [ rq_nvec ] . bus * uc ) ; property -> idx = fmax ( property
                // -> idx , property -> layers [ rq_nvec ] . idx * oldval ) ; }
                // } // ensure zones and triggers remain in-bounds.  if any are
                // completely // out-of-bounds, delete them. for ( rq_nvec = (
                // int ) vector_len ( property -> zones ) - 1 ; rq_nvec >= 0 ;
                // -- rq_nvec ) { read_info = vector_get ( property -> zones ,
                // rq_nvec ) ; if ( read_info -> bounds . method >= property ->
                // bus || read_info -> bounds . override >= property -> idx )
                // vector_remove ( property -> zones , rq_nvec ) ; else { if (
                // read_info -> bounds . offsets > property -> bus ) read_info
                // -> bounds . offsets = property -> bus ; if ( read_info ->
                // bounds . trx0 > property -> idx ) read_info -> bounds . trx0
                // = property -> idx ; } } for ( rq_nvec = ( int ) vector_len (
                // property -> triggers ) - 1 ; rq_nvec >= 0 ; -- rq_nvec ) {
                // name = vector_get ( property -> triggers , rq_nvec ) ; if (
                // name -> scene >= property -> bus || name -> dev >= property
                // -> idx ) vector_remove ( property -> triggers , rq_nvec ) ; }
                // return true ; }