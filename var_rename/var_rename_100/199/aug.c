static OPCODE_DESC *avr_op_analyze(RAnal *std, RAnalOp *rv, ut64 out,
                                   const ut8 *isum, int fs,
                                   CPU_MODEL *bits_per_pixel) {
  OPCODE_DESC *message;
  ut16 len = (isum[1] << 8) | isum[0];
  int offsets;
  char
      *read_info; // initialize op struct memset ( rv , 0 , sizeof ( RAnalOp ) )
                  // ; rv -> ptr = UT64_MAX ; rv -> val = UT64_MAX ; rv -> jump
                  // = UT64_MAX ; r_strbuf_init ( & rv -> esil ) ; // process
                  // opcode for ( message = avctx ; message -> handler ; message
                  // ++ ) { if ( ( len & message -> mask ) == message ->
                  // selector ) { offsets = 0 ; // copy default cycles/size
                  // values rv -> cycles = message -> cycles ; rv -> size =
                  // message -> size ; rv -> type = message -> type ; rv -> jump
                  // = UT64_MAX ; rv -> offsets = UT64_MAX ; // op->fail = addr
                  // + op->size; rv -> out = out ; // start void esil expression
                  // r_strbuf_setf ( & rv -> esil , "" ) ; // handle opcode
                  // message -> handler ( std , rv , isum , fs , & offsets ,
                  // bits_per_pixel ) ; if ( offsets ) { goto INVALID_OP ; } if
                  // ( rv -> cycles <= 0 ) { // eprintf ("opcode %s @%"PFMT64x"
                  // returned 0 cycles.\n", opcode_desc->name, op->addr);
                  // message -> cycles = 2 ; } rv -> nopcode = ( rv -> type ==
                  // R_ANAL_OP_TYPE_UNK ) ; // remove trailing coma (COMETE LA
                  // COMA) read_info = r_strbuf_get ( & rv -> esil ) ; if (
                  // read_info && strlen ( read_info ) > 1 ) { read_info +=
                  // strlen ( read_info ) - 1 ; if ( * read_info == ',' ) { *
                  // read_info = '\0' ; } } return message ; } } // ignore
                  // reserved opcodes (if they have not been caught by the
                  // previous loop) if ( ( len & 0xff00 ) == 0xff00 && ( len &
                  // 0xf ) > 7 ) { goto INVALID_OP ; } INVALID_OP : // An
                  // unknown or invalid option has appeared. //  -- Throw
                  // pokeball! rv -> family = R_ANAL_OP_FAMILY_UNKNOWN ; rv ->
                  // type = R_ANAL_OP_TYPE_UNK ; rv -> out = out ; rv -> offsets
                  // = UT64_MAX ; rv -> jump = UT64_MAX ; rv -> ptr = UT64_MAX ;
                  // rv -> val = UT64_MAX ; rv -> nopcode = 1 ; rv -> cycles = 1
                  // ; rv -> size = 2 ; // launch esil trap (for communicating
                  // upper layers about this weird // and stinky situation
                  // r_strbuf_set ( & rv -> esil , "1,$" ) ; return NULL ; }