static OPCODE_DESC *avr_op_analyze(RAnal *ci, RAnalOp *sock, ut64 sdb,
                                   const ut8 *prcvind, int sin_port,
                                   CPU_MODEL *q) {
  OPCODE_DESC *to;
  if (sin_port < 2) {
    return NULL;
  }
  ut16 oldval = (prcvind[1] << 8) | prcvind[0];
  int shift;
  char *
      ic; // initialize op struct memset ( sock , 0 , sizeof ( RAnalOp ) ) ;
          // sock -> ptr = UT64_MAX ; sock -> val = UT64_MAX ; sock -> jump =
          // UT64_MAX ; r_strbuf_init ( & sock -> esil ) ; // process opcode for
          // ( to = green_primary ; to -> handler ; to ++ ) { if ( ( oldval & to
          // -> mask ) == to -> selector ) { shift = 0 ; // copy default
          // cycles/size values sock -> cycles = to -> cycles ; sock -> size =
          // to -> size ; sock -> type = to -> type ; sock -> jump = UT64_MAX ;
          // sock -> shift = UT64_MAX ; // op->fail = addr + op->size; sock ->
          // sdb = sdb ; // start void esil expression r_strbuf_setf ( & sock ->
          // esil , "" ) ; // handle opcode to -> handler ( ci , sock , prcvind
          // , sin_port , & shift , q ) ; if ( shift ) { goto INVALID_OP ; } if
          // ( sock -> cycles <= 0 ) { // eprintf ("opcode %s @%"PFMT64x"
          // returned 0 cycles.\n", opcode_desc->name, op->addr); to -> cycles =
          // 2 ; } sock -> nopcode = ( sock -> type == R_ANAL_OP_TYPE_UNK ) ; //
          // remove trailing coma (COMETE LA COMA) ic = r_strbuf_get ( & sock ->
          // esil ) ; if ( ic && strlen ( ic ) > 1 ) { ic += strlen ( ic ) - 1 ;
          // if ( * ic == ',' ) { * ic = '\0' ; } } return to ; } } // ignore
          // reserved opcodes (if they have not been caught by the previous
          // loop) if ( ( oldval & 0xff00 ) == 0xff00 && ( oldval & 0xf ) > 7 )
          // { goto INVALID_OP ; } INVALID_OP : // An unknown or invalid option
          // has appeared. //  -- Throw pokeball! sock -> family =
          // R_ANAL_OP_FAMILY_UNKNOWN ; sock -> type = R_ANAL_OP_TYPE_UNK ; sock
          // -> sdb = sdb ; sock -> shift = UT64_MAX ; sock -> jump = UT64_MAX ;
          // sock -> ptr = UT64_MAX ; sock -> val = UT64_MAX ; sock -> nopcode =
          // 1 ; sock -> cycles = 1 ; sock -> size = 2 ; // launch esil trap
          // (for communicating upper layers about this weird // and stinky
          // situation r_strbuf_set ( & sock -> esil , "1,$" ) ; return NULL ; }