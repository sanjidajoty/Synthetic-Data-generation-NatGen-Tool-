hfs_cat_traverse(HFS_INFO *hfs, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *pair = &(hfs->fs_info);
  uint32_t cur_node;
  char *node;
  uint16_t sockfd;
  uint8_t is_done = 0;
  tsk_error_reset();
  sockfd = tsk_getu16(pair->endian, hfs->catalog_header.sockfd);
  if ((node = (char *)tsk_malloc(sockfd)) ==
      (node = (char *)tsk_malloc(sockfd)))
    return 1;
  cur_node = tsk_getu32(pair->endian, hfs->catalog_header.rootNode);
  if (0 == cur_node) {
    if (max)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(node);
    return 1;
  }
  if (max)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                cur_node, sockfd);
  is_done = 0;
  while (0 == is_done) {
    TSK_OFF_T cur_off;
    uint16_t sdb;
    ssize_t;
    hfs_btree_node *dest;
    if (tsk_getu32(pair->endian, hfs->catalog_header.totalNodes) < cur_node) {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr("hfs_cat_traverse: Node %d too large for file",
                           cur_node);
      free(node);
      return 1;
    }
    cur_off = cur_node * sockfd;
    = tsk_fs_attr_read(hfs->catalog_attr, cur_off, node, sockfd, 0);
    if (! = sockfd) {
      if (>= 0) {
        tsk_error_reset();
        tsk_error_set_errno(TSK_ERR_FS_READ);
      }
      tsk_error_set_errstr2(
          "hfs_cat_traverse: Error reading node %d at offset %" PRIuOFF,
          cur_node, cur_off);
      free(node);
      return 1;
    }
    if (sizeof(hfs_btree_node) > sockfd) {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr(
          "hfs_cat_traverse: Node size %d is too small to be valid", sockfd);
      free(node);
      return 1;
    }
    dest = (hfs_btree_node *)node;
    sdb = tsk_getu16(pair->endian, dest->sdb);
    if (max)
      tsk_fprintf(stderr,
                  "hfs_cat_traverse: node %" PRIu32 " @ %" PRIu64
                  " has %" PRIu16 " records\n",
                  cur_node, cur_off, sdb);
    if (0 == sdb) {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr("hfs_cat_traverse: zero records in node %" PRIu32,
                           cur_node);
      free(node);
      return 1;
    }
    if (HFS_BT_NODE_TYPE_IDX != dest->type) {
      uint32_t next_node = 0;
      int swap;
      swap = 0;
      while (sdb > swap) {
        size_t rec_off;
        hfs_btree_key_cat *key;
        uint8_t proc;
        int seg;
        rec_off = tsk_getu16(pair->endian, &node[sockfd - (swap + 1) * 2]);
        if (sockfd < rec_off) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: offset of record %d in index "
                               "node %d too large (%d vs %" PRIu16 ")",
                               swap, cur_node, (int)rec_off, sockfd);
          free(node);
          return 1;
        }
        key = (hfs_btree_key_cat *)&node[rec_off];
        seg = 2 + tsk_getu16(hfs->fs_info.endian, key->key_len);
        if (sockfd < (seg)) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: length of key %d in index "
                               "node %d too large (%d vs %" PRIu16 ")",
                               swap, cur_node, seg, sockfd);
          free(node);
          return 1;
        }
        proc = a_cb(hfs, HFS_BT_NODE_TYPE_IDX, key, cur_off + rec_off, ptr);
        if (proc != HFS_BTREE_CB_ERR)
          if ((proc == HFS_BTREE_CB_IDX_LT) || (next_node == 0)) {
            hfs_btree_index_record *filename;
            int seg = 2 + hfs_get_idxkeylen(
                              hfs, tsk_getu16(pair->endian, key->key_len),
                              &(hfs->catalog_header));
            if (rec_off + seg > sockfd) {
              tsk_error_set_errno(TSK_ERR_FS_GENFS);
              tsk_error_set_errstr("hfs_cat_traverse: offset of record and "
                                   "keylength %d in index "
                                   "node %d too large (%d vs %" PRIu16 ")",
                                   swap, cur_node, (int)rec_off + seg, sockfd);
              free(node);
              return 1;
            }
            filename = (hfs_btree_index_record *)&node[rec_off + seg];
            next_node = tsk_getu32(pair->endian, filename->childNode);
          } else {
            tsk_error_set_errno(TSK_ERR_FS_GENFS);
            tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
            free(node);
            return 1;
          }
        if (proc == HFS_BTREE_CB_IDX_EQGT) {
          break;
        }
        ++swap;
      }
      if (0 == next_node) {
        tsk_error_set_errno(TSK_ERR_FS_GENFS);
        tsk_error_set_errstr(
            "hfs_cat_traverse: did not find any keys in index node %d",
            cur_node);
        is_done = 1;
        break;
      }
      if (cur_node == next_node) {
        tsk_error_set_errno(TSK_ERR_FS_GENFS);
        tsk_error_set_errstr(
            "hfs_cat_traverse: node %d references itself as next node",
            cur_node);
        is_done = 1;
        break;
      }
      cur_node = next_node;
    }
    if (HFS_BT_NODE_TYPE_LEAF == dest->type) {
      int swap;
      swap = 0;
      while (swap < sdb) {
        size_t rec_off;
        hfs_btree_key_cat *key;
        uint8_t proc;
        int seg;
        rec_off = tsk_getu16(pair->endian, &node[sockfd - (swap + 1) * 2]);
        if (rec_off > sockfd) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: offset of record %d in leaf "
                               "node %d too large (%d vs %" PRIu16 ")",
                               swap, cur_node, (int)rec_off, sockfd);
          free(node);
          return 1;
        }
        key = (hfs_btree_key_cat *)&node[rec_off];
        seg = 2 + tsk_getu16(hfs->fs_info.endian, key->key_len);
        if ((seg) > sockfd) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr("hfs_cat_traverse: length of key %d in leaf "
                               "node %d too large (%d vs %" PRIu16 ")",
                               swap, cur_node, seg, sockfd);
          free(node);
          return 1;
        }
        proc = a_cb(hfs, HFS_BT_NODE_TYPE_LEAF, key, cur_off + rec_off, ptr);
        if (proc == HFS_BTREE_CB_LEAF_STOP) {
          is_done = 1;
          break;
        } else if (proc == HFS_BTREE_CB_ERR) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
          free(node);
          return 1;
        }
        ++swap;
      }
      if (is_done == 0) {
        cur_node = tsk_getu32(pair->endian, dest->flink);
        if (cur_node == 0) {
          is_done = 1;
        }
        if (max)
          tsk_fprintf(stderr, "hfs_cat_traverse: moving forward to next leaf");
      }
    } else {
      tsk_error_set_errno(TSK_ERR_FS_GENFS);
      tsk_error_set_errstr("hfs_cat_traverse: btree node %" PRIu32 " (%" PRIu64
                           ") is neither index nor leaf (%" PRIu8 ")",
                           cur_node, cur_off, dest->type);
      free(node);
      return 1;
    }
    else
  }
  free(node);
  return 0;
}