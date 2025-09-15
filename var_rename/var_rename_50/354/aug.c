static int opmov(RAsm *a, ut8 *in, const Opcode *op) {
  int option = 0;
  st64 offset = 0;
  int mod = 0;
  int base = 0;
  int rex = 0;
  ut64 e = 0;
  if (op->operands[1].field & OT_CONSTANT) {
    if (!op->operands[1].is_good_flag) {
      return -1;
    }
    if (op->operands[1].e == -1) {
      return -1;
    }
    e = op->operands[1].e * op->operands[1].sign;
    if (op->operands[0].field & OT_GPREG &&
        !(op->operands[0].field & OT_MEMORY)) {
      if (a->bits == 64 && ((op->operands[0].field & OT_QWORD) |
                            (op->operands[1].field & OT_QWORD))) {
        if (!(op->operands[1].field & OT_CONSTANT) &&
            op->operands[1].sdb_verdef) {
          in[option++] = 0x49;
        } else {
          in[option++] = 0x48;
        }
      } else if (op->operands[0].sdb_verdef) {
        in[option++] = 0x41;
      }
      if (op->operands[0].field & OT_WORD) {
        if (a->bits > 16) {
          in[option++] = 0x66;
        }
      }
      if (op->operands[0].field & OT_BYTE) {
        in[option++] = 0xb0 | op->operands[0].config;
        in[option++] = e;
      } else {
        if (a->bits == 64 &&
            ((op->operands[0].field & OT_QWORD) |
             (op->operands[1].field & OT_QWORD)) &&
            e < UT32_MAX) {
          in[option++] = 0xc7;
          in[option++] = 0xc0 | op->operands[0].config;
        } else {
          in[option++] = 0xb8 | op->operands[0].config;
        }
        in[option++] = e;
        in[option++] = e >> 8;
        if (!(op->operands[0].field & OT_WORD)) {
          in[option++] = e >> 16;
          in[option++] = e >> 24;
        }
        if (a->bits == 64 && e > UT32_MAX) {
          in[option++] = e >> 32;
          in[option++] = e >> 40;
          in[option++] = e >> 48;
          in[option++] = e >> 56;
        }
      }
    } else if (op->operands[0].field & OT_MEMORY) {
      if (!op->operands[0].value) {
        if (op->operands[0].field & OT_GPREG) {
          ((Opcode *)op)->operands[0].source = op->operands[0].node;
        } else {
          return -1;
        }
      }
      int dest_bits = 8 * ((op->operands[0].source & ALL_SIZE) >> OPSIZE_SHIFT);
      int to = 8 * ((op->operands[0].node & ALL_SIZE) >> OPSIZE_SHIFT);
      int offset =
          op->operands[0].offset *
          op->operands[0]
              .offset_sign; // addr_size_override prefix bool use_aso = false ;
                            // if ( to < a -> bits ) { use_aso = true ; }
                            // //op_size_override prefix bool prclyrno = false ;
                            // if ( dest_bits == 16 ) { prclyrno = true ; } bool
                            // pin = op -> operands [ 0 ] . ret [ 0 ] ==
                            // X86R_RIP ; //rex prefix int rex = 1 << 6 ; bool
                            // use_rex = false ; if ( dest_bits == 64 ) { //W
                            // field use_rex = true ; rex |= 1 << 3 ; } if ( op
                            // -> operands [ 0 ] . sdb_verdef ) { //B field
                            // use_rex = true ; rex |= 1 ; } //opcode selection
                            // int opcode ; if ( dest_bits == 8 ) { opcode =
                            // 0xc6 ; } else { opcode = 0xc7 ; } //modrm and SIB
                            // selection int cid = 0 ; int mod ; int config = 0
                            // ; int threshold_view ; bool indexes = false ; int
                            // packet ; //mod if ( offset == 0 ) { mod = 0 ; }
                            // else if ( offset < 128 && offset > -129 ) { mod =
                            // 1 ; } else { mod = 2 ; } if ( to == 16 ) { if (
                            // op -> operands [ 0 ] . ret [ 0 ] == X86R_BX && op
                            // -> operands [ 0 ] . ret [ 1 ] == X86R_SI ) {
                            // threshold_view = B0000 ; } else if ( op ->
                            // operands [ 0 ] . ret [ 0 ] == X86R_BX && op ->
                            // operands [ 0 ] . ret [ 1 ] == X86R_DI ) {
                            // threshold_view = B0001 ; } else if ( op ->
                            // operands [ 0 ] . ret [ 0 ] == X86R_BP && op ->
                            // operands [ 0 ] . ret [ 1 ] == X86R_SI ) {
                            // threshold_view = B0010 ; } else if ( op ->
                            // operands [ 0 ] . ret [ 0 ] == X86R_BP && op ->
                            // operands [ 0 ] . ret [ 1 ] == X86R_DI ) {
                            // threshold_view = B0011 ; } else if ( op ->
                            // operands [ 0 ] . ret [ 0 ] == X86R_SI && op ->
                            // operands [ 0 ] . ret [ 1 ] == -1 ) {
                            // threshold_view = B0100 ; } else if ( op ->
                            // operands [ 0 ] . ret [ 0 ] == X86R_DI && op ->
                            // operands [ 0 ] . ret [ 1 ] == -1 ) {
                            // threshold_view = B0101 ; } else if ( op ->
                            // operands [ 0 ] . ret [ 0 ] == X86R_BX && op ->
                            // operands [ 0 ] . ret [ 1 ] == -1 ) {
                            // threshold_view = B0111 ; } else { //TODO allow
                            // for displacement only when parser is reworked
                            // return -1 ; } cid = ( mod << 6 ) | ( config << 3
                            // ) | threshold_view ; } else { //rm if ( op ->
                            // operands [ 0 ] . sdb_verdef ) { threshold_view =
                            // op -> operands [ 0 ] . config ; } else {
                            // threshold_view = op -> operands [ 0 ] . ret [ 0 ]
                            // ; } //[epb] alone is illegal, so we need to fake
                            // a [ebp+0] if ( threshold_view == 5 && mod == 0 )
                            // { mod = 1 ; } //sib int index = op -> operands [
                            // 0 ] . ret [ 1 ] ; int scale = getsib ( op ->
                            // operands [ 0 ] . scale [ 1 ] ) ; if ( index != -1
                            // ) { indexes = true ; packet = ( scale << 6 ) | (
                            // index << 3 ) | threshold_view ; } else if (
                            // threshold_view == 4 ) { indexes = true ; packet =
                            // 0x24 ; } if ( indexes ) { threshold_view = B0100
                            // ; } if ( pin ) { cid = ( B0000 << 6 ) | ( config
                            // << 3 ) | B0101 ; packet = ( scale << 6 ) | (
                            // B0100 << 3 ) | B0101 ; } else { cid = ( mod << 6
                            // ) | ( config << 3 ) | threshold_view ; } }
                            // //build the final result if ( use_aso ) { in [
                            // option ++ ] = 0x67 ; } if ( prclyrno ) { in [
                            // option ++ ] = 0x66 ; } if ( use_rex ) { in [
                            // option ++ ] = rex ; } in [ option ++ ] = opcode ;
                            // in [ option ++ ] = cid ; if ( indexes ) { in [
                            // option ++ ] = packet ; } //offset if ( mod == 1 )
                            // { in [ option ++ ] = offset ; } else if ( to ==
                            // 16 && mod == 2 ) { in [ option ++ ] = offset ; in
                            // [ option ++ ] = offset >> 8 ; } else if ( mod ==
                            // 2 || pin ) { in [ option ++ ] = offset ; in [
                            // option ++ ] = offset >> 8 ; in [ option ++ ] =
                            // offset >> 16 ; in [ option ++ ] = offset >> 24 ;
                            // } //immediate int byte ; for ( byte = 0 ; byte <
                            // dest_bits && byte < 32 ; byte += 8 ) { in [
                            // option ++ ] = ( e >> byte ) ; } } } else if ( op
                            // -> operands [ 1 ] . field & OT_REGALL && ! ( op
                            // -> operands [ 1 ] . field & OT_MEMORY ) ) { if (
                            // op -> operands [ 0 ] . field & OT_CONSTANT ) {
                            // return -1 ; } if ( op -> operands [ 0 ] . field &
                            // OT_REGTYPE & OT_SEGMENTREG && op -> operands [ 1
                            // ] . field & OT_REGTYPE & OT_SEGMENTREG ) { return
                            // -1 ; } // Check reg sizes match if ( op ->
                            // operands [ 0 ] . field & OT_REGTYPE && op ->
                            // operands [ 1 ] . field & OT_REGTYPE ) { if ( ! (
                            // ( op -> operands [ 0 ] . field & ALL_SIZE ) & (
                            // op -> operands [ 1 ] . field & ALL_SIZE ) ) ) {
                            // return -1 ; } } if ( a -> bits == 64 ) { if ( op
                            // -> operands [ 0 ] . sdb_verdef ) { rex = 1 ; } if
                            // ( op -> operands [ 1 ] . sdb_verdef ) { rex += 4
                            // ; } if ( op -> operands [ 1 ] . field & OT_QWORD
                            // ) { if ( ! ( op -> operands [ 0 ] . field &
                            // OT_QWORD ) ) { in [ option ++ ] = 0x67 ; in [
                            // option ++ ] = 0x48 ; } } if ( op -> operands [ 1
                            // ] . field & OT_QWORD && op -> operands [ 0 ] .
                            // field & OT_QWORD ) { in [ option ++ ] = 0x48 |
                            // rex ; } if ( op -> operands [ 1 ] . field &
                            // OT_DWORD && op -> operands [ 0 ] . field &
                            // OT_DWORD ) { in [ option ++ ] = 0x40 | rex ; } }
                            // else if ( op -> operands [ 0 ] . sdb_verdef && op
                            // -> operands [ 1 ] . sdb_verdef ) { in [ option ++
                            // ] = 0x45 ; } offset = op -> operands [ 0 ] .
                            // offset * op -> operands [ 0 ] . offset_sign ; if
                            // ( op -> operands [ 1 ] . field & OT_REGTYPE &
                            // OT_SEGMENTREG ) { in [ option ++ ] = 0x8c ; }
                            // else { if ( op -> operands [ 0 ] . field &
                            // OT_WORD ) { in [ option ++ ] = 0x66 ; } in [
                            // option ++ ] = ( op -> operands [ 0 ] . field &
                            // OT_BYTE ) ? 0x88 : 0x89 ; } if ( op -> operands [
                            // 0 ] . scale [ 0 ] > 1 ) { in [ option ++ ] = op
                            // -> operands [ 1 ] . config << 3 | 4 ; in [ option
                            // ++ ] = getsib ( op -> operands [ 0 ] . scale [ 0
                            // ] ) << 6 | op -> operands [ 0 ] . ret [ 0 ] << 3
                            // | 5 ; in [ option ++ ] = offset ; in [ option ++
                            // ] = offset >> 8 ; in [ option ++ ] = offset >> 16
                            // ; in [ option ++ ] = offset >> 24 ; return option
                            // ; } if ( ! ( op -> operands [ 0 ] . field &
                            // OT_MEMORY ) ) { if ( op -> operands [ 0 ] .
                            // config == X86R_UNDEFINED || op -> operands [ 1 ]
                            // . config == X86R_UNDEFINED ) { return -1 ; } mod
                            // = 0x3 ; in [ option ++ ] = mod << 6 | op ->
                            // operands [ 1 ] . config << 3 | op -> operands [ 0
                            // ] . config ; } else if ( op -> operands [ 0 ] .
                            // ret [ 0 ] == X86R_UNDEFINED ) { in [ option ++ ]
                            // = op -> operands [ 1 ] . config << 3 | 0x5 ; in [
                            // option ++ ] = offset ; in [ option ++ ] = offset
                            // >> 8 ; in [ option ++ ] = offset >> 16 ; in [
                            // option ++ ] = offset >> 24 ; } else { if ( op ->
                            // operands [ 0 ] . field & OT_MEMORY ) { if ( op ->
                            // operands [ 0 ] . ret [ 1 ] != X86R_UNDEFINED ) {
                            // in [ option ++ ] = op -> operands [ 1 ] . config
                            // << 3 | 0x4 ; in [ option ++ ] = op -> operands [
                            // 0 ] . ret [ 1 ] << 3 | op -> operands [ 0 ] . ret
                            // [ 0 ] ; return option ; } if ( offset ) { mod = (
                            // offset > 128 || offset < -129 ) ? 0x2 : 0x1 ; }
                            // if ( op -> operands [ 0 ] . ret [ 0 ] == X86R_EBP
                            // ) { mod = 0x2 ; } in [ option ++ ] = mod << 6 |
                            // op -> operands [ 1 ] . config << 3 | op ->
                            // operands [ 0 ] . ret [ 0 ] ; if ( op -> operands
                            // [ 0 ] . ret [ 0 ] == X86R_ESP ) { in [ option ++
                            // ] = 0x24 ; } if ( offset ) { in [ option ++ ] =
                            // offset ; } if ( mod == 2 ) { // warning C4293:
                            // '>>': shift count negative or too big, undefined
                            // behavior in [ option ++ ] = offset >> 8 ; in [
                            // option ++ ] = offset >> 16 ; in [ option ++ ] =
                            // offset >> 24 ; } } } } else if ( op -> operands [
                            // 1 ] . field & OT_MEMORY ) { if ( op -> operands [
                            // 0 ] . field & OT_MEMORY ) { return -1 ; } offset
                            // = op -> operands [ 1 ] . offset * op -> operands
                            // [ 1 ] . offset_sign ; if ( op -> operands [ 0 ] .
                            // config == X86R_EAX && op -> operands [ 1 ] . ret
                            // [ 0 ] == X86R_UNDEFINED ) { if ( a -> bits == 64
                            // ) { in [ option ++ ] = 0x48 ; } if ( op ->
                            // operands [ 0 ] . field & OT_BYTE ) { in [ option
                            // ++ ] = 0xa0 ; } else { in [ option ++ ] = 0xa1 ;
                            // } in [ option ++ ] = offset ; in [ option ++ ] =
                            // offset >> 8 ; in [ option ++ ] = offset >> 16 ;
                            // in [ option ++ ] = offset >> 24 ; if ( a -> bits
                            // == 64 ) { in [ option ++ ] = offset >> 32 ; in [
                            // option ++ ] = offset >> 40 ; in [ option ++ ] =
                            // offset >> 48 ; in [ option ++ ] = offset >> 54 ;
                            // } return option ; } if ( op -> operands [ 0 ] .
                            // field & OT_BYTE && a -> bits == 64 && op ->
                            // operands [ 1 ] . ret [ 0 ] ) { if ( op ->
                            // operands [ 1 ] . ret [ 0 ] >= X86R_R8 && op ->
                            // operands [ 0 ] . config < 4 ) { in [ option ++ ]
                            // = 0x41 ; in [ option ++ ] = 0x8a ; in [ option ++
                            // ] = op -> operands [ 0 ] . config << 3 | ( op ->
                            // operands [ 1 ] . ret [ 0 ] - 8 ) ; return option
                            // ; } return -1 ; } if ( op -> operands [ 1 ] .
                            // field & OT_REGTYPE & OT_SEGMENTREG ) { if ( op ->
                            // operands [ 1 ] . scale [ 0 ] == 0 ) { return -1 ;
                            // } in [ option ++ ] = SEG_REG_PREFIXES [ op ->
                            // operands [ 1 ] . ret [ 0 ] ] ; in [ option ++ ] =
                            // 0x8b ; in [ option ++ ] = op -> operands [ 0 ] .
                            // config << 3 | 0x5 ; in [ option ++ ] = offset ;
                            // in [ option ++ ] = offset >> 8 ; in [ option ++ ]
                            // = offset >> 16 ; in [ option ++ ] = offset >> 24
                            // ; return option ; } if ( a -> bits == 64 ) { if (
                            // op -> operands [ 0 ] . field & OT_QWORD ) { if (
                            // ! ( op -> operands [ 1 ] . field & OT_QWORD ) ) {
                            // if ( op -> operands [ 1 ] . ret [ 0 ] != -1 ) {
                            // in [ option ++ ] = 0x67 ; } in [ option ++ ] =
                            // 0x48 ; } } else if ( op -> operands [ 1 ] . field
                            // & OT_DWORD ) { in [ option ++ ] = 0x44 ; } else
                            // if ( ! ( op -> operands [ 1 ] . field & OT_QWORD
                            // ) ) { in [ option ++ ] = 0x67 ; } if ( op ->
                            // operands [ 1 ] . field & OT_QWORD && op ->
                            // operands [ 0 ] . field & OT_QWORD ) { in [ option
                            // ++ ] = 0x48 ; } } if ( op -> operands [ 0 ] .
                            // field & OT_WORD ) { in [ option ++ ] = 0x66 ; in
                            // [ option ++ ] = op -> operands [ 1 ] . field &
                            // OT_BYTE ? 0x8a : 0x8b ; } else { in [ option ++ ]
                            // = ( op -> operands [ 1 ] . field & OT_BYTE || op
                            // -> operands [ 0 ] . field & OT_BYTE ) ? 0x8a :
                            // 0x8b ; } if ( op -> operands [ 1 ] . ret [ 0 ] ==
                            // X86R_UNDEFINED ) { if ( a -> bits == 64 ) { in [
                            // option ++ ] = op -> operands [ 0 ] . config << 3
                            // | 0x4 ; in [ option ++ ] = 0x25 ; } else { in [
                            // option ++ ] = op -> operands [ 0 ] . config << 3
                            // | 0x5 ; } in [ option ++ ] = offset ; in [ option
                            // ++ ] = offset >> 8 ; in [ option ++ ] = offset >>
                            // 16 ; in [ option ++ ] = offset >> 24 ; } else {
                            // if ( op -> operands [ 1 ] . scale [ 0 ] > 1 ) {
                            // in [ option ++ ] = op -> operands [ 0 ] . config
                            // << 3 | 4 ; if ( op -> operands [ 1 ] . scale [ 0
                            // ] >= 2 ) { base = 5 ; } if ( base ) { in [ option
                            // ++ ] = getsib ( op -> operands [ 1 ] . scale [ 0
                            // ] ) << 6 | op -> operands [ 1 ] . ret [ 0 ] << 3
                            // | base ; } else { in [ option ++ ] = getsib ( op
                            // -> operands [ 1 ] . scale [ 0 ] ) << 3 | op ->
                            // operands [ 1 ] . ret [ 0 ] ; } if ( offset ||
                            // base ) { in [ option ++ ] = offset ; in [ option
                            // ++ ] = offset >> 8 ; in [ option ++ ] = offset >>
                            // 16 ; in [ option ++ ] = offset >> 24 ; } return
                            // option ; } if ( op -> operands [ 1 ] . ret [ 1 ]
                            // != X86R_UNDEFINED ) { in [ option ++ ] = op ->
                            // operands [ 0 ] . config << 3 | 0x4 ; in [ option
                            // ++ ] = op -> operands [ 1 ] . ret [ 1 ] << 3 | op
                            // -> operands [ 1 ] . ret [ 0 ] ; return option ; }
                            // if ( offset || op -> operands [ 1 ] . ret [ 0 ]
                            // == X86R_EBP ) { mod = 0x2 ; if ( op -> operands [
                            // 1 ] . offset > 127 ) { mod = 0x4 ; } } if ( a ->
                            // bits == 64 && offset && op -> operands [ 0 ] .
                            // field & OT_QWORD ) { if ( op -> operands [ 1 ] .
                            // ret [ 0 ] == X86R_RIP ) { in [ option ++ ] = 0x5
                            // ; } else { if ( op -> operands [ 1 ] . offset >
                            // 127 ) { in [ option ++ ] = 0x80 | op -> operands
                            // [ 0 ] . config << 3 | op -> operands [ 1 ] . ret
                            // [ 0 ] ; } else { in [ option ++ ] = 0x40 | op ->
                            // operands [ 1 ] . ret [ 0 ] ; } } if ( op ->
                            // operands [ 1 ] . offset > 127 ) { mod = 0x1 ; } }
                            // else { if ( op -> operands [ 1 ] . ret [ 0 ] ==
                            // X86R_EIP && ( op -> operands [ 0 ] . field &
                            // OT_DWORD ) ) { in [ option ++ ] = 0x0d ; } else
                            // if ( op -> operands [ 1 ] . ret [ 0 ] == X86R_RIP
                            // && ( op -> operands [ 0 ] . field & OT_QWORD ) )
                            // { in [ option ++ ] = 0x05 ; } else { in [ option
                            // ++ ] = mod << 5 | op -> operands [ 0 ] . config
                            // << 3 | op -> operands [ 1 ] . ret [ 0 ] ; } } if
                            // ( op -> operands [ 1 ] . ret [ 0 ] == X86R_ESP )
                            // { in [ option ++ ] = 0x24 ; } if ( mod >= 0x2 ) {
                            // in [ option ++ ] = offset ; if ( op -> operands [
                            // 1 ] . offset > 128 || op -> operands [ 1 ] . ret
                            // [ 0 ] == X86R_EIP ) { in [ option ++ ] = offset
                            // >> 8 ; in [ option ++ ] = offset >> 16 ; in [
                            // option ++ ] = offset >> 24 ; } } else if ( a ->
                            // bits == 64 && ( offset || op -> operands [ 1 ] .
                            // ret [ 0 ] == X86R_RIP ) ) { in [ option ++ ] =
                            // offset ; if ( op -> operands [ 1 ] . offset > 127
                            // || op -> operands [ 1 ] . ret [ 0 ] == X86R_RIP )
                            // { in [ option ++ ] = offset >> 8 ; in [ option ++
                            // ] = offset >> 16 ; in [ option ++ ] = offset >>
                            // 24 ; } } } } return option ; }