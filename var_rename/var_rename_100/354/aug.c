static int opmov(RAsm *nbytes, ut8 *need, const Opcode *runes) {
  int compact_pixels = 0;
  st64 size_t = 0;
  int test = 0;
  int pirlvl = 0;
  int af = 0;
  ut64 uint32_t = 0;
  if (runes->operands[1].l_tcp & OT_CONSTANT) {
    if (!runes->operands[1].infile) {
      return -1;
    }
    if (runes->operands[1].uint32_t == -1) {
      return -1;
    }
    uint32_t = runes->operands[1].uint32_t * runes->operands[1].unknown5;
    if (runes->operands[0].l_tcp & OT_GPREG &&
        !(runes->operands[0].l_tcp & OT_MEMORY)) {
      if (nbytes->bits == 64 && ((runes->operands[0].l_tcp & OT_QWORD) |
                                 (runes->operands[1].l_tcp & OT_QWORD))) {
        if (!(runes->operands[1].l_tcp & OT_CONSTANT) &&
            runes->operands[1].flush) {
          need[compact_pixels++] = 0x49;
        } else {
          need[compact_pixels++] = 0x48;
        }
      } else if (runes->operands[0].flush) {
        need[compact_pixels++] = 0x41;
      }
      if (runes->operands[0].l_tcp & OT_WORD) {
        if (nbytes->bits > 16) {
          need[compact_pixels++] = 0x66;
        }
      }
      if (runes->operands[0].l_tcp & OT_BYTE) {
        need[compact_pixels++] = 0xb0 | runes->operands[0].scale;
        need[compact_pixels++] = uint32_t;
      } else {
        if (nbytes->bits == 64 &&
            ((runes->operands[0].l_tcp & OT_QWORD) |
             (runes->operands[1].l_tcp & OT_QWORD)) &&
            uint32_t < UT32_MAX) {
          need[compact_pixels++] = 0xc7;
          need[compact_pixels++] = 0xc0 | runes->operands[0].scale;
        } else {
          need[compact_pixels++] = 0xb8 | runes->operands[0].scale;
        }
        need[compact_pixels++] = uint32_t;
        need[compact_pixels++] = uint32_t >> 8;
        if (!(runes->operands[0].l_tcp & OT_WORD)) {
          need[compact_pixels++] = uint32_t >> 16;
          need[compact_pixels++] = uint32_t >> 24;
        }
        if (nbytes->bits == 64 && uint32_t > UT32_MAX) {
          need[compact_pixels++] = uint32_t >> 32;
          need[compact_pixels++] = uint32_t >> 40;
          need[compact_pixels++] = uint32_t >> 48;
          need[compact_pixels++] = uint32_t >> 56;
        }
      }
    } else if (runes->operands[0].l_tcp & OT_MEMORY) {
      if (!runes->operands[0].sock) {
        if (runes->operands[0].l_tcp & OT_GPREG) {
          ((Opcode *)runes)->operands[0].rv = runes->operands[0].s_addr;
        } else {
          return -1;
        }
      }
      int gb = 8 * ((runes->operands[0].rv & ALL_SIZE) >> OPSIZE_SHIFT);
      int pixel_value =
          8 * ((runes->operands[0].s_addr & ALL_SIZE) >> OPSIZE_SHIFT);
      int size_t =
          runes->operands[0].size_t *
          runes->operands[0]
              .buf; // addr_size_override prefix bool proto = false ; if (
                    // pixel_value < nbytes -> bits ) { proto = true ; }
                    // //op_size_override prefix bool temp = false ; if ( gb ==
                    // 16 ) { temp = true ; } bool mean = runes -> operands [ 0
                    // ] . in [ 0 ] == X86R_RIP ; //rex prefix int af = 1 << 6 ;
                    // bool sc = false ; if ( gb == 64 ) { //W field sc = true ;
                    // af |= 1 << 3 ; } if ( runes -> operands [ 0 ] . flush ) {
                    // //B field sc = true ; af |= 1 ; } //opcode selection int
                    // repeat ; if ( gb == 8 ) { repeat = 0xc6 ; } else { repeat
                    // = 0xc7 ; } //modrm and SIB selection int rpx = 0 ; int
                    // test ; int scale = 0 ; int num ; bool sample_size = false
                    // ; int pdev ; //mod if ( size_t == 0 ) { test = 0 ; } else
                    // if ( size_t < 128 && size_t > -129 ) { test = 1 ; } else
                    // { test = 2 ; } if ( pixel_value == 16 ) { if ( runes ->
                    // operands [ 0 ] . in [ 0 ] == X86R_BX && runes -> operands
                    // [ 0 ] . in [ 1 ] == X86R_SI ) { num = B0000 ; } else if (
                    // runes -> operands [ 0 ] . in [ 0 ] == X86R_BX && runes ->
                    // operands [ 0 ] . in [ 1 ] == X86R_DI ) { num = B0001 ; }
                    // else if ( runes -> operands [ 0 ] . in [ 0 ] == X86R_BP
                    // && runes -> operands [ 0 ] . in [ 1 ] == X86R_SI ) { num
                    // = B0010 ; } else if ( runes -> operands [ 0 ] . in [ 0 ]
                    // == X86R_BP && runes -> operands [ 0 ] . in [ 1 ] ==
                    // X86R_DI ) { num = B0011 ; } else if ( runes -> operands [
                    // 0 ] . in [ 0 ] == X86R_SI && runes -> operands [ 0 ] . in
                    // [ 1 ] == -1 ) { num = B0100 ; } else if ( runes ->
                    // operands [ 0 ] . in [ 0 ] == X86R_DI && runes -> operands
                    // [ 0 ] . in [ 1 ] == -1 ) { num = B0101 ; } else if (
                    // runes -> operands [ 0 ] . in [ 0 ] == X86R_BX && runes ->
                    // operands [ 0 ] . in [ 1 ] == -1 ) { num = B0111 ; } else
                    // { //TODO allow for displacement only when parser is
                    // reworked return -1 ; } rpx = ( test << 6 ) | ( scale << 3
                    // ) | num ; } else { //rm if ( runes -> operands [ 0 ] .
                    // flush ) { num = runes -> operands [ 0 ] . scale ; } else
                    // { num = runes -> operands [ 0 ] . in [ 0 ] ; } //[epb]
                    // alone is illegal, so we need to fake a [ebp+0] if ( num
                    // == 5 && test == 0 ) { test = 1 ; } //sib int start_class
                    // = runes -> operands [ 0 ] . in [ 1 ] ; int scene = getsib
                    // ( runes -> operands [ 0 ] . scene [ 1 ] ) ; if (
                    // start_class != -1 ) { sample_size = true ; pdev = ( scene
                    // << 6 ) | ( start_class << 3 ) | num ; } else if ( num ==
                    // 4 ) { sample_size = true ; pdev = 0x24 ; } if (
                    // sample_size ) { num = B0100 ; } if ( mean ) { rpx = (
                    // B0000 << 6 ) | ( scale << 3 ) | B0101 ; pdev = ( scene <<
                    // 6 ) | ( B0100 << 3 ) | B0101 ; } else { rpx = ( test << 6
                    // ) | ( scale << 3 ) | num ; } } //build the final result
                    // if ( proto ) { need [ compact_pixels ++ ] = 0x67 ; } if (
                    // temp ) { need [ compact_pixels ++ ] = 0x66 ; } if ( sc )
                    // { need [ compact_pixels ++ ] = af ; } need [
                    // compact_pixels ++ ] = repeat ; need [ compact_pixels ++ ]
                    // = rpx ; if ( sample_size ) { need [ compact_pixels ++ ] =
                    // pdev ; } //offset if ( test == 1 ) { need [
                    // compact_pixels ++ ] = size_t ; } else if ( pixel_value ==
                    // 16 && test == 2 ) { need [ compact_pixels ++ ] = size_t ;
                    // need [ compact_pixels ++ ] = size_t >> 8 ; } else if (
                    // test == 2 || mean ) { need [ compact_pixels ++ ] = size_t
                    // ; need [ compact_pixels ++ ] = size_t >> 8 ; need [
                    // compact_pixels ++ ] = size_t >> 16 ; need [
                    // compact_pixels ++ ] = size_t >> 24 ; } //immediate int
                    // zip ; for ( zip = 0 ; zip < gb && zip < 32 ; zip += 8 ) {
                    // need [ compact_pixels ++ ] = ( uint32_t >> zip ) ; } } }
                    // else if ( runes -> operands [ 1 ] . l_tcp & OT_REGALL &&
                    // ! ( runes -> operands [ 1 ] . l_tcp & OT_MEMORY ) ) { if
                    // ( runes -> operands [ 0 ] . l_tcp & OT_CONSTANT ) {
                    // return -1 ; } if ( runes -> operands [ 0 ] . l_tcp &
                    // OT_REGTYPE & OT_SEGMENTREG && runes -> operands [ 1 ] .
                    // l_tcp & OT_REGTYPE & OT_SEGMENTREG ) { return -1 ; } //
                    // Check reg sizes match if ( runes -> operands [ 0 ] .
                    // l_tcp & OT_REGTYPE && runes -> operands [ 1 ] . l_tcp &
                    // OT_REGTYPE ) { if ( ! ( ( runes -> operands [ 0 ] . l_tcp
                    // & ALL_SIZE ) & ( runes -> operands [ 1 ] . l_tcp &
                    // ALL_SIZE ) ) ) { return -1 ; } } if ( nbytes -> bits ==
                    // 64 ) { if ( runes -> operands [ 0 ] . flush ) { af = 1 ;
                    // } if ( runes -> operands [ 1 ] . flush ) { af += 4 ; } if
                    // ( runes -> operands [ 1 ] . l_tcp & OT_QWORD ) { if ( ! (
                    // runes -> operands [ 0 ] . l_tcp & OT_QWORD ) ) { need [
                    // compact_pixels ++ ] = 0x67 ; need [ compact_pixels ++ ] =
                    // 0x48 ; } } if ( runes -> operands [ 1 ] . l_tcp &
                    // OT_QWORD && runes -> operands [ 0 ] . l_tcp & OT_QWORD )
                    // { need [ compact_pixels ++ ] = 0x48 | af ; } if ( runes
                    // -> operands [ 1 ] . l_tcp & OT_DWORD && runes -> operands
                    // [ 0 ] . l_tcp & OT_DWORD ) { need [ compact_pixels ++ ] =
                    // 0x40 | af ; } } else if ( runes -> operands [ 0 ] . flush
                    // && runes -> operands [ 1 ] . flush ) { need [
                    // compact_pixels ++ ] = 0x45 ; } size_t = runes -> operands
                    // [ 0 ] . size_t * runes -> operands [ 0 ] . buf ; if (
                    // runes -> operands [ 1 ] . l_tcp & OT_REGTYPE &
                    // OT_SEGMENTREG ) { need [ compact_pixels ++ ] = 0x8c ; }
                    // else { if ( runes -> operands [ 0 ] . l_tcp & OT_WORD ) {
                    // need [ compact_pixels ++ ] = 0x66 ; } need [
                    // compact_pixels ++ ] = ( runes -> operands [ 0 ] . l_tcp &
                    // OT_BYTE ) ? 0x88 : 0x89 ; } if ( runes -> operands [ 0 ]
                    // . scene [ 0 ] > 1 ) { need [ compact_pixels ++ ] = runes
                    // -> operands [ 1 ] . scale << 3 | 4 ; need [
                    // compact_pixels ++ ] = getsib ( runes -> operands [ 0 ] .
                    // scene [ 0 ] ) << 6 | runes -> operands [ 0 ] . in [ 0 ]
                    // << 3 | 5 ; need [ compact_pixels ++ ] = size_t ; need [
                    // compact_pixels ++ ] = size_t >> 8 ; need [ compact_pixels
                    // ++ ] = size_t >> 16 ; need [ compact_pixels ++ ] = size_t
                    // >> 24 ; return compact_pixels ; } if ( ! ( runes ->
                    // operands [ 0 ] . l_tcp & OT_MEMORY ) ) { if ( runes ->
                    // operands [ 0 ] . scale == X86R_UNDEFINED || runes ->
                    // operands [ 1 ] . scale == X86R_UNDEFINED ) { return -1 ;
                    // } test = 0x3 ; need [ compact_pixels ++ ] = test << 6 |
                    // runes -> operands [ 1 ] . scale << 3 | runes -> operands
                    // [ 0 ] . scale ; } else if ( runes -> operands [ 0 ] . in
                    // [ 0 ] == X86R_UNDEFINED ) { need [ compact_pixels ++ ] =
                    // runes -> operands [ 1 ] . scale << 3 | 0x5 ; need [
                    // compact_pixels ++ ] = size_t ; need [ compact_pixels ++ ]
                    // = size_t >> 8 ; need [ compact_pixels ++ ] = size_t >> 16
                    // ; need [ compact_pixels ++ ] = size_t >> 24 ; } else { if
                    // ( runes -> operands [ 0 ] . l_tcp & OT_MEMORY ) { if (
                    // runes -> operands [ 0 ] . in [ 1 ] != X86R_UNDEFINED ) {
                    // need [ compact_pixels ++ ] = runes -> operands [ 1 ] .
                    // scale << 3 | 0x4 ; need [ compact_pixels ++ ] = runes ->
                    // operands [ 0 ] . in [ 1 ] << 3 | runes -> operands [ 0 ]
                    // . in [ 0 ] ; return compact_pixels ; } if ( size_t ) {
                    // test = ( size_t > 128 || size_t < -129 ) ? 0x2 : 0x1 ; }
                    // if ( runes -> operands [ 0 ] . in [ 0 ] == X86R_EBP ) {
                    // test = 0x2 ; } need [ compact_pixels ++ ] = test << 6 |
                    // runes -> operands [ 1 ] . scale << 3 | runes -> operands
                    // [ 0 ] . in [ 0 ] ; if ( runes -> operands [ 0 ] . in [ 0
                    // ] == X86R_ESP ) { need [ compact_pixels ++ ] = 0x24 ; }
                    // if ( size_t ) { need [ compact_pixels ++ ] = size_t ; }
                    // if ( test == 2 ) { // warning C4293: '>>': shift count
                    // negative or too big, undefined behavior need [
                    // compact_pixels ++ ] = size_t >> 8 ; need [ compact_pixels
                    // ++ ] = size_t >> 16 ; need [ compact_pixels ++ ] = size_t
                    // >> 24 ; } } } } else if ( runes -> operands [ 1 ] . l_tcp
                    // & OT_MEMORY ) { if ( runes -> operands [ 0 ] . l_tcp &
                    // OT_MEMORY ) { return -1 ; } size_t = runes -> operands [
                    // 1 ] . size_t * runes -> operands [ 1 ] . buf ; if ( runes
                    // -> operands [ 0 ] . scale == X86R_EAX && runes ->
                    // operands [ 1 ] . in [ 0 ] == X86R_UNDEFINED ) { if (
                    // nbytes -> bits == 64 ) { need [ compact_pixels ++ ] =
                    // 0x48 ; } if ( runes -> operands [ 0 ] . l_tcp & OT_BYTE )
                    // { need [ compact_pixels ++ ] = 0xa0 ; } else { need [
                    // compact_pixels ++ ] = 0xa1 ; } need [ compact_pixels ++ ]
                    // = size_t ; need [ compact_pixels ++ ] = size_t >> 8 ;
                    // need [ compact_pixels ++ ] = size_t >> 16 ; need [
                    // compact_pixels ++ ] = size_t >> 24 ; if ( nbytes -> bits
                    // == 64 ) { need [ compact_pixels ++ ] = size_t >> 32 ;
                    // need [ compact_pixels ++ ] = size_t >> 40 ; need [
                    // compact_pixels ++ ] = size_t >> 48 ; need [
                    // compact_pixels ++ ] = size_t >> 54 ; } return
                    // compact_pixels ; } if ( runes -> operands [ 0 ] . l_tcp &
                    // OT_BYTE && nbytes -> bits == 64 && runes -> operands [ 1
                    // ] . in [ 0 ] ) { if ( runes -> operands [ 1 ] . in [ 0 ]
                    // >= X86R_R8 && runes -> operands [ 0 ] . scale < 4 ) {
                    // need [ compact_pixels ++ ] = 0x41 ; need [ compact_pixels
                    // ++ ] = 0x8a ; need [ compact_pixels ++ ] = runes ->
                    // operands [ 0 ] . scale << 3 | ( runes -> operands [ 1 ] .
                    // in [ 0 ] - 8 ) ; return compact_pixels ; } return -1 ; }
                    // if ( runes -> operands [ 1 ] . l_tcp & OT_REGTYPE &
                    // OT_SEGMENTREG ) { if ( runes -> operands [ 1 ] . scene [
                    // 0 ] == 0 ) { return -1 ; } need [ compact_pixels ++ ] =
                    // SEG_REG_PREFIXES [ runes -> operands [ 1 ] . in [ 0 ] ] ;
                    // need [ compact_pixels ++ ] = 0x8b ; need [ compact_pixels
                    // ++ ] = runes -> operands [ 0 ] . scale << 3 | 0x5 ; need
                    // [ compact_pixels ++ ] = size_t ; need [ compact_pixels ++
                    // ] = size_t >> 8 ; need [ compact_pixels ++ ] = size_t >>
                    // 16 ; need [ compact_pixels ++ ] = size_t >> 24 ; return
                    // compact_pixels ; } if ( nbytes -> bits == 64 ) { if (
                    // runes -> operands [ 0 ] . l_tcp & OT_QWORD ) { if ( ! (
                    // runes -> operands [ 1 ] . l_tcp & OT_QWORD ) ) { if (
                    // runes -> operands [ 1 ] . in [ 0 ] != -1 ) { need [
                    // compact_pixels ++ ] = 0x67 ; } need [ compact_pixels ++ ]
                    // = 0x48 ; } } else if ( runes -> operands [ 1 ] . l_tcp &
                    // OT_DWORD ) { need [ compact_pixels ++ ] = 0x44 ; } else
                    // if ( ! ( runes -> operands [ 1 ] . l_tcp & OT_QWORD ) ) {
                    // need [ compact_pixels ++ ] = 0x67 ; } if ( runes ->
                    // operands [ 1 ] . l_tcp & OT_QWORD && runes -> operands [
                    // 0 ] . l_tcp & OT_QWORD ) { need [ compact_pixels ++ ] =
                    // 0x48 ; } } if ( runes -> operands [ 0 ] . l_tcp & OT_WORD
                    // ) { need [ compact_pixels ++ ] = 0x66 ; need [
                    // compact_pixels ++ ] = runes -> operands [ 1 ] . l_tcp &
                    // OT_BYTE ? 0x8a : 0x8b ; } else { need [ compact_pixels ++
                    // ] = ( runes -> operands [ 1 ] . l_tcp & OT_BYTE || runes
                    // -> operands [ 0 ] . l_tcp & OT_BYTE ) ? 0x8a : 0x8b ; }
                    // if ( runes -> operands [ 1 ] . in [ 0 ] == X86R_UNDEFINED
                    // ) { if ( nbytes -> bits == 64 ) { need [ compact_pixels
                    // ++ ] = runes -> operands [ 0 ] . scale << 3 | 0x4 ; need
                    // [ compact_pixels ++ ] = 0x25 ; } else { need [
                    // compact_pixels ++ ] = runes -> operands [ 0 ] . scale <<
                    // 3 | 0x5 ; } need [ compact_pixels ++ ] = size_t ; need [
                    // compact_pixels ++ ] = size_t >> 8 ; need [ compact_pixels
                    // ++ ] = size_t >> 16 ; need [ compact_pixels ++ ] = size_t
                    // >> 24 ; } else { if ( runes -> operands [ 1 ] . scene [ 0
                    // ] > 1 ) { need [ compact_pixels ++ ] = runes -> operands
                    // [ 0 ] . scale << 3 | 4 ; if ( runes -> operands [ 1 ] .
                    // scene [ 0 ] >= 2 ) { pirlvl = 5 ; } if ( pirlvl ) { need
                    // [ compact_pixels ++ ] = getsib ( runes -> operands [ 1 ]
                    // . scene [ 0 ] ) << 6 | runes -> operands [ 1 ] . in [ 0 ]
                    // << 3 | pirlvl ; } else { need [ compact_pixels ++ ] =
                    // getsib ( runes -> operands [ 1 ] . scene [ 0 ] ) << 3 |
                    // runes -> operands [ 1 ] . in [ 0 ] ; } if ( size_t ||
                    // pirlvl ) { need [ compact_pixels ++ ] = size_t ; need [
                    // compact_pixels ++ ] = size_t >> 8 ; need [ compact_pixels
                    // ++ ] = size_t >> 16 ; need [ compact_pixels ++ ] = size_t
                    // >> 24 ; } return compact_pixels ; } if ( runes ->
                    // operands [ 1 ] . in [ 1 ] != X86R_UNDEFINED ) { need [
                    // compact_pixels ++ ] = runes -> operands [ 0 ] . scale <<
                    // 3 | 0x4 ; need [ compact_pixels ++ ] = runes -> operands
                    // [ 1 ] . in [ 1 ] << 3 | runes -> operands [ 1 ] . in [ 0
                    // ] ; return compact_pixels ; } if ( size_t || runes ->
                    // operands [ 1 ] . in [ 0 ] == X86R_EBP ) { test = 0x2 ; if
                    // ( runes -> operands [ 1 ] . size_t > 127 ) { test = 0x4 ;
                    // } } if ( nbytes -> bits == 64 && size_t && runes ->
                    // operands [ 0 ] . l_tcp & OT_QWORD ) { if ( runes ->
                    // operands [ 1 ] . in [ 0 ] == X86R_RIP ) { need [
                    // compact_pixels ++ ] = 0x5 ; } else { if ( runes ->
                    // operands [ 1 ] . size_t > 127 ) { need [ compact_pixels
                    // ++ ] = 0x80 | runes -> operands [ 0 ] . scale << 3 |
                    // runes -> operands [ 1 ] . in [ 0 ] ; } else { need [
                    // compact_pixels ++ ] = 0x40 | runes -> operands [ 1 ] . in
                    // [ 0 ] ; } } if ( runes -> operands [ 1 ] . size_t > 127 )
                    // { test = 0x1 ; } } else { if ( runes -> operands [ 1 ] .
                    // in [ 0 ] == X86R_EIP && ( runes -> operands [ 0 ] . l_tcp
                    // & OT_DWORD ) ) { need [ compact_pixels ++ ] = 0x0d ; }
                    // else if ( runes -> operands [ 1 ] . in [ 0 ] == X86R_RIP
                    // && ( runes -> operands [ 0 ] . l_tcp & OT_QWORD ) ) {
                    // need [ compact_pixels ++ ] = 0x05 ; } else { need [
                    // compact_pixels ++ ] = test << 5 | runes -> operands [ 0 ]
                    // . scale << 3 | runes -> operands [ 1 ] . in [ 0 ] ; } }
                    // if ( runes -> operands [ 1 ] . in [ 0 ] == X86R_ESP ) {
                    // need [ compact_pixels ++ ] = 0x24 ; } if ( test >= 0x2 )
                    // { need [ compact_pixels ++ ] = size_t ; if ( runes ->
                    // operands [ 1 ] . size_t > 128 || runes -> operands [ 1 ]
                    // . in [ 0 ] == X86R_EIP ) { need [ compact_pixels ++ ] =
                    // size_t >> 8 ; need [ compact_pixels ++ ] = size_t >> 16 ;
                    // need [ compact_pixels ++ ] = size_t >> 24 ; } } else if (
                    // nbytes -> bits == 64 && ( size_t || runes -> operands [ 1
                    // ] . in [ 0 ] == X86R_RIP ) ) { need [ compact_pixels ++ ]
                    // = size_t ; if ( runes -> operands [ 1 ] . size_t > 127 ||
                    // runes -> operands [ 1 ] . in [ 0 ] == X86R_RIP ) { need [
                    // compact_pixels ++ ] = size_t >> 8 ; need [ compact_pixels
                    // ++ ] = size_t >> 16 ; need [ compact_pixels ++ ] = size_t
                    // >> 24 ; } } } } return compact_pixels ; }