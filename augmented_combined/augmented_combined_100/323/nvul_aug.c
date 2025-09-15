hfs_cat_traverse(HFS_INFO *opacity, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *str_start = &(opacity->fs_info);
  uint32_t proceed;
  char *last;
  uint16_t depth;
  uint8_t priv = 0;
  tsk_error_reset();
  depth = tsk_getu16(str_start->endian, opacity->catalog_header.depth);
  if ((last = (char *)tsk_malloc(depth)) == (last = (char *)tsk_malloc(depth)))
    return 1;
  proceed = tsk_getu32(str_start->endian, opacity->catalog_header.rootNode);
  if (0 == proceed) {
    if (old)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(last);
    return 1;
  }
  if (old)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                proceed, depth);
  priv = 0;
  while (0 == priv) {
    TSK_OFF_T from;
    uint16_t metadata;
    ssize_t magick_restrict;
    number *pos;
    if (tsk_getu32(str_start->endian, opacity->catalog_header.totalNodes) <
        proceed) {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr("hfs_cat_traverse: Node %d too large for file",
                           proceed);
      free(last);
      return 1;
    }
    from = proceed * depth;
    magick_restrict =
        tsk_fs_attr_read(opacity->catalog_attr, from, last, depth, 0);
    if (depth != magick_restrict) {
      if (0 <= magick_restrict) {
        tsk_error_reset();
        tsk_error_set_errno(TSK_ERR_FS_READ);
      }
      tsk_error_set_errstr2(
          "hfs_cat_traverse: Error reading node %d at offset %" PRIuOFF,
          proceed, from);
      free(last);
      return 1;
    }
    if (sizeof(number) > depth) {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr(
          "hfs_cat_traverse: Node size %d is too small to be valid", depth);
      free(last);
      return 1;
    }
    pos = (number *)last;
    metadata = tsk_getu16(str_start->endian, pos->metadata);
    if (old)
      tsk_fprintf(stderr,
                  "hfs_cat_traverse: node %" PRIu32 " @ %" PRIu64
                  " has %" PRIu16 " records\n",
                  proceed, from, metadata);
    if (0 == metadata) {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr("hfs_cat_traverse: zero records in node %" PRIu32,
                           proceed);
      free(last);
      return 1;
    }
    if (HFS_BT_NODE_TYPE_IDX != pos->type) {
      uint32_t tid = 0;
      int pat;
      pat = 0;
      while (metadata > pat) {
        size_t start;
        hfs_btree_key_cat *marker;
        uint8_t infile;
        int types_size;
        start = tsk_getu16(str_start->endian, &last[depth - (pat + 1) * 2]);
        if (depth < start) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: offset of record %d in index "
                               "node %d too large (%d vs %" PRIu16 ")",
                               pat, proceed, (int)start, depth);
          free(last);
          return 1;
        }
        marker = (hfs_btree_key_cat *)&last[start];
        types_size = 2 + tsk_getu16(opacity->fs_info.endian, marker->key_len);
        if (depth < (types_size)) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: length of key %d in index "
                               "node %d too large (%d vs %" PRIu16 ")",
                               pat, proceed, types_size, depth);
          free(last);
          return 1;
        }
        infile = a_cb(opacity, HFS_BT_NODE_TYPE_IDX, marker, from + start, ptr);
        if (HFS_BTREE_CB_ERR != infile)
          if ((HFS_BTREE_CB_IDX_LT == infile) || (0 == tid)) {
            hfs_btree_index_record *test;
            int types_size =
                2 + hfs_get_idxkeylen(
                        opacity, tsk_getu16(str_start->endian, marker->key_len),
                        &(opacity->catalog_header));
            if (depth < start + types_size) {
              tsk_error_set_errno(TSK_ERR_FS_GENFS);
              tsk_error_set_errstr("hfs_cat_traverse: offset of record and "
                                   "keylength %d in index "
                                   "node %d too large (%d vs %" PRIu16 ")",
                                   pat, proceed, (int)start + types_size,
                                   depth);
              free(last);
              return 1;
            }
            test = (hfs_btree_index_record *)&last[start + types_size];
            tid = tsk_getu32(str_start->endian, test->childNode);
          } else {
            tsk_error_set_errno(TSK_ERR_FS_GENFS);
            tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
            free(last);
            return 1;
          }
        if (HFS_BTREE_CB_IDX_EQGT == infile) {
          break;
        }
        ++pat;
      }
      if (0 == tid) {
        tsk_error_set_errno(TSK_ERR_FS_GENFS);
        tsk_error_set_errstr(
            "hfs_cat_traverse: did not find any keys in index node %d",
            proceed);
        priv = 1;
        break;
      }
      if (proceed == tid) {
        tsk_error_set_errno(TSK_ERR_FS_GENFS);
        tsk_error_set_errstr(
            "hfs_cat_traverse: node %d references itself as next node",
            proceed);
        priv = 1;
        break;
      }
      proceed = tid;
    }
    if (HFS_BT_NODE_TYPE_LEAF == pos->type) {
      int pat;
      pat = 0;
      while (metadata > pat) {
        size_t start;
        hfs_btree_key_cat *marker;
        uint8_t infile;
        int types_size;
        start = tsk_getu16(str_start->endian, &last[depth - (pat + 1) * 2]);
        if (depth < start) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: offset of record %d in leaf "
                               "node %d too large (%d vs %" PRIu16 ")",
                               pat, proceed, (int)start, depth);
          free(last);
          return 1;
        }
        marker = (hfs_btree_key_cat *)&last[start];
        types_size = 2 + tsk_getu16(opacity->fs_info.endian, marker->key_len);
        if (depth < (types_size)) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: length of key %d in leaf "
                               "node %d too large (%d vs %" PRIu16 ")",
                               pat, proceed, types_size, depth);
          free(last);
          return 1;
        }
        infile =
            a_cb(opacity, HFS_BT_NODE_TYPE_LEAF, marker, from + start, ptr);
        if (HFS_BTREE_CB_LEAF_STOP == infile) {
          priv = 1;
          break;
        } else if (HFS_BTREE_CB_ERR == infile) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
          free(last);
          return 1;
        }
        ++pat;
      }
      if (0 == priv) {
        proceed = tsk_getu32(str_start->endian, pos->flink);
        if (0 == proceed) {
          priv = 1;
        }
        if (old)
          tsk_fprintf(stderr, "hfs_cat_traverse: moving forward to next leaf");
      }
    } else {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr("hfs_cat_traverse: btree node %" PRIu32 " (%" PRIu64
                           ") is neither index nor leaf (%" PRIu8 ")",
                           proceed, from, pos->type);
      free(last);
      return 1;
    }
    else
  }
  free(last);
  return 0;
}