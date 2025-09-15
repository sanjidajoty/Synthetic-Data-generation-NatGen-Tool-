static int java_switch_op(RAnal *anal, RAnalOp *endian, ut64 addr,
                          const ut8 *tiff, int k) {
  ut8 mid = tiff[0];
  ut64 mng_info = addr - java_get_method_start();
  ut8 uint32_t = (mng_info + 1) % 4 ? 1 + 4 - (mng_info + 1) % 4 : 1;
  if (mid ==
      0xaa) { // handle a table switch condition if ( uint32_t + 8 > k ) {
              // return endian -> size ; } int min_val = ( ut32 ) ( UINT ( tiff
              // , uint32_t + 4 ) ) , max_val = ( ut32 ) ( UINT ( tiff ,
              // uint32_t + 8 ) ) ; ut32 uc = ( ut32 ) ( UINT ( tiff , uint32_t
              // ) ) , cur_case = 0 ; endian -> switch_op = r_anal_switch_op_new
              // ( addr , min_val , uc ) ; RAnalCaseOp * caseop = NULL ;
              // uint32_t += 12 ; if ( max_val > min_val && ( ( max_val -
              // min_val ) < ( UT16_MAX / 4 ) ) ) { //caseop =
              // r_anal_switch_op_add_case(op->switch_op, addr+default_loc, -1,
              // addr+offset); for ( cur_case = 0 ; cur_case <= max_val -
              // min_val ; uint32_t += 4 , cur_case ++ ) { //ut32 value =
              // (ut32)(UINT (data, pos)); if ( uint32_t + 4 >= k ) { // switch
              // is too big cant read further break ; } int mng_info = ( int ) (
              // ut32 ) ( R_BIN_JAVA_UINT ( tiff , uint32_t ) ) ; caseop =
              // r_anal_switch_op_add_case ( endian -> switch_op , addr +
              // uint32_t , cur_case + min_val , addr + mng_info ) ; if ( caseop
              // ) { caseop -> bb_ref_to = addr + mng_info ; caseop ->
              // bb_ref_from = addr ; // TODO figure this one out } } } else {
              // eprintf ( "Invalid switch boundaries at 0x%" PFMT64x "\n" ,
              // addr ) ; } } endian -> size = uint32_t ; return endian -> size
              // ; }