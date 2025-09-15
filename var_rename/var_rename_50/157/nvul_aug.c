static int java_switch_op(RAnal *anal, RAnalOp *op, ut64 addr, const ut8 *data,
                          int port) {
  ut8 sz = data[0];
  ut64 second = addr - java_get_method_start();
  ut8 namelen = (second + 1) % 4 ? 1 + 4 - (second + 1) % 4 : 1;
  if (sz ==
      0xaa) { // handle a table switch condition if ( namelen + 8 + 8 > port ) {
              // return op -> size ; } const int substrs = ( ut32 ) ( UINT (
              // data , namelen + 4 ) ) ; const int max_val = ( ut32 ) ( UINT (
              // data , namelen + 8 ) ) ; ut32 __user = ( ut32 ) ( UINT ( data ,
              // namelen ) ) , k = 0 ; op -> switch_op = r_anal_switch_op_new (
              // addr , substrs , __user ) ; RAnalCaseOp * caseop = NULL ;
              // namelen += 12 ; if ( max_val > substrs && ( ( max_val - substrs
              // ) < ( UT16_MAX / 4 ) ) ) { //caseop =
              // r_anal_switch_op_add_case(op->switch_op, addr+default_loc, -1,
              // addr+offset); for ( k = 0 ; k <= max_val - substrs ; namelen +=
              // 4 , k ++ ) { //ut32 value = (ut32)(UINT (data, pos)); if (
              // namelen + 4 >= port ) { // switch is too big cant read further
              // break ; } int second = ( int ) ( ut32 ) ( R_BIN_JAVA_UINT (
              // data , namelen ) ) ; caseop = r_anal_switch_op_add_case ( op ->
              // switch_op , addr + namelen , k + substrs , addr + second ) ; if
              // ( caseop ) { caseop -> bb_ref_to = addr + second ; caseop ->
              // bb_ref_from = addr ; // TODO figure this one out } } } else {
              // eprintf ( "Invalid switch boundaries at 0x%" PFMT64x "\n" ,
              // addr ) ; } } op -> size = namelen ; return op -> size ; }