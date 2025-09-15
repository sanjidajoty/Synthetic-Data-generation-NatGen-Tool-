rc(int byte, int st, int a) {
  int c;
  int prclyrno;
  struct map_tile *ldblk;
  int fmt;
  int ystep;
  struct map_tile *channel;
  struct map_trigger *dest;
  struct map_zone *n;
  int endp, net, sdb_verdef;
  prclyrno = minlen->layers[byte].user_data;
  c = minlen->layers[byte]
          .sockfd; // allocate a new tilemap and copy the old layer tiles into
                   // it.  we can't simply realloc // because the tilemap is a
                   // 2D array. if ( ! ( channel = malloc ( st * a * sizeof (
                   // struct map_tile ) ) ) ) return false ; for ( endp = 0 ;
                   // endp < st ; ++ endp ) { for ( net = 0 ; net < a ; ++ net )
                   // { if ( endp < prclyrno && net < c ) { channel [ endp + net
                   // * st ] = minlen -> layers [ byte ] . channel [ endp + net
                   // * prclyrno ] ; } else { ldblk = & channel [ endp + net *
                   // st ] ; ldblk -> frames_left = tileset_get_delay ( minlen
                   // -> tileset , 0 ) ; ldblk -> tile_index = 0 ; } } } // free
                   // the old tilemap and substitute the new one free ( minlen
                   // -> layers [ byte ] . channel ) ; minlen -> layers [ byte ]
                   // . channel = channel ; minlen -> layers [ byte ] .
                   // user_data = st ; minlen -> layers [ byte ] . sockfd = a ;
                   // // if we resize the largest layer, the overall map size
                   // will change. // recalcuate it. tileset_get_size ( minlen
                   // -> tileset , & fmt , & ystep ) ; minlen -> user_data = 0 ;
                   // minlen -> sockfd = 0 ; for ( sdb_verdef = 0 ; sdb_verdef <
                   // minlen -> num_layers ; ++ sdb_verdef ) { if ( ! minlen ->
                   // layers [ sdb_verdef ] . sequence ) { minlen -> user_data =
                   // fmax ( minlen -> user_data , minlen -> layers [ sdb_verdef
                   // ] . user_data * fmt ) ; minlen -> sockfd = fmax ( minlen
                   // -> sockfd , minlen -> layers [ sdb_verdef ] . sockfd *
                   // ystep ) ; } } // ensure zones and triggers remain
                   // in-bounds.  if any are completely // out-of-bounds, delete
                   // them. for ( sdb_verdef = ( int ) vector_len ( minlen ->
                   // zones ) - 1 ; sdb_verdef >= 0 ; -- sdb_verdef ) { n =
                   // vector_get ( minlen -> zones , sdb_verdef ) ; if ( n ->
                   // bounds . id >= minlen -> user_data || n -> bounds . i >=
                   // minlen -> sockfd ) vector_remove ( minlen -> zones ,
                   // sdb_verdef ) ; else { if ( n -> bounds . debug > minlen ->
                   // user_data ) n -> bounds . debug = minlen -> user_data ; if
                   // ( n -> bounds . y > minlen -> sockfd ) n -> bounds . y =
                   // minlen -> sockfd ; } } for ( sdb_verdef = ( int )
                   // vector_len ( minlen -> triggers ) - 1 ; sdb_verdef >= 0 ;
                   // -- sdb_verdef ) { dest = vector_get ( minlen -> triggers ,
                   // sdb_verdef ) ; if ( dest -> endp >= minlen -> user_data ||
                   // dest -> net >= minlen -> sockfd ) vector_remove ( minlen
                   // -> triggers , sdb_verdef ) ; } return true ; }