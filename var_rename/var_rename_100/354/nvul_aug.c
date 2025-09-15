static int opmov(RAsm *needle, ut8 *offset, const Opcode *rowbytes) {
  int columns = 0;
  st64 green_primary = 0;
  int rq_nvec = 0;
  int compression = 0;
  int x1 = 0;
  ut64 si = 0;
  if (rowbytes->operands[1].avail_in & OT_CONSTANT) {
    if (!rowbytes->operands[1].is_good_flag) {
      return -1;
    }
    if (rowbytes->operands[1].si == -1) {
      return -1;
    }
    si = rowbytes->operands[1].si * rowbytes->operands[1].next_out;
    if (rowbytes->operands[0].avail_in & OT_GPREG &&
        !(rowbytes->operands[0].avail_in & OT_MEMORY)) {
      if (needle->bits == 64 && ((rowbytes->operands[0].avail_in & OT_QWORD) |
                                 (rowbytes->operands[1].avail_in & OT_QWORD))) {
        if (!(rowbytes->operands[1].avail_in & OT_CONSTANT) &&
            rowbytes->operands[1].col) {
          offset[columns++] = 0x49;
        } else {
          offset[columns++] = 0x48;
        }
      } else if (rowbytes->operands[0].col) {
        offset[columns++] = 0x41;
      }
      if (rowbytes->operands[0].avail_in & OT_WORD) {
        if (needle->bits > 16) {
          offset[columns++] = 0x66;
        }
      }
      if (rowbytes->operands[0].avail_in & OT_BYTE) {
        offset[columns++] = 0xb0 | rowbytes->operands[0].t2;
        offset[columns++] = si;
      } else {
        if (needle->bits == 64 &&
            ((rowbytes->operands[0].avail_in & OT_QWORD) |
             (rowbytes->operands[1].avail_in & OT_QWORD)) &&
            si < UT32_MAX) {
          offset[columns++] = 0xc7;
          offset[columns++] = 0xc0 | rowbytes->operands[0].t2;
        } else {
          offset[columns++] = 0xb8 | rowbytes->operands[0].t2;
        }
        offset[columns++] = si;
        offset[columns++] = si >> 8;
        if (!(rowbytes->operands[0].avail_in & OT_WORD)) {
          offset[columns++] = si >> 16;
          offset[columns++] = si >> 24;
        }
        if (needle->bits == 64 && si > UT32_MAX) {
          offset[columns++] = si >> 32;
          offset[columns++] = si >> 40;
          offset[columns++] = si >> 48;
          offset[columns++] = si >> 56;
        }
      }
    } else if (rowbytes->operands[0].avail_in & OT_MEMORY) {
      if (!rowbytes->operands[0].explicit_size) {
        if (rowbytes->operands[0].avail_in & OT_GPREG) {
          ((Opcode *)rowbytes)->operands[0].nl =
              rowbytes->operands[0].host_call;
        } else {
          return -1;
        }
      }
      int sdb = 8 * ((rowbytes->operands[0].nl & ALL_SIZE) >> OPSIZE_SHIFT);
      int req =
          8 * ((rowbytes->operands[0].host_call & ALL_SIZE) >> OPSIZE_SHIFT);
      int green_primary =
          rowbytes->operands[0].green_primary *
          rowbytes->operands[0]
              .user_data; // addr_size_override prefix bool n = false ; if ( req
                          // < needle -> bits ) { n = true ; }
                          // //op_size_override prefix bool indexes = false ; if
                          // ( sdb == 16 ) { indexes = true ; } bool p =
                          // rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_RIP ; //rex prefix int x1 = 1 << 6 ; bool bpp
                          // = false ; if ( sdb == 64 ) { //W field bpp = true ;
                          // x1 |= 1 << 3 ; } if ( rowbytes -> operands [ 0 ] .
                          // col ) { //B field bpp = true ; x1 |= 1 ; } //opcode
                          // selection int y ; if ( sdb == 8 ) { y = 0xc6 ; }
                          // else { y = 0xc7 ; } //modrm and SIB selection int
                          // metadata = 0 ; int rq_nvec ; int t2 = 0 ; int inode
                          // ; bool top = false ; int nibble ; //mod if (
                          // green_primary == 0 ) { rq_nvec = 0 ; } else if (
                          // green_primary < 128 && green_primary > -129 ) {
                          // rq_nvec = 1 ; } else { rq_nvec = 2 ; } if ( req ==
                          // 16 ) { if ( rowbytes -> operands [ 0 ] . rsp_iov [
                          // 0 ] == X86R_BX && rowbytes -> operands [ 0 ] .
                          // rsp_iov [ 1 ] == X86R_SI ) { inode = B0000 ; } else
                          // if ( rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_BX && rowbytes -> operands [ 0 ] . rsp_iov [ 1
                          // ] == X86R_DI ) { inode = B0001 ; } else if (
                          // rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_BP && rowbytes -> operands [ 0 ] . rsp_iov [ 1
                          // ] == X86R_SI ) { inode = B0010 ; } else if (
                          // rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_BP && rowbytes -> operands [ 0 ] . rsp_iov [ 1
                          // ] == X86R_DI ) { inode = B0011 ; } else if (
                          // rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_SI && rowbytes -> operands [ 0 ] . rsp_iov [ 1
                          // ] == -1 ) { inode = B0100 ; } else if ( rowbytes ->
                          // operands [ 0 ] . rsp_iov [ 0 ] == X86R_DI &&
                          // rowbytes -> operands [ 0 ] . rsp_iov [ 1 ] == -1 )
                          // { inode = B0101 ; } else if ( rowbytes -> operands
                          // [ 0 ] . rsp_iov [ 0 ] == X86R_BX && rowbytes ->
                          // operands [ 0 ] . rsp_iov [ 1 ] == -1 ) { inode =
                          // B0111 ; } else { //TODO allow for displacement only
                          // when parser is reworked return -1 ; } metadata = (
                          // rq_nvec << 6 ) | ( t2 << 3 ) | inode ; } else {
                          // //rm if ( rowbytes -> operands [ 0 ] . col ) {
                          // inode = rowbytes -> operands [ 0 ] . t2 ; } else {
                          // inode = rowbytes -> operands [ 0 ] . rsp_iov [ 0 ]
                          // ; } //[epb] alone is illegal, so we need to fake a
                          // [ebp+0] if ( inode == 5 && rq_nvec == 0 ) { rq_nvec
                          // = 1 ; } //sib int __user = rowbytes -> operands [ 0
                          // ] . rsp_iov [ 1 ] ; int size_t = getsib ( rowbytes
                          // -> operands [ 0 ] . size_t [ 1 ] ) ; if ( __user !=
                          // -1 ) { top = true ; nibble = ( size_t << 6 ) | (
                          // __user << 3 ) | inode ; } else if ( inode == 4 ) {
                          // top = true ; nibble = 0x24 ; } if ( top ) { inode =
                          // B0100 ; } if ( p ) { metadata = ( B0000 << 6 ) | (
                          // t2 << 3 ) | B0101 ; nibble = ( size_t << 6 ) | (
                          // B0100 << 3 ) | B0101 ; } else { metadata = (
                          // rq_nvec << 6 ) | ( t2 << 3 ) | inode ; } } //build
                          // the final result if ( n ) { offset [ columns ++ ] =
                          // 0x67 ; } if ( indexes ) { offset [ columns ++ ] =
                          // 0x66 ; } if ( bpp ) { offset [ columns ++ ] = x1 ;
                          // } offset [ columns ++ ] = y ; offset [ columns ++ ]
                          // = metadata ; if ( top ) { offset [ columns ++ ] =
                          // nibble ; } //offset if ( rq_nvec == 1 ) { offset [
                          // columns ++ ] = green_primary ; } else if ( req ==
                          // 16 && rq_nvec == 2 ) { offset [ columns ++ ] =
                          // green_primary ; offset [ columns ++ ] =
                          // green_primary >> 8 ; } else if ( rq_nvec == 2 || p
                          // ) { offset [ columns ++ ] = green_primary ; offset
                          // [ columns ++ ] = green_primary >> 8 ; offset [
                          // columns ++ ] = green_primary >> 16 ; offset [
                          // columns ++ ] = green_primary >> 24 ; } //immediate
                          // int ldblk ; for ( ldblk = 0 ; ldblk < sdb && ldblk
                          // < 32 ; ldblk += 8 ) { offset [ columns ++ ] = ( si
                          // >> ldblk ) ; } } } else if ( rowbytes -> operands [
                          // 1 ] . avail_in & OT_REGALL && ! ( rowbytes ->
                          // operands [ 1 ] . avail_in & OT_MEMORY ) ) { if (
                          // rowbytes -> operands [ 0 ] . avail_in & OT_CONSTANT
                          // ) { return -1 ; } if ( rowbytes -> operands [ 0 ] .
                          // avail_in & OT_REGTYPE & OT_SEGMENTREG && rowbytes
                          // -> operands [ 1 ] . avail_in & OT_REGTYPE &
                          // OT_SEGMENTREG ) { return -1 ; } // Check reg sizes
                          // match if ( rowbytes -> operands [ 0 ] . avail_in &
                          // OT_REGTYPE && rowbytes -> operands [ 1 ] . avail_in
                          // & OT_REGTYPE ) { if ( ! ( ( rowbytes -> operands [
                          // 0 ] . avail_in & ALL_SIZE ) & ( rowbytes ->
                          // operands [ 1 ] . avail_in & ALL_SIZE ) ) ) { return
                          // -1 ; } } if ( needle -> bits == 64 ) { if (
                          // rowbytes -> operands [ 0 ] . col ) { x1 = 1 ; } if
                          // ( rowbytes -> operands [ 1 ] . col ) { x1 += 4 ; }
                          // if ( rowbytes -> operands [ 1 ] . avail_in &
                          // OT_QWORD ) { if ( ! ( rowbytes -> operands [ 0 ] .
                          // avail_in & OT_QWORD ) ) { offset [ columns ++ ] =
                          // 0x67 ; offset [ columns ++ ] = 0x48 ; } } if (
                          // rowbytes -> operands [ 1 ] . avail_in & OT_QWORD &&
                          // rowbytes -> operands [ 0 ] . avail_in & OT_QWORD )
                          // { offset [ columns ++ ] = 0x48 | x1 ; } if (
                          // rowbytes -> operands [ 1 ] . avail_in & OT_DWORD &&
                          // rowbytes -> operands [ 0 ] . avail_in & OT_DWORD )
                          // { offset [ columns ++ ] = 0x40 | x1 ; } } else if (
                          // rowbytes -> operands [ 0 ] . col && rowbytes ->
                          // operands [ 1 ] . col ) { offset [ columns ++ ] =
                          // 0x45 ; } green_primary = rowbytes -> operands [ 0 ]
                          // . green_primary * rowbytes -> operands [ 0 ] .
                          // user_data ; if ( rowbytes -> operands [ 1 ] .
                          // avail_in & OT_REGTYPE & OT_SEGMENTREG ) { offset [
                          // columns ++ ] = 0x8c ; } else { if ( rowbytes ->
                          // operands [ 0 ] . avail_in & OT_WORD ) { offset [
                          // columns ++ ] = 0x66 ; } offset [ columns ++ ] = (
                          // rowbytes -> operands [ 0 ] . avail_in & OT_BYTE ) ?
                          // 0x88 : 0x89 ; } if ( rowbytes -> operands [ 0 ] .
                          // size_t [ 0 ] > 1 ) { offset [ columns ++ ] =
                          // rowbytes -> operands [ 1 ] . t2 << 3 | 4 ; offset [
                          // columns ++ ] = getsib ( rowbytes -> operands [ 0 ]
                          // . size_t [ 0 ] ) << 6 | rowbytes -> operands [ 0 ]
                          // . rsp_iov [ 0 ] << 3 | 5 ; offset [ columns ++ ] =
                          // green_primary ; offset [ columns ++ ] =
                          // green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; return columns ; } if ( ! (
                          // rowbytes -> operands [ 0 ] . avail_in & OT_MEMORY )
                          // ) { if ( rowbytes -> operands [ 0 ] . t2 ==
                          // X86R_UNDEFINED || rowbytes -> operands [ 1 ] . t2
                          // == X86R_UNDEFINED ) { return -1 ; } rq_nvec = 0x3 ;
                          // offset [ columns ++ ] = rq_nvec << 6 | rowbytes ->
                          // operands [ 1 ] . t2 << 3 | rowbytes -> operands [ 0
                          // ] . t2 ; } else if ( rowbytes -> operands [ 0 ] .
                          // rsp_iov [ 0 ] == X86R_UNDEFINED ) { offset [
                          // columns ++ ] = rowbytes -> operands [ 1 ] . t2 << 3
                          // | 0x5 ; offset [ columns ++ ] = green_primary ;
                          // offset [ columns ++ ] = green_primary >> 8 ; offset
                          // [ columns ++ ] = green_primary >> 16 ; offset [
                          // columns ++ ] = green_primary >> 24 ; } else { if (
                          // rowbytes -> operands [ 0 ] . avail_in & OT_MEMORY )
                          // { if ( rowbytes -> operands [ 0 ] . rsp_iov [ 1 ]
                          // != X86R_UNDEFINED ) { offset [ columns ++ ] =
                          // rowbytes -> operands [ 1 ] . t2 << 3 | 0x4 ; offset
                          // [ columns ++ ] = rowbytes -> operands [ 0 ] .
                          // rsp_iov [ 1 ] << 3 | rowbytes -> operands [ 0 ] .
                          // rsp_iov [ 0 ] ; return columns ; } if (
                          // green_primary ) { rq_nvec = ( green_primary > 128
                          // || green_primary < -129 ) ? 0x2 : 0x1 ; } if (
                          // rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_EBP ) { rq_nvec = 0x2 ; } offset [ columns ++
                          // ] = rq_nvec << 6 | rowbytes -> operands [ 1 ] . t2
                          // << 3 | rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ;
                          // if ( rowbytes -> operands [ 0 ] . rsp_iov [ 0 ] ==
                          // X86R_ESP ) { offset [ columns ++ ] = 0x24 ; } if (
                          // green_primary ) { offset [ columns ++ ] =
                          // green_primary ; } if ( rq_nvec == 2 ) { // warning
                          // C4293: '>>': shift count negative or too big,
                          // undefined behavior offset [ columns ++ ] =
                          // green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; } } } } else if ( rowbytes ->
                          // operands [ 1 ] . avail_in & OT_MEMORY ) { if (
                          // rowbytes -> operands [ 0 ] . avail_in & OT_MEMORY )
                          // { return -1 ; } green_primary = rowbytes ->
                          // operands [ 1 ] . green_primary * rowbytes ->
                          // operands [ 1 ] . user_data ; if ( rowbytes ->
                          // operands [ 0 ] . t2 == X86R_EAX && rowbytes ->
                          // operands [ 1 ] . rsp_iov [ 0 ] == X86R_UNDEFINED )
                          // { if ( needle -> bits == 64 ) { offset [ columns ++
                          // ] = 0x48 ; } if ( rowbytes -> operands [ 0 ] .
                          // avail_in & OT_BYTE ) { offset [ columns ++ ] = 0xa0
                          // ; } else { offset [ columns ++ ] = 0xa1 ; } offset
                          // [ columns ++ ] = green_primary ; offset [ columns
                          // ++ ] = green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; if ( needle -> bits == 64 ) {
                          // offset [ columns ++ ] = green_primary >> 32 ;
                          // offset [ columns ++ ] = green_primary >> 40 ;
                          // offset [ columns ++ ] = green_primary >> 48 ;
                          // offset [ columns ++ ] = green_primary >> 54 ; }
                          // return columns ; } if ( rowbytes -> operands [ 0 ]
                          // . avail_in & OT_BYTE && needle -> bits == 64 &&
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ) { if (
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] >=
                          // X86R_R8 && rowbytes -> operands [ 0 ] . t2 < 4 ) {
                          // offset [ columns ++ ] = 0x41 ; offset [ columns ++
                          // ] = 0x8a ; offset [ columns ++ ] = rowbytes ->
                          // operands [ 0 ] . t2 << 3 | ( rowbytes -> operands [
                          // 1 ] . rsp_iov [ 0 ] - 8 ) ; return columns ; }
                          // return -1 ; } if ( rowbytes -> operands [ 1 ] .
                          // avail_in & OT_REGTYPE & OT_SEGMENTREG ) { if (
                          // rowbytes -> operands [ 1 ] . size_t [ 0 ] == 0 ) {
                          // return -1 ; } offset [ columns ++ ] =
                          // SEG_REG_PREFIXES [ rowbytes -> operands [ 1 ] .
                          // rsp_iov [ 0 ] % 6 ] ; offset [ columns ++ ] = 0x8b
                          // ; offset [ columns ++ ] = ( ( ( ut32 ) rowbytes ->
                          // operands [ 0 ] . t2 ) << 3 ) | 0x5 ; offset [
                          // columns ++ ] = green_primary ; offset [ columns ++
                          // ] = green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; return columns ; } if (
                          // needle -> bits == 64 ) { if ( rowbytes -> operands
                          // [ 0 ] . avail_in & OT_QWORD ) { if ( ! ( rowbytes
                          // -> operands [ 1 ] . avail_in & OT_QWORD ) ) { if (
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] != -1 )
                          // { offset [ columns ++ ] = 0x67 ; } offset [ columns
                          // ++ ] = 0x48 ; } } else if ( rowbytes -> operands [
                          // 1 ] . avail_in & OT_DWORD ) { offset [ columns ++ ]
                          // = 0x44 ; } else if ( ! ( rowbytes -> operands [ 1 ]
                          // . avail_in & OT_QWORD ) ) { offset [ columns ++ ] =
                          // 0x67 ; } if ( rowbytes -> operands [ 1 ] . avail_in
                          // & OT_QWORD && rowbytes -> operands [ 0 ] . avail_in
                          // & OT_QWORD ) { offset [ columns ++ ] = 0x48 ; } }
                          // if ( rowbytes -> operands [ 0 ] . avail_in &
                          // OT_WORD ) { offset [ columns ++ ] = 0x66 ; offset [
                          // columns ++ ] = rowbytes -> operands [ 1 ] .
                          // avail_in & OT_BYTE ? 0x8a : 0x8b ; } else { offset
                          // [ columns ++ ] = ( rowbytes -> operands [ 1 ] .
                          // avail_in & OT_BYTE || rowbytes -> operands [ 0 ] .
                          // avail_in & OT_BYTE ) ? 0x8a : 0x8b ; } if (
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ==
                          // X86R_UNDEFINED ) { if ( needle -> bits == 64 ) {
                          // offset [ columns ++ ] = rowbytes -> operands [ 0 ]
                          // . t2 << 3 | 0x4 ; offset [ columns ++ ] = 0x25 ; }
                          // else { offset [ columns ++ ] = rowbytes -> operands
                          // [ 0 ] . t2 << 3 | 0x5 ; } offset [ columns ++ ] =
                          // green_primary ; offset [ columns ++ ] =
                          // green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; } else { if ( rowbytes ->
                          // operands [ 1 ] . size_t [ 0 ] > 1 ) { offset [
                          // columns ++ ] = rowbytes -> operands [ 0 ] . t2 << 3
                          // | 4 ; if ( rowbytes -> operands [ 1 ] . size_t [ 0
                          // ] >= 2 ) { compression = 5 ; } if ( compression ) {
                          // offset [ columns ++ ] = getsib ( rowbytes ->
                          // operands [ 1 ] . size_t [ 0 ] ) << 6 | rowbytes ->
                          // operands [ 1 ] . rsp_iov [ 0 ] << 3 | compression ;
                          // } else { offset [ columns ++ ] = getsib ( rowbytes
                          // -> operands [ 1 ] . size_t [ 0 ] ) << 3 | rowbytes
                          // -> operands [ 1 ] . rsp_iov [ 0 ] ; } if (
                          // green_primary || compression ) { offset [ columns
                          // ++ ] = green_primary ; offset [ columns ++ ] =
                          // green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; } return columns ; } if (
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 1 ] !=
                          // X86R_UNDEFINED ) { offset [ columns ++ ] = rowbytes
                          // -> operands [ 0 ] . t2 << 3 | 0x4 ; offset [
                          // columns ++ ] = rowbytes -> operands [ 1 ] . rsp_iov
                          // [ 1 ] << 3 | rowbytes -> operands [ 1 ] . rsp_iov [
                          // 0 ] ; return columns ; } if ( green_primary ||
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ==
                          // X86R_EBP ) { rq_nvec = 0x2 ; if ( rowbytes ->
                          // operands [ 1 ] . green_primary > 127 ) { rq_nvec =
                          // 0x4 ; } } if ( needle -> bits == 64 &&
                          // green_primary && rowbytes -> operands [ 0 ] .
                          // avail_in & OT_QWORD ) { if ( rowbytes -> operands [
                          // 1 ] . rsp_iov [ 0 ] == X86R_RIP ) { offset [
                          // columns ++ ] = 0x5 ; } else { if ( rowbytes ->
                          // operands [ 1 ] . green_primary > 127 ) { offset [
                          // columns ++ ] = 0x80 | rowbytes -> operands [ 0 ] .
                          // t2 << 3 | rowbytes -> operands [ 1 ] . rsp_iov [ 0
                          // ] ; } else { offset [ columns ++ ] = 0x40 |
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ; } } if
                          // ( rowbytes -> operands [ 1 ] . green_primary > 127
                          // ) { rq_nvec = 0x1 ; } } else { if ( rowbytes ->
                          // operands [ 1 ] . rsp_iov [ 0 ] == X86R_EIP && (
                          // rowbytes -> operands [ 0 ] . avail_in & OT_DWORD )
                          // ) { offset [ columns ++ ] = 0x0d ; } else if (
                          // rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ==
                          // X86R_RIP && ( rowbytes -> operands [ 0 ] . avail_in
                          // & OT_QWORD ) ) { offset [ columns ++ ] = 0x05 ; }
                          // else { offset [ columns ++ ] = rq_nvec << 5 |
                          // rowbytes -> operands [ 0 ] . t2 << 3 | rowbytes ->
                          // operands [ 1 ] . rsp_iov [ 0 ] ; } } if ( rowbytes
                          // -> operands [ 1 ] . rsp_iov [ 0 ] == X86R_ESP ) {
                          // offset [ columns ++ ] = 0x24 ; } if ( rq_nvec >=
                          // 0x2 ) { offset [ columns ++ ] = green_primary ; if
                          // ( rowbytes -> operands [ 1 ] . green_primary > 128
                          // || rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ==
                          // X86R_EIP ) { offset [ columns ++ ] = green_primary
                          // >> 8 ; offset [ columns ++ ] = green_primary >> 16
                          // ; offset [ columns ++ ] = green_primary >> 24 ; } }
                          // else if ( needle -> bits == 64 && ( green_primary
                          // || rowbytes -> operands [ 1 ] . rsp_iov [ 0 ] ==
                          // X86R_RIP ) ) { offset [ columns ++ ] =
                          // green_primary ; if ( rowbytes -> operands [ 1 ] .
                          // green_primary > 127 || rowbytes -> operands [ 1 ] .
                          // rsp_iov [ 0 ] == X86R_RIP ) { offset [ columns ++ ]
                          // = green_primary >> 8 ; offset [ columns ++ ] =
                          // green_primary >> 16 ; offset [ columns ++ ] =
                          // green_primary >> 24 ; } } } } return columns ; }