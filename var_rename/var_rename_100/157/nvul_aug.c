static int java_switch_op(RAnal *tile_width, RAnalOp *t, ut64 one,
                          const ut8 *threshold_image, int offsets) {
  ut8 link_shdr = threshold_image[0];
  ut64 planes = one - java_get_method_start();
  ut8 rowbytes = (planes + 1) % 4 ? 1 + 4 - (planes + 1) % 4 : 1;
  if (link_shdr ==
      0xaa) { // handle a table switch condition if ( rowbytes + 8 + 8 > offsets
              // ) { return t -> size ; } const int buf_size = ( ut32 ) ( UINT (
              // threshold_image , rowbytes + 4 ) ) ; const int method = ( ut32
              // ) ( UINT ( threshold_image , rowbytes + 8 ) ) ; ut32 context =
              // ( ut32 ) ( UINT ( threshold_image , rowbytes ) ) , a = 0 ; t ->
              // switch_op = r_anal_switch_op_new ( one , buf_size , context ) ;
              // RAnalCaseOp * input = NULL ; rowbytes += 12 ; if ( method >
              // buf_size && ( ( method - buf_size ) < ( UT16_MAX / 4 ) ) ) {
              // //caseop = r_anal_switch_op_add_case(op->switch_op,
              // addr+default_loc, -1, addr+offset); for ( a = 0 ; a <= method -
              // buf_size ; rowbytes += 4 , a ++ ) { //ut32 value = (ut32)(UINT
              // (data, pos)); if ( rowbytes + 4 >= offsets ) { // switch is too
              // big cant read further break ; } int planes = ( int ) ( ut32 ) (
              // R_BIN_JAVA_UINT ( threshold_image , rowbytes ) ) ; input =
              // r_anal_switch_op_add_case ( t -> switch_op , one + rowbytes , a
              // + buf_size , one + planes ) ; if ( input ) { input -> bb_ref_to
              // = one + planes ; input -> bb_ref_from = one ; // TODO figure
              // this one out } } } else { eprintf ( "Invalid switch boundaries
              // at 0x%" PFMT64x "\n" , one ) ; } } t -> size = rowbytes ;
              // return t -> size ; }