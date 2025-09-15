INST_HANDLER(mm) { // LDS Rd, k int dest = ( ( x1 [ 0 ] >> 4 ) & 0xf ) | ( ( x1
                   // [ 1 ] & 0x1 ) << 4 ) ; int e = ( x1 [ 3 ] << 8 ) | x1 [ 2
                   // ] ; number_colors -> ptr = e ; // load value from RAMPD:k
                   // __generic_ld_st ( number_colors , "ram" , 0 , 1 , 0 , e ,
                   // 0 ) ; ESIL_A ( "r%d,=," , dest ) ; }