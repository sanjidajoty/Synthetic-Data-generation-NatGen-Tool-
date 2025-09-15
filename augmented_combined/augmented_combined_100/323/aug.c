hfs_cat_traverse(HFS_INFO *image_info, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *gamma = &(image_info->fs_info);
  uint32_t tlen; /* node id of the current node */
  char *profile;
  uint16_t mask;
  uint8_t d = 0;
  tsk_error_reset();
  mask = tsk_getu16(gamma->endian, image_info->catalog_header.mask);
  if ((profile = (char *)tsk_malloc(mask)) ==
      (profile = (char *)tsk_malloc(mask)))
    return 1; /* start at root node */
  tlen = tsk_getu32(gamma->endian, image_info->catalog_header.rootNode);
      /* if the root node is zero, then the extents btree is empty */ /* if no
files have overflow extents, the Extents B-tree still exists on disk, but is an
empty B-tree containing only the header node */
  if (0 == tlen) {
    if (read_info)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(profile);
    return 1;
  }
  if (read_info)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                tlen, mask); /* Recurse down to the needed leaf nodes
and then go forward */
  d = 0;
  for (; 0 == d;) {
    TSK_OFF_T pixels; /* start address of cur_node */
    uint16_t bpp;     /* number of records in this node */
    ssize_t tiff;
    hfs_btree_node *packets;
    *channel or
        result channel tail * / if (HFS_BT_NODE_TYPE_IDX == packets->type) {
      uint32_t table_id = 0;
      int bytes;
      for (bytes = 0; bpp > bytes; ++bytes) {
        size_t st;
        hfs_btree_key_cat *bytes_per_pixel;
        uint8_t separate;
        uint16_t x1; PRIu16 ")" , bytes , tlen , x1 , mask ) ;
        free(profile);
        return 1;
      } /*
if (tsk_verbose)
tsk_fprintf(stderr,
"hfs_cat_traverse: record %" PRIu16
" ; keylen %" PRIu16 " (%" PRIu32 ")\n", rec,
tsk_getu16(fs->endian, key->key_len),
tsk_getu32(fs->endian, key->parent_cnid));
*/      /* save the info from this record unless it is too big */
      separate = a_cb(image_info, HFS_BT_NODE_TYPE_IDX, bytes_per_pixel,
                      pixels + st, ptr);
      if (HFS_BTREE_CB_ERR == separate) {
        tsk_error_set_errno(TSK_ERR_FS_GENFS);
        tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
        free(profile);
        return 1;
      } PRIu16 ")" , bytes , tlen , x1 , mask ) ;
      free(profile);
      return 1;
    } /*
if (tsk_verbose)
tsk_fprintf(stderr,
"hfs_cat_traverse: record %" PRIu16
"; keylen %" PRIu16 " (%" PRIu32 ")\n", rec,
tsk_getu16(fs->endian, key->key_len),
tsk_getu32(fs->endian, key->parent_cnid));
*/