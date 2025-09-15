INST_HANDLER(
    depth) { // LDS Rd, k if ( packet < 4 ) { return ; } int marker = ( ( tmp2 [
             // 0 ] >> 4 ) & 0xf ) | ( ( tmp2 [ 1 ] & 0x1 ) << 4 ) ; int y1 = (
             // tmp2 [ 3 ] << 8 ) | tmp2 [ 2 ] ; resno -> ptr = y1 ; // load
             // value from RAMPD:k __generic_ld_st ( resno , "ram" , 0 , 1 , 0 ,
             // y1 , 0 ) ; ESIL_A ( "r%d,=," , marker ) ; }