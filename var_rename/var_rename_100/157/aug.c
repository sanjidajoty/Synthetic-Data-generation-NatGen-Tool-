static int java_switch_op(RAnal *next_in, RAnalOp *notification, ut64 flags,
                          const ut8 *inode, int quantum) {
  ut8 quantum_info = inode[0];
  ut64 sg = flags - java_get_method_start();
  ut8 stack = (sg + 1) % 4 ? 1 + 4 - (sg + 1) % 4 : 1;
  if (quantum_info ==
      0xaa) { // handle a table switch condition if ( stack + 8 > quantum ) {
              // return notification -> size ; } int rpy = ( ut32 ) ( UINT (
              // inode , stack + 4 ) ) , handle = ( ut32 ) ( UINT ( inode ,
              // stack + 8 ) ) ; ut32 cnt = ( ut32 ) ( UINT ( inode , stack ) )
              // , repeat = 0 ; notification -> switch_op = r_anal_switch_op_new
              // ( flags , rpy , cnt ) ; RAnalCaseOp * off = NULL ; stack += 12
              // ; if ( handle > rpy && ( ( handle - rpy ) < ( UT16_MAX / 4 ) )
              // ) { //caseop = r_anal_switch_op_add_case(op->switch_op,
              // addr+default_loc, -1, addr+offset); for ( repeat = 0 ; repeat
              // <= handle - rpy ; stack += 4 , repeat ++ ) { //ut32 value =
              // (ut32)(UINT (data, pos)); if ( stack + 4 >= quantum ) { //
              // switch is too big cant read further break ; } int sg = ( int )
              // ( ut32 ) ( R_BIN_JAVA_UINT ( inode , stack ) ) ; off =
              // r_anal_switch_op_add_case ( notification -> switch_op , flags +
              // stack , repeat + rpy , flags + sg ) ; if ( off ) { off ->
              // bb_ref_to = flags + sg ; off -> bb_ref_from = flags ; // TODO
              // figure this one out } } } else { eprintf ( "Invalid switch
              // boundaries at 0x%" PFMT64x "\n" , flags ) ; } } notification ->
              // size = stack ; return notification -> size ; }