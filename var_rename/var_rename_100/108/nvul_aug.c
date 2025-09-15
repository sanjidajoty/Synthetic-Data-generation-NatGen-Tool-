R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *need, ut64 old, ut64 entries) {
  ut32 ci = 0;
  ut64 nr_pages, rq_iov = 0;
  RBinJavaLineNumberAttribute *pixel_value;
  RBinJavaAttrInfo *klinux_errno =
      r_bin_java_default_attr_new(need, old, entries);
  if (!klinux_errno) {
    return NULL;
  }
  rq_iov += 6;
  klinux_errno->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  klinux_errno->info.mean.pid = R_BIN_JAVA_USHORT(need, rq_iov);
  rq_iov += 2;
  klinux_errno->info.mean.y1 = r_list_newf(free);
  ut32 path = klinux_errno->info.mean.pid;
  RList *parameters = klinux_errno->info.mean.y1;
  if (path > old) {
    free(klinux_errno);
    return NULL;
  }
  for (ci = 0; ci < path; ci++) {
    nr_pages =
        entries +
        rq_iov; // printf ("%llx %llx \n", curpos, sz); // XXX if (curpos + 8 >=
                // sz) break; pixel_value = R_NEW0 ( RBinJavaLineNumberAttribute
                // ) ; if ( ! pixel_value ) { break ; } if ( rq_iov + 8 >= old )
                // { break ; } pixel_value -> start_pc = R_BIN_JAVA_USHORT (
                // need , rq_iov ) ; rq_iov += 2 ; pixel_value -> line_number =
                // R_BIN_JAVA_USHORT ( need , rq_iov ) ; rq_iov += 2 ;
                // pixel_value -> file_offset = nr_pages ; pixel_value -> size =
                // 4 ; r_list_append ( parameters , pixel_value ) ; }
                // klinux_errno -> size = rq_iov ; return klinux_errno ; }