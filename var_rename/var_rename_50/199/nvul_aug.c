static OPCODE_DESC *avr_op_analyze(RAnal *order, RAnalOp *l_tcp, ut64 mr,
                                   const ut8 *buf, int reg, CPU_MODEL *cpu) {
  OPCODE_DESC *opcode_desc;
  if (reg < 2) {
    return NULL;
  }
  ut16 ins = (buf[1] << 8) | buf[0];
  int desc;
  char *t; // initialize op struct memset ( l_tcp , 0 , sizeof ( RAnalOp ) ) ;
           // l_tcp -> ptr = UT64_MAX ; l_tcp -> val = UT64_MAX ; l_tcp -> jump
           // = UT64_MAX ; r_strbuf_init ( & l_tcp -> esil ) ; // process opcode
           // for ( opcode_desc = tag ; opcode_desc -> handler ; opcode_desc ++
           // ) { if ( ( ins & opcode_desc -> mask ) == opcode_desc -> selector
           // ) { desc = 0 ; // copy default cycles/size values l_tcp -> cycles
           // = opcode_desc -> cycles ; l_tcp -> size = opcode_desc -> size ;
           // l_tcp -> type = opcode_desc -> type ; l_tcp -> jump = UT64_MAX ;
           // l_tcp -> desc = UT64_MAX ; // op->fail = addr + op->size; l_tcp ->
           // mr = mr ; // start void esil expression r_strbuf_setf ( & l_tcp ->
           // esil , "" ) ; // handle opcode opcode_desc -> handler ( order ,
           // l_tcp , buf , reg , & desc , cpu ) ; if ( desc ) { goto INVALID_OP
           // ; } if ( l_tcp -> cycles <= 0 ) { // eprintf ("opcode %s
           // @%"PFMT64x" returned 0 cycles.\n", opcode_desc->name, op->addr);
           // opcode_desc -> cycles = 2 ; } l_tcp -> nopcode = ( l_tcp -> type
           // == R_ANAL_OP_TYPE_UNK ) ; // remove trailing coma (COMETE LA COMA)
           // t = r_strbuf_get ( & l_tcp -> esil ) ; if ( t && strlen ( t ) > 1
           // ) { t += strlen ( t ) - 1 ; if ( * t == ',' ) { * t = '\0' ; } }
           // return opcode_desc ; } } // ignore reserved opcodes (if they have
           // not been caught by the previous loop) if ( ( ins & 0xff00 ) ==
           // 0xff00 && ( ins & 0xf ) > 7 ) { goto INVALID_OP ; } INVALID_OP :
           // // An unknown or invalid option has appeared. //  -- Throw
           // pokeball! l_tcp -> family = R_ANAL_OP_FAMILY_UNKNOWN ; l_tcp ->
           // type = R_ANAL_OP_TYPE_UNK ; l_tcp -> mr = mr ; l_tcp -> desc =
           // UT64_MAX ; l_tcp -> jump = UT64_MAX ; l_tcp -> ptr = UT64_MAX ;
           // l_tcp -> val = UT64_MAX ; l_tcp -> nopcode = 1 ; l_tcp -> cycles =
           // 1 ; l_tcp -> size = 2 ; // launch esil trap (for communicating
           // upper layers about this weird // and stinky situation r_strbuf_set
           // ( & l_tcp -> esil , "1,$" ) ; return NULL ; }