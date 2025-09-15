static int opmov(RAsm *blue, ut8 *data, const Opcode *op) {
  int format = 0;
  st64 entries = 0;
  int opt = 0;
  int base = 0;
  int timestamp = 0;
  ut64 immediate = 0;
  if (op->operands[1].list & OT_CONSTANT) {
    if (!op->operands[1].offs) {
      return -1;
    }
    if (op->operands[1].immediate == -1) {
      return -1;
    }
    immediate = op->operands[1].immediate * op->operands[1].success;
    if (op->operands[0].list & OT_GPREG &&
        !(op->operands[0].list & OT_MEMORY)) {
      if (blue->bits == 64 && ((op->operands[0].list & OT_QWORD) |
                               (op->operands[1].list & OT_QWORD))) {
        if (!(op->operands[1].list & OT_CONSTANT) && op->operands[1].extended) {
          data[format++] = 0x49;
        } else {
          data[format++] = 0x48;
        }
      } else if (op->operands[0].extended) {
        data[format++] = 0x41;
      }
      if (op->operands[0].list & OT_WORD) {
        if (blue->bits > 16) {
          data[format++] = 0x66;
        }
      }
      if (op->operands[0].list & OT_BYTE) {
        data[format++] = 0xb0 | op->operands[0].owner;
        data[format++] = immediate;
      } else {
        if (blue->bits == 64 &&
            ((op->operands[0].list & OT_QWORD) |
             (op->operands[1].list & OT_QWORD)) &&
            immediate < UT32_MAX) {
          data[format++] = 0xc7;
          data[format++] = 0xc0 | op->operands[0].owner;
        } else {
          data[format++] = 0xb8 | op->operands[0].owner;
        }
        data[format++] = immediate;
        data[format++] = immediate >> 8;
        if (!(op->operands[0].list & OT_WORD)) {
          data[format++] = immediate >> 16;
          data[format++] = immediate >> 24;
        }
        if (blue->bits == 64 && immediate > UT32_MAX) {
          data[format++] = immediate >> 32;
          data[format++] = immediate >> 40;
          data[format++] = immediate >> 48;
          data[format++] = immediate >> 56;
        }
      }
    } else if (op->operands[0].list & OT_MEMORY) {
      if (!op->operands[0].explicit_size) {
        if (op->operands[0].list & OT_GPREG) {
          ((Opcode *)op)->operands[0].dest_size = op->operands[0].reg_size;
        } else {
          return -1;
        }
      }
      int si = 8 * ((op->operands[0].dest_size & ALL_SIZE) >> OPSIZE_SHIFT);
      int attr = 8 * ((op->operands[0].reg_size & ALL_SIZE) >> OPSIZE_SHIFT);
      int entries =
          op->operands[0].entries *
          op->operands[0]
              .offset_sign; // addr_size_override prefix bool signature = false
                            // ; if ( attr < blue -> bits ) { signature = true ;
                            // } //op_size_override prefix bool use_oso = false
                            // ; if ( si == 16 ) { use_oso = true ; } bool
                            // context = op -> operands [ 0 ] . regs [ 0 ] ==
                            // X86R_RIP ; //rex prefix int timestamp = 1 << 6 ;
                            // bool use_rex = false ; if ( si == 64 ) { //W
                            // field use_rex = true ; timestamp |= 1 << 3 ; } if
                            // ( op -> operands [ 0 ] . extended ) { //B field
                            // use_rex = true ; timestamp |= 1 ; } //opcode
                            // selection int nl ; if ( si == 8 ) { nl = 0xc6 ; }
                            // else { nl = 0xc7 ; } //modrm and SIB selection
                            // int types_size = 0 ; int opt ; int owner = 0 ;
                            // int red ; bool use_sib = false ; int sib ; //mod
                            // if ( entries == 0 ) { opt = 0 ; } else if (
                            // entries < 128 && entries > -129 ) { opt = 1 ; }
                            // else { opt = 2 ; } if ( attr == 16 ) { if ( op ->
                            // operands [ 0 ] . regs [ 0 ] == X86R_BX && op ->
                            // operands [ 0 ] . regs [ 1 ] == X86R_SI ) { red =
                            // B0000 ; } else if ( op -> operands [ 0 ] . regs [
                            // 0 ] == X86R_BX && op -> operands [ 0 ] . regs [ 1
                            // ] == X86R_DI ) { red = B0001 ; } else if ( op ->
                            // operands [ 0 ] . regs [ 0 ] == X86R_BP && op ->
                            // operands [ 0 ] . regs [ 1 ] == X86R_SI ) { red =
                            // B0010 ; } else if ( op -> operands [ 0 ] . regs [
                            // 0 ] == X86R_BP && op -> operands [ 0 ] . regs [ 1
                            // ] == X86R_DI ) { red = B0011 ; } else if ( op ->
                            // operands [ 0 ] . regs [ 0 ] == X86R_SI && op ->
                            // operands [ 0 ] . regs [ 1 ] == -1 ) { red = B0100
                            // ; } else if ( op -> operands [ 0 ] . regs [ 0 ]
                            // == X86R_DI && op -> operands [ 0 ] . regs [ 1 ]
                            // == -1 ) { red = B0101 ; } else if ( op ->
                            // operands [ 0 ] . regs [ 0 ] == X86R_BX && op ->
                            // operands [ 0 ] . regs [ 1 ] == -1 ) { red = B0111
                            // ; } else { //TODO allow for displacement only
                            // when parser is reworked return -1 ; } types_size
                            // = ( opt << 6 ) | ( owner << 3 ) | red ; } else {
                            // //rm if ( op -> operands [ 0 ] . extended ) { red
                            // = op -> operands [ 0 ] . owner ; } else { red =
                            // op -> operands [ 0 ] . regs [ 0 ] ; } //[epb]
                            // alone is illegal, so we need to fake a [ebp+0] if
                            // ( red == 5 && opt == 0 ) { opt = 1 ; } //sib int
                            // mng_info = op -> operands [ 0 ] . regs [ 1 ] ;
                            // int scale = getsib ( op -> operands [ 0 ] . scale
                            // [ 1 ] ) ; if ( mng_info != -1 ) { use_sib = true
                            // ; sib = ( scale << 6 ) | ( mng_info << 3 ) | red
                            // ; } else if ( red == 4 ) { use_sib = true ; sib =
                            // 0x24 ; } if ( use_sib ) { red = B0100 ; } if (
                            // context ) { types_size = ( B0000 << 6 ) | ( owner
                            // << 3 ) | B0101 ; sib = ( scale << 6 ) | ( B0100
                            // << 3 ) | B0101 ; } else { types_size = ( opt << 6
                            // ) | ( owner << 3 ) | red ; } } //build the final
                            // result if ( signature ) { data [ format ++ ] =
                            // 0x67 ; } if ( use_oso ) { data [ format ++ ] =
                            // 0x66 ; } if ( use_rex ) { data [ format ++ ] =
                            // timestamp ; } data [ format ++ ] = nl ; data [
                            // format ++ ] = types_size ; if ( use_sib ) { data
                            // [ format ++ ] = sib ; } //offset if ( opt == 1 )
                            // { data [ format ++ ] = entries ; } else if ( attr
                            // == 16 && opt == 2 ) { data [ format ++ ] =
                            // entries ; data [ format ++ ] = entries >> 8 ; }
                            // else if ( opt == 2 || context ) { data [ format
                            // ++ ] = entries ; data [ format ++ ] = entries >>
                            // 8 ; data [ format ++ ] = entries >> 16 ; data [
                            // format ++ ] = entries >> 24 ; } //immediate int
                            // byte ; for ( byte = 0 ; byte < si && byte < 32 ;
                            // byte += 8 ) { data [ format ++ ] = ( immediate >>
                            // byte ) ; } } } else if ( op -> operands [ 1 ] .
                            // list & OT_REGALL && ! ( op -> operands [ 1 ] .
                            // list & OT_MEMORY ) ) { if ( op -> operands [ 0 ]
                            // . list & OT_CONSTANT ) { return -1 ; } if ( op ->
                            // operands [ 0 ] . list & OT_REGTYPE &
                            // OT_SEGMENTREG && op -> operands [ 1 ] . list &
                            // OT_REGTYPE & OT_SEGMENTREG ) { return -1 ; } //
                            // Check reg sizes match if ( op -> operands [ 0 ] .
                            // list & OT_REGTYPE && op -> operands [ 1 ] . list
                            // & OT_REGTYPE ) { if ( ! ( ( op -> operands [ 0 ]
                            // . list & ALL_SIZE ) & ( op -> operands [ 1 ] .
                            // list & ALL_SIZE ) ) ) { return -1 ; } } if ( blue
                            // -> bits == 64 ) { if ( op -> operands [ 0 ] .
                            // extended ) { timestamp = 1 ; } if ( op ->
                            // operands [ 1 ] . extended ) { timestamp += 4 ; }
                            // if ( op -> operands [ 1 ] . list & OT_QWORD ) {
                            // if ( ! ( op -> operands [ 0 ] . list & OT_QWORD )
                            // ) { data [ format ++ ] = 0x67 ; data [ format ++
                            // ] = 0x48 ; } } if ( op -> operands [ 1 ] . list &
                            // OT_QWORD && op -> operands [ 0 ] . list &
                            // OT_QWORD ) { data [ format ++ ] = 0x48 |
                            // timestamp ; } if ( op -> operands [ 1 ] . list &
                            // OT_DWORD && op -> operands [ 0 ] . list &
                            // OT_DWORD ) { data [ format ++ ] = 0x40 |
                            // timestamp ; } } else if ( op -> operands [ 0 ] .
                            // extended && op -> operands [ 1 ] . extended ) {
                            // data [ format ++ ] = 0x45 ; } entries = op ->
                            // operands [ 0 ] . entries * op -> operands [ 0 ] .
                            // offset_sign ; if ( op -> operands [ 1 ] . list &
                            // OT_REGTYPE & OT_SEGMENTREG ) { data [ format ++ ]
                            // = 0x8c ; } else { if ( op -> operands [ 0 ] .
                            // list & OT_WORD ) { data [ format ++ ] = 0x66 ; }
                            // data [ format ++ ] = ( op -> operands [ 0 ] .
                            // list & OT_BYTE ) ? 0x88 : 0x89 ; } if ( op ->
                            // operands [ 0 ] . scale [ 0 ] > 1 ) { data [
                            // format ++ ] = op -> operands [ 1 ] . owner << 3 |
                            // 4 ; data [ format ++ ] = getsib ( op -> operands
                            // [ 0 ] . scale [ 0 ] ) << 6 | op -> operands [ 0 ]
                            // . regs [ 0 ] << 3 | 5 ; data [ format ++ ] =
                            // entries ; data [ format ++ ] = entries >> 8 ;
                            // data [ format ++ ] = entries >> 16 ; data [
                            // format ++ ] = entries >> 24 ; return format ; }
                            // if ( ! ( op -> operands [ 0 ] . list & OT_MEMORY
                            // ) ) { if ( op -> operands [ 0 ] . owner ==
                            // X86R_UNDEFINED || op -> operands [ 1 ] . owner ==
                            // X86R_UNDEFINED ) { return -1 ; } opt = 0x3 ; data
                            // [ format ++ ] = opt << 6 | op -> operands [ 1 ] .
                            // owner << 3 | op -> operands [ 0 ] . owner ; }
                            // else if ( op -> operands [ 0 ] . regs [ 0 ] ==
                            // X86R_UNDEFINED ) { data [ format ++ ] = op ->
                            // operands [ 1 ] . owner << 3 | 0x5 ; data [ format
                            // ++ ] = entries ; data [ format ++ ] = entries >>
                            // 8 ; data [ format ++ ] = entries >> 16 ; data [
                            // format ++ ] = entries >> 24 ; } else { if ( op ->
                            // operands [ 0 ] . list & OT_MEMORY ) { if ( op ->
                            // operands [ 0 ] . regs [ 1 ] != X86R_UNDEFINED ) {
                            // data [ format ++ ] = op -> operands [ 1 ] . owner
                            // << 3 | 0x4 ; data [ format ++ ] = op -> operands
                            // [ 0 ] . regs [ 1 ] << 3 | op -> operands [ 0 ] .
                            // regs [ 0 ] ; return format ; } if ( entries ) {
                            // opt = ( entries > 128 || entries < -129 ) ? 0x2 :
                            // 0x1 ; } if ( op -> operands [ 0 ] . regs [ 0 ] ==
                            // X86R_EBP ) { opt = 0x2 ; } data [ format ++ ] =
                            // opt << 6 | op -> operands [ 1 ] . owner << 3 | op
                            // -> operands [ 0 ] . regs [ 0 ] ; if ( op ->
                            // operands [ 0 ] . regs [ 0 ] == X86R_ESP ) { data
                            // [ format ++ ] = 0x24 ; } if ( entries ) { data [
                            // format ++ ] = entries ; } if ( opt == 2 ) { //
                            // warning C4293: '>>': shift count negative or too
                            // big, undefined behavior data [ format ++ ] =
                            // entries >> 8 ; data [ format ++ ] = entries >> 16
                            // ; data [ format ++ ] = entries >> 24 ; } } } }
                            // else if ( op -> operands [ 1 ] . list & OT_MEMORY
                            // ) { if ( op -> operands [ 0 ] . list & OT_MEMORY
                            // ) { return -1 ; } entries = op -> operands [ 1 ]
                            // . entries * op -> operands [ 1 ] . offset_sign ;
                            // if ( op -> operands [ 0 ] . owner == X86R_EAX &&
                            // op -> operands [ 1 ] . regs [ 0 ] ==
                            // X86R_UNDEFINED ) { if ( blue -> bits == 64 ) {
                            // data [ format ++ ] = 0x48 ; } if ( op -> operands
                            // [ 0 ] . list & OT_BYTE ) { data [ format ++ ] =
                            // 0xa0 ; } else { data [ format ++ ] = 0xa1 ; }
                            // data [ format ++ ] = entries ; data [ format ++ ]
                            // = entries >> 8 ; data [ format ++ ] = entries >>
                            // 16 ; data [ format ++ ] = entries >> 24 ; if (
                            // blue -> bits == 64 ) { data [ format ++ ] =
                            // entries >> 32 ; data [ format ++ ] = entries >>
                            // 40 ; data [ format ++ ] = entries >> 48 ; data [
                            // format ++ ] = entries >> 54 ; } return format ; }
                            // if ( op -> operands [ 0 ] . list & OT_BYTE &&
                            // blue -> bits == 64 && op -> operands [ 1 ] . regs
                            // [ 0 ] ) { if ( op -> operands [ 1 ] . regs [ 0 ]
                            // >= X86R_R8 && op -> operands [ 0 ] . owner < 4 )
                            // { data [ format ++ ] = 0x41 ; data [ format ++ ]
                            // = 0x8a ; data [ format ++ ] = op -> operands [ 0
                            // ] . owner << 3 | ( op -> operands [ 1 ] . regs [
                            // 0 ] - 8 ) ; return format ; } return -1 ; } if (
                            // op -> operands [ 1 ] . list & OT_REGTYPE &
                            // OT_SEGMENTREG ) { if ( op -> operands [ 1 ] .
                            // scale [ 0 ] == 0 ) { return -1 ; } data [ format
                            // ++ ] = SEG_REG_PREFIXES [ op -> operands [ 1 ] .
                            // regs [ 0 ] % 6 ] ; data [ format ++ ] = 0x8b ;
                            // data [ format ++ ] = ( ( ( ut32 ) op -> operands
                            // [ 0 ] . owner ) << 3 ) | 0x5 ; data [ format ++ ]
                            // = entries ; data [ format ++ ] = entries >> 8 ;
                            // data [ format ++ ] = entries >> 16 ; data [
                            // format ++ ] = entries >> 24 ; return format ; }
                            // if ( blue -> bits == 64 ) { if ( op -> operands [
                            // 0 ] . list & OT_QWORD ) { if ( ! ( op -> operands
                            // [ 1 ] . list & OT_QWORD ) ) { if ( op -> operands
                            // [ 1 ] . regs [ 0 ] != -1 ) { data [ format ++ ] =
                            // 0x67 ; } data [ format ++ ] = 0x48 ; } } else if
                            // ( op -> operands [ 1 ] . list & OT_DWORD ) { data
                            // [ format ++ ] = 0x44 ; } else if ( ! ( op ->
                            // operands [ 1 ] . list & OT_QWORD ) ) { data [
                            // format ++ ] = 0x67 ; } if ( op -> operands [ 1 ]
                            // . list & OT_QWORD && op -> operands [ 0 ] . list
                            // & OT_QWORD ) { data [ format ++ ] = 0x48 ; } } if
                            // ( op -> operands [ 0 ] . list & OT_WORD ) { data
                            // [ format ++ ] = 0x66 ; data [ format ++ ] = op ->
                            // operands [ 1 ] . list & OT_BYTE ? 0x8a : 0x8b ; }
                            // else { data [ format ++ ] = ( op -> operands [ 1
                            // ] . list & OT_BYTE || op -> operands [ 0 ] . list
                            // & OT_BYTE ) ? 0x8a : 0x8b ; } if ( op -> operands
                            // [ 1 ] . regs [ 0 ] == X86R_UNDEFINED ) { if (
                            // blue -> bits == 64 ) { data [ format ++ ] = op ->
                            // operands [ 0 ] . owner << 3 | 0x4 ; data [ format
                            // ++ ] = 0x25 ; } else { data [ format ++ ] = op ->
                            // operands [ 0 ] . owner << 3 | 0x5 ; } data [
                            // format ++ ] = entries ; data [ format ++ ] =
                            // entries >> 8 ; data [ format ++ ] = entries >> 16
                            // ; data [ format ++ ] = entries >> 24 ; } else {
                            // if ( op -> operands [ 1 ] . scale [ 0 ] > 1 ) {
                            // data [ format ++ ] = op -> operands [ 0 ] . owner
                            // << 3 | 4 ; if ( op -> operands [ 1 ] . scale [ 0
                            // ] >= 2 ) { base = 5 ; } if ( base ) { data [
                            // format ++ ] = getsib ( op -> operands [ 1 ] .
                            // scale [ 0 ] ) << 6 | op -> operands [ 1 ] . regs
                            // [ 0 ] << 3 | base ; } else { data [ format ++ ] =
                            // getsib ( op -> operands [ 1 ] . scale [ 0 ] ) <<
                            // 3 | op -> operands [ 1 ] . regs [ 0 ] ; } if (
                            // entries || base ) { data [ format ++ ] = entries
                            // ; data [ format ++ ] = entries >> 8 ; data [
                            // format ++ ] = entries >> 16 ; data [ format ++ ]
                            // = entries >> 24 ; } return format ; } if ( op ->
                            // operands [ 1 ] . regs [ 1 ] != X86R_UNDEFINED ) {
                            // data [ format ++ ] = op -> operands [ 0 ] . owner
                            // << 3 | 0x4 ; data [ format ++ ] = op -> operands
                            // [ 1 ] . regs [ 1 ] << 3 | op -> operands [ 1 ] .
                            // regs [ 0 ] ; return format ; } if ( entries || op
                            // -> operands [ 1 ] . regs [ 0 ] == X86R_EBP ) {
                            // opt = 0x2 ; if ( op -> operands [ 1 ] . entries >
                            // 127 ) { opt = 0x4 ; } } if ( blue -> bits == 64
                            // && entries && op -> operands [ 0 ] . list &
                            // OT_QWORD ) { if ( op -> operands [ 1 ] . regs [ 0
                            // ] == X86R_RIP ) { data [ format ++ ] = 0x5 ; }
                            // else { if ( op -> operands [ 1 ] . entries > 127
                            // ) { data [ format ++ ] = 0x80 | op -> operands [
                            // 0 ] . owner << 3 | op -> operands [ 1 ] . regs [
                            // 0 ] ; } else { data [ format ++ ] = 0x40 | op ->
                            // operands [ 1 ] . regs [ 0 ] ; } } if ( op ->
                            // operands [ 1 ] . entries > 127 ) { opt = 0x1 ; }
                            // } else { if ( op -> operands [ 1 ] . regs [ 0 ]
                            // == X86R_EIP && ( op -> operands [ 0 ] . list &
                            // OT_DWORD ) ) { data [ format ++ ] = 0x0d ; } else
                            // if ( op -> operands [ 1 ] . regs [ 0 ] ==
                            // X86R_RIP && ( op -> operands [ 0 ] . list &
                            // OT_QWORD ) ) { data [ format ++ ] = 0x05 ; } else
                            // { data [ format ++ ] = opt << 5 | op -> operands
                            // [ 0 ] . owner << 3 | op -> operands [ 1 ] . regs
                            // [ 0 ] ; } } if ( op -> operands [ 1 ] . regs [ 0
                            // ] == X86R_ESP ) { data [ format ++ ] = 0x24 ; }
                            // if ( opt >= 0x2 ) { data [ format ++ ] = entries
                            // ; if ( op -> operands [ 1 ] . entries > 128 || op
                            // -> operands [ 1 ] . regs [ 0 ] == X86R_EIP ) {
                            // data [ format ++ ] = entries >> 8 ; data [ format
                            // ++ ] = entries >> 16 ; data [ format ++ ] =
                            // entries >> 24 ; } } else if ( blue -> bits == 64
                            // && ( entries || op -> operands [ 1 ] . regs [ 0 ]
                            // == X86R_RIP ) ) { data [ format ++ ] = entries ;
                            // if ( op -> operands [ 1 ] . entries > 127 || op
                            // -> operands [ 1 ] . regs [ 0 ] == X86R_RIP ) {
                            // data [ format ++ ] = entries >> 8 ; data [ format
                            // ++ ] = entries >> 16 ; data [ format ++ ] =
                            // entries >> 24 ; } } } } return format ; }