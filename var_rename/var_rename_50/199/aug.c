static OPCODE_DESC *avr_op_analyze(RAnal *isum, RAnalOp *op, ut64 mod,
                                   const ut8 *try0, int unknown2,
                                   CPU_MODEL *owner) {
  OPCODE_DESC *opcode_desc;
  ut16 ins = (try0[1] << 8) | try0[0];
  int fail;
  char *
      t; // initialize op struct memset ( op , 0 , sizeof ( RAnalOp ) ) ; op ->
         // ptr = UT64_MAX ; op -> val = UT64_MAX ; op -> jump = UT64_MAX ;
         // r_strbuf_init ( & op -> esil ) ; // process opcode for ( opcode_desc
         // = result ; opcode_desc -> handler ; opcode_desc ++ ) { if ( ( ins &
         // opcode_desc -> mask ) == opcode_desc -> selector ) { fail = 0 ; //
         // copy default cycles/size values op -> cycles = opcode_desc -> cycles
         // ; op -> size = opcode_desc -> size ; op -> type = opcode_desc ->
         // type ; op -> jump = UT64_MAX ; op -> fail = UT64_MAX ; // op->fail =
         // addr + op->size; op -> mod = mod ; // start void esil expression
         // r_strbuf_setf ( & op -> esil , "" ) ; // handle opcode opcode_desc
         // -> handler ( isum , op , try0 , unknown2 , & fail , owner ) ; if (
         // fail ) { goto INVALID_OP ; } if ( op -> cycles <= 0 ) { // eprintf
         // ("opcode %s @%"PFMT64x" returned 0 cycles.\n", opcode_desc->name,
         // op->addr); opcode_desc -> cycles = 2 ; } op -> nopcode = ( op ->
         // type == R_ANAL_OP_TYPE_UNK ) ; // remove trailing coma (COMETE LA
         // COMA) t = r_strbuf_get ( & op -> esil ) ; if ( t && strlen ( t ) > 1
         // ) { t += strlen ( t ) - 1 ; if ( * t == ',' ) { * t = '\0' ; } }
         // return opcode_desc ; } } // ignore reserved opcodes (if they have
         // not been caught by the previous loop) if ( ( ins & 0xff00 ) ==
         // 0xff00 && ( ins & 0xf ) > 7 ) { goto INVALID_OP ; } INVALID_OP : //
         // An unknown or invalid option has appeared. //  -- Throw pokeball! op
         // -> family = R_ANAL_OP_FAMILY_UNKNOWN ; op -> type =
         // R_ANAL_OP_TYPE_UNK ; op -> mod = mod ; op -> fail = UT64_MAX ; op ->
         // jump = UT64_MAX ; op -> ptr = UT64_MAX ; op -> val = UT64_MAX ; op
         // -> nopcode = 1 ; op -> cycles = 1 ; op -> size = 2 ; // launch esil
         // trap (for communicating upper layers about this weird // and stinky
         // situation r_strbuf_set ( & op -> esil , "1,$" ) ; return NULL ; }