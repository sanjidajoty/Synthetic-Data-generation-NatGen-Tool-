hfs_cat_traverse(HFS_INFO *hfs, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *src_size = &(hfs->fs_info);
  uint32_t cur_node; /* node id of the current node */
  char *node;
  uint16_t protocol;
  uint8_t is_done = 0;
  tsk_error_reset();
  protocol = tsk_getu16(src_size->endian, hfs->catalog_header.protocol);
  if ((node = (char *)tsk_malloc(protocol)) == NULL)
    return 1; /* start at root node */
  cur_node = tsk_getu32(src_size->endian, hfs->catalog_header.rootNode);
      /* if the root node is zero, then the extents btree is empty */ /* if no
files have overflow extents, the Extents B-tree still exists on disk, but is an
empty B-tree containing only the header node */
  if (cur_node == 0) {
    if (tsk_verbose)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(node);
    return 1;
  }
  if (tsk_verbose)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                cur_node, protocol); /* Recurse down to the needed leaf nodes
                                        and then go forward */
  is_done = 0;
  while (is_done == 0) {
    TSK_OFF_T desc;    /* start address of cur_node */
    uint16_t position; /* number of records in this node */
    ssize_t cnt;
    hfs_btree_node
        *columns; // sanity check if ( cur_node > tsk_getu32 ( src_size ->
                  // endian , hfs -> catalog_header . totalNodes ) ) {
                  // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                  // tsk_error_set_errstr ( "hfs_cat_traverse: Node %d too large
                  // for file" , cur_node ) ; free ( node ) ; return 1 ; } //
                  // read the current node desc = cur_node * protocol ; cnt =
                  // tsk_fs_attr_read ( hfs -> catalog_attr , desc , node ,
                  // protocol , 0 ) ; if ( cnt != protocol ) { if ( cnt >= 0 ) {
                  // tsk_error_reset ( ) ; tsk_error_set_errno ( TSK_ERR_FS_READ
                  // ) ; } tsk_error_set_errstr2 ( "hfs_cat_traverse: Error
                  // reading node %d at offset %" PRIuOFF , cur_node , desc ) ;
                  // free ( node ) ; return 1 ; } // process the header /
                  // descriptor if ( protocol < sizeof ( hfs_btree_node ) ) {
                  // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                  // tsk_error_set_errstr ( "hfs_cat_traverse: Node size %d is
                  // too small to be valid" , protocol ) ; free ( node ) ;
                  // return 1 ; } columns = ( hfs_btree_node * ) node ; position
                  // = tsk_getu16 ( src_size -> endian , columns -> position ) ;
                  // if ( tsk_verbose ) tsk_fprintf ( stderr ,
                  // "hfs_cat_traverse: node %" PRIu32 " @ %" PRIu64 " has %"
                  // PRIu16 " records\n" , cur_node , desc , position ) ; if (
                  // position == 0 ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS )
                  // ; tsk_error_set_errstr ( "hfs_cat_traverse: zero records in
                  // node %" PRIu32 , cur_node ) ; free ( node ) ; return 1 ; }
                  // /* With an index node, find the record with the largest key
                  // that is smaller
    *to or equal to cnid * / if (columns->type == HFS_BT_NODE_TYPE_IDX) {
      uint32_t diff = 0;
      int path;
      for (path = 0; path < position; ++path) {
        size_t iov;
        hfs_btree_key_cat *key;
        uint8_t number_colors;
        uint16_t
            keylen; // get the record offset in the node iov = tsk_getu16 (
                    // src_size -> endian , & node [ protocol - ( path + 1 ) * 2
                    // ] ) ; if ( iov > protocol ) { tsk_error_set_errno (
                    // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                    // "hfs_cat_traverse: offset of record %d in index node %d
                    // too large (%d vs %" PRIu16 ")" , path , cur_node , ( int
                    // ) iov , protocol ) ; free ( node ) ; return 1 ; } key = (
                    // hfs_btree_key_cat * ) & node [ iov ] ; keylen = 2 +
                    // tsk_getu16 ( hfs -> fs_info . endian , key -> key_len ) ;
                    // if ( ( keylen ) > protocol ) { tsk_error_set_errno (
                    // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                    // "hfs_cat_traverse: length of key %d in index node %d too
                    // large (%d vs %" PRIu16 ")" , path , cur_node , keylen ,
                    // protocol ) ; free ( node ) ; return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 " ; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / /* save the info from this record unless it is too big */
            number_colors =
            a_cb(hfs, HFS_BT_NODE_TYPE_IDX, key, desc + iov, ptr);
        if (number_colors == HFS_BTREE_CB_ERR) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
          free(node);
          return 1;
        } // record the closest entry else if ( ( number_colors ==
          // HFS_BTREE_CB_IDX_LT ) || ( diff == 0 ) ) { hfs_btree_index_record *
          // red ; int keylen = 2 + hfs_get_idxkeylen ( hfs , tsk_getu16 (
          // src_size -> endian , key -> key_len ) , & ( hfs -> catalog_header )
          // ) ; if ( iov + keylen > protocol ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
          // offset of record and keylength %d in index node %d too large (%d vs
          // %" PRIu16 ")" , path , cur_node , ( int ) iov + keylen , protocol )
          // ; free ( node ) ; return 1 ; } red = ( hfs_btree_index_record * ) &
          // node [ iov + keylen ] ; diff = tsk_getu32 ( src_size -> endian ,
          // red -> childNode ) ; } if ( number_colors == HFS_BTREE_CB_IDX_EQGT
          // ) { // move down to the next node break ; } } // check if we found
          // a relevant node if ( diff == 0 ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse: did
          // not find any keys in index node %d" , cur_node ) ; is_done = 1 ;
          // break ; } // TODO: Handle multinode loops if ( diff == cur_node ) {
          // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
          // "hfs_cat_traverse: node %d references itself as next node" ,
          // cur_node ) ; is_done = 1 ; break ; } cur_node = diff ; } /* With a
          // leaf, we look for the specific record. */ else if ( columns -> type
          // == HFS_BT_NODE_TYPE_LEAF ) { int path ; for ( path = 0 ; path <
          // position ; ++ path ) { size_t iov ; hfs_btree_key_cat * key ;
          // uint8_t number_colors ; uint16_t keylen ; // get the record offset
          // in the node iov = tsk_getu16 ( src_size -> endian , & node [
          // protocol - ( path + 1 ) * 2 ] ) ; if ( iov > protocol ) {
          // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
          // "hfs_cat_traverse: offset of record %d in leaf node %d too large
          // (%d vs %" PRIu16 ")" , path , cur_node , ( int ) iov , protocol ) ;
          // free ( node ) ; return 1 ; } key = ( hfs_btree_key_cat * ) & node [
          // iov ] ; keylen = 2 + tsk_getu16 ( hfs -> fs_info . endian , key ->
          // key_len ) ; if ( ( keylen ) > protocol ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
          // length of key %d in leaf node %d too large (%d vs %" PRIu16 ")" ,
          // path , cur_node , keylen , protocol ) ; free ( node ) ; return 1 ;
          // } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 "; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / //                rec_cnid = tsk_getu32(fs->endian, key->file_id);
            //                number_colors = a_cb ( hfs , HFS_BT_NODE_TYPE_LEAF
            //                , key , desc + iov , ptr ) ; if ( number_colors ==
            //                HFS_BTREE_CB_LEAF_STOP ) { is_done = 1 ; break ; }
            //                else if ( number_colors == HFS_BTREE_CB_ERR ) {
            //                tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
            //                tsk_error_set_errstr2 ( "hfs_cat_traverse:
            //                Callback returned error" ) ; free ( node ) ;
            //                return 1 ; } } // move right to the next node if
            //                we got this far if ( is_done == 0 ) { cur_node =
            //                tsk_getu32 ( src_size -> endian , columns -> flink
            //                ) ; if ( cur_node == 0 ) { is_done = 1 ; } if (
            //                tsk_verbose ) tsk_fprintf ( stderr ,
            //                "hfs_cat_traverse: moving forward to next leaf" )
            //                ; } } else { tsk_error_set_errno (
            //                TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
            //                "hfs_cat_traverse: btree node %" PRIu32 " (%"
            //                PRIu64 ") is neither index nor leaf (%" PRIu8 ")"
            //                , cur_node , desc , columns -> type ) ; free (
            //                node ) ; return 1 ; } } free ( node ) ; return 0 ;
            //                }