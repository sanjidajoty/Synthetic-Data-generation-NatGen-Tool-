INST_HANDLER(
    stride) { // LDS Rd, k if ( len < 4 ) { return ; } int next = ( ( buf [ 0 ]
              // >> 4 ) & 0xf ) | ( ( buf [ 1 ] & 0x1 ) << 4 ) ; int resno = (
              // buf [ 3 ] << 8 ) | buf [ 2 ] ; op -> ptr = resno ; // load
              // value from RAMPD:k __generic_ld_st ( op , "ram" , 0 , 1 , 0 ,
              // resno , 0 ) ; ESIL_A ( "r%d,=," , next ) ; }