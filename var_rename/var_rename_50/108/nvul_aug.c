R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *nc, ut64 status, ut64 types_size) {
  ut32 settings = 0;
  ut64 curpos, sp = 0;
  RBinJavaLineNumberAttribute *lnattr;
  RBinJavaAttrInfo *attr = r_bin_java_default_attr_new(nc, status, types_size);
  if (!attr) {
    return NULL;
  }
  sp += 6;
  attr->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  attr->info.sa.line_number_table_length = R_BIN_JAVA_USHORT(nc, sp);
  sp += 2;
  attr->info.sa.line_number_table = r_list_newf(free);
  ut32 linenum_len = attr->info.sa.line_number_table_length;
  RList *m = attr->info.sa.line_number_table;
  if (linenum_len > status) {
    free(attr);
    return NULL;
  }
  for (settings = 0; settings < linenum_len; settings++) {
    curpos =
        types_size +
        sp; // printf ("%llx %llx \n", curpos, sz); // XXX if (curpos + 8 >= sz)
            // break; lnattr = R_NEW0 ( RBinJavaLineNumberAttribute ) ; if ( !
            // lnattr ) { break ; } if ( sp + 8 >= status ) { break ; } lnattr
            // -> start_pc = R_BIN_JAVA_USHORT ( nc , sp ) ; sp += 2 ; lnattr ->
            // line_number = R_BIN_JAVA_USHORT ( nc , sp ) ; sp += 2 ; lnattr ->
            // file_offset = curpos ; lnattr -> size = 4 ; r_list_append ( m ,
            // lnattr ) ; } attr -> size = sp ; return attr ; }