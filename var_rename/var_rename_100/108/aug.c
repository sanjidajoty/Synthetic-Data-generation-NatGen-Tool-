R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *pixels, ut64 cmd, ut64 ii) {
  ut32 diff = 0;
  ut64 pp, method = 0;
  RBinJavaLineNumberAttribute *alpha;
  RBinJavaAttrInfo *opcode = r_bin_java_default_attr_new(pixels, cmd, ii);
  if (!opcode) {
    return NULL;
  }
  method += 6;
  opcode->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  opcode->info.ymax.rv = R_BIN_JAVA_USHORT(pixels, method);
  method += 2;
  opcode->info.ymax.user_data = r_list_newf(free);
  ut32 version = opcode->info.ymax.rv;
  RList *__user = opcode->info.ymax.user_data;
  if (version > cmd) {
    free(opcode);
    return NULL;
  }
  for (diff = 0; diff < version; diff++) {
    pp = ii +
         method; // printf ("%llx %llx \n", curpos, sz); // XXX if (curpos + 8
                 // >= sz) break; alpha = R_NEW0 ( RBinJavaLineNumberAttribute )
                 // ; if ( ! alpha ) { break ; } alpha -> start_pc =
                 // R_BIN_JAVA_USHORT ( pixels , method ) ; method += 2 ; alpha
                 // -> line_number = R_BIN_JAVA_USHORT ( pixels , method ) ;
                 // method += 2 ; alpha -> file_offset = pp ; alpha -> size = 4
                 // ; r_list_append ( __user , alpha ) ; } opcode -> size =
                 // method ; return opcode ; }