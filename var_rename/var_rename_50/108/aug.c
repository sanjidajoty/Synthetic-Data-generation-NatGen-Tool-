R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *port, ut64 sz, ut64 str) {
  ut32 info = 0;
  ut64 curpos, tlen = 0;
  RBinJavaLineNumberAttribute *ptr;
  RBinJavaAttrInfo *attr = r_bin_java_default_attr_new(port, sz, str);
  if (!attr) {
    return NULL;
  }
  tlen += 6;
  attr->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  attr->info.si.line_number_table_length = R_BIN_JAVA_USHORT(port, tlen);
  tlen += 2;
  attr->info.si.rpx = r_list_newf(free);
  ut32 linenum_len = attr->info.si.line_number_table_length;
  RList *linenum_list = attr->info.si.rpx;
  if (linenum_len > sz) {
    free(attr);
    return NULL;
  }
  for (info = 0; info < linenum_len; info++) {
    curpos =
        str +
        tlen; // printf ("%llx %llx \n", curpos, sz); // XXX if (curpos + 8 >=
              // sz) break; ptr = R_NEW0 ( RBinJavaLineNumberAttribute ) ; if (
              // ! ptr ) { break ; } ptr -> start_pc = R_BIN_JAVA_USHORT ( port
              // , tlen ) ; tlen += 2 ; ptr -> line_number = R_BIN_JAVA_USHORT (
              // port , tlen ) ; tlen += 2 ; ptr -> file_offset = curpos ; ptr
              // -> size = 4 ; r_list_append ( linenum_list , ptr ) ; } attr ->
              // size = tlen ; return attr ; }