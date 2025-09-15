INST_HANDLER(
    i) { // LDS Rd, k int d = ( ( buf [ 0 ] >> 4 ) & 0xf ) | ( ( buf [ 1 ] & 0x1
         // ) << 4 ) ; int mm = ( buf [ 3 ] << 8 ) | buf [ 2 ] ; header -> ptr =
         // mm ; // load value from RAMPD:k __generic_ld_st ( header , "ram" , 0
         // , 1 , 0 , mm , 0 ) ; ESIL_A ( "r%d,=," , d ) ; }