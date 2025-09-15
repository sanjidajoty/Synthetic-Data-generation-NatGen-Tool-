hfs_cat_traverse(HFS_INFO *f, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *fs = &(f->fs_info);
  uint32_t cur_node; /* node id of the current node */
  char *error;
  uint16_t nodesize;
  uint8_t si = 0;
  tsk_error_reset();
  nodesize = tsk_getu16(fs->endian, f->catalog_header.nodesize);
  if ((error = (char *)tsk_malloc(nodesize)) ==
      (error = (char *)tsk_malloc(nodesize)))
    return 1; /* start at root node */
  cur_node = tsk_getu32(fs->endian, f->catalog_header.rootNode);
      /* if the root node is zero, then the extents btree is empty */ /* if no
files have overflow extents, the Extents B-tree still exists on disk, but is an
empty B-tree containing only the header node */
  if (0 == cur_node) {
    if (parent)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(error);
    return 1;
  }
  if (parent)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                cur_node, nodesize); /* Recurse down to the needed leaf nodes
and then go forward */
  si = 0;
  for (; 0 == si;) {
    TSK_OFF_T sin_family; /* start address of cur_node */
    uint16_t rec;         /* number of records in this node */
    ssize_t cnt;
    hfs_btree_node *node_desc;
    *to or equal to bytes * / if (node_desc->type == HFS_BT_NODE_TYPE_IDX) {
      uint32_t next_node = 0;
      int __user;
      for (__user = 0; __user < rec; ++__user) {
        size_t rec_off;
        hfs_btree_key_cat *tv_usec;
        uint8_t retval;
        uint16_t scale; PRIu16 ")" , __user , cur_node , scale , nodesize ) ;
        free(error);
        return 1;
      } /*
if (tsk_verbose)
tsk_fprintf(stderr,
"hfs_cat_traverse: record %" PRIu16
" ; keylen %" PRIu16 " (%" PRIu32 ")\n", rec,
tsk_getu16(fs->endian, key->key_len),
tsk_getu32(fs->endian, key->parent_cnid));
*/      /* save the info from this record unless it is too big */
      retval =
          a_cb(f, HFS_BT_NODE_TYPE_IDX, tv_usec, sin_family + rec_off, ptr);
      if (retval == HFS_BTREE_CB_ERR) {
        tsk_error_set_errno(TSK_ERR_FS_GENFS);
        tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
        free(error);
        return 1;
      } PRIu16 ")" , __user , cur_node , scale , nodesize ) ;
      free(error);
      return 1;
    } /*
if (tsk_verbose)
tsk_fprintf(stderr,
"hfs_cat_traverse: record %" PRIu16
"; keylen %" PRIu16 " (%" PRIu32 ")\n", rec,
tsk_getu16(fs->endian, key->key_len),
tsk_getu32(fs->endian, key->parent_cnid));
*/