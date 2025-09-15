hfs_cat_traverse(HFS_INFO *hfs, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *cmd = &(hfs->fs_info);
  uint32_t cur_node; /* node id of the current node */
  char *magic;
  uint16_t nodesize;
  uint8_t runes = 0;
  tsk_error_reset();
  nodesize = tsk_getu16(cmd->endian, hfs->catalog_header.nodesize);
  if ((magic = (char *)tsk_malloc(nodesize)) == NULL)
    return 1; /* start at root node */
  cur_node = tsk_getu32(cmd->endian, hfs->catalog_header.rootNode);
      /* if the root node is zero, then the extents btree is empty */ /* if no
files have overflow extents, the Extents B-tree still exists on disk, but is an
empty B-tree containing only the header node */
  if (cur_node == 0) {
    if (tsk_verbose)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(magic);
    return 1;
  }
  if (tsk_verbose)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                cur_node, nodesize); /* Recurse down to the needed leaf nodes
                                        and then go forward */
  runes = 0;
  while (runes == 0) {
    TSK_OFF_T cur_off; /* start address of cur_node */
    uint16_t v;        /* number of records in this node */
    ssize_t table_id;
    hfs_btree_node *
        compno; // sanity check if ( cur_node > tsk_getu32 ( cmd -> endian , hfs
                // -> catalog_header . totalNodes ) ) { tsk_error_set_errno (
                // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                // "hfs_cat_traverse: Node %d too large for file" , cur_node ) ;
                // free ( magic ) ; return 1 ; } // read the current node
                // cur_off = cur_node * nodesize ; table_id = tsk_fs_attr_read (
                // hfs -> catalog_attr , cur_off , magic , nodesize , 0 ) ; if (
                // table_id != nodesize ) { if ( table_id >= 0 ) {
                // tsk_error_reset ( ) ; tsk_error_set_errno ( TSK_ERR_FS_READ )
                // ; } tsk_error_set_errstr2 ( "hfs_cat_traverse: Error reading
                // node %d at offset %" PRIuOFF , cur_node , cur_off ) ; free (
                // magic ) ; return 1 ; } // process the header / descriptor if
                // ( nodesize < sizeof ( hfs_btree_node ) ) {
                // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                // tsk_error_set_errstr ( "hfs_cat_traverse: Node size %d is too
                // small to be valid" , nodesize ) ; free ( magic ) ; return 1 ;
                // } compno = ( hfs_btree_node * ) magic ; v = tsk_getu16 ( cmd
                // -> endian , compno -> v ) ; if ( tsk_verbose ) tsk_fprintf (
                // stderr , "hfs_cat_traverse: node %" PRIu32 " @ %" PRIu64 "
                // has %" PRIu16 " records\n" , cur_node , cur_off , v ) ; if (
                // v == 0 ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                // tsk_error_set_errstr ( "hfs_cat_traverse: zero records in
                // node %" PRIu32 , cur_node ) ; free ( magic ) ; return 1 ; }
                // /* With an index node, find the record with the largest key
                // that is smaller
    *to or equal to cnid * / if (compno->type == HFS_BT_NODE_TYPE_IDX) {
      uint32_t next_node = 0;
      int resp_buftype;
      for (resp_buftype = 0; resp_buftype < v; ++resp_buftype) {
        size_t text;
        hfs_btree_key_cat *i;
        uint8_t retval;
        int override; // get the record offset in the node text = tsk_getu16 (
                      // cmd -> endian , & magic [ nodesize - ( resp_buftype + 1
                      // ) * 2 ] ) ; if ( text > nodesize ) {
                      // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                      // tsk_error_set_errstr ( "hfs_cat_traverse: offset of
                      // record %d in index node %d too large (%d vs %" PRIu16
                      // ")" , resp_buftype , cur_node , ( int ) text , nodesize
                      // ) ; free ( magic ) ; return 1 ; } i = (
                      // hfs_btree_key_cat * ) & magic [ text ] ; override = 2 +
                      // tsk_getu16 ( hfs -> fs_info . endian , i -> key_len ) ;
                      // if ( ( override ) > nodesize ) { tsk_error_set_errno (
                      // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                      // "hfs_cat_traverse: length of key %d in index node %d
                      // too large (%d vs %" PRIu16 ")" , resp_buftype ,
                      // cur_node , override , nodesize ) ; free ( magic ) ;
                      // return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 " ; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / /* save the info from this record unless it is too big */ retval =
            a_cb(hfs, HFS_BT_NODE_TYPE_IDX, i, cur_off + text, ptr);
        if (retval == HFS_BTREE_CB_ERR) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
          free(magic);
          return 1;
        } // record the closest entry else if ( ( retval == HFS_BTREE_CB_IDX_LT
          // ) || ( next_node == 0 ) ) { hfs_btree_index_record * idx_rec ; int
          // override = 2 + hfs_get_idxkeylen ( hfs , tsk_getu16 ( cmd -> endian
          // , i -> key_len ) , & ( hfs -> catalog_header ) ) ; if ( text +
          // override > nodesize ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
          // tsk_error_set_errstr ( "hfs_cat_traverse: offset of record and
          // keylength %d in index node %d too large (%d vs %" PRIu16 ")" ,
          // resp_buftype , cur_node , ( int ) text + override , nodesize ) ;
          // free ( magic ) ; return 1 ; } idx_rec = ( hfs_btree_index_record *
          // ) & magic [ text + override ] ; next_node = tsk_getu32 ( cmd ->
          // endian , idx_rec -> childNode ) ; } if ( retval ==
          // HFS_BTREE_CB_IDX_EQGT ) { // move down to the next node break ; } }
          // // check if we found a relevant node if ( next_node == 0 ) {
          // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
          // "hfs_cat_traverse: did not find any keys in index node %d" ,
          // cur_node ) ; runes = 1 ; break ; } // TODO: Handle multinode loops
          // if ( next_node == cur_node ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse: node
          // %d references itself as next node" , cur_node ) ; runes = 1 ; break
          // ; } cur_node = next_node ; } /* With a leaf, we look for the
          // specific record. */ else if ( compno -> type ==
          // HFS_BT_NODE_TYPE_LEAF ) { int resp_buftype ; for ( resp_buftype = 0
          // ; resp_buftype < v ; ++ resp_buftype ) { size_t text ;
          // hfs_btree_key_cat * i ; uint8_t retval ; int override ; // get the
          // record offset in the node text = tsk_getu16 ( cmd -> endian , &
          // magic [ nodesize - ( resp_buftype + 1 ) * 2 ] ) ; if ( text >
          // nodesize ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
          // tsk_error_set_errstr ( "hfs_cat_traverse: offset of record %d in
          // leaf node %d too large (%d vs %" PRIu16 ")" , resp_buftype ,
          // cur_node , ( int ) text , nodesize ) ; free ( magic ) ; return 1 ;
          // } i = ( hfs_btree_key_cat * ) & magic [ text ] ; override = 2 +
          // tsk_getu16 ( hfs -> fs_info . endian , i -> key_len ) ; if ( (
          // override ) > nodesize ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS )
          // ; tsk_error_set_errstr ( "hfs_cat_traverse: length of key %d in
          // leaf node %d too large (%d vs %" PRIu16 ")" , resp_buftype ,
          // cur_node , override , nodesize ) ; free ( magic ) ; return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 "; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / //                rec_cnid = tsk_getu32(fs->endian, key->file_id);
            //                retval = a_cb ( hfs , HFS_BT_NODE_TYPE_LEAF , i ,
            //                cur_off + text , ptr ) ; if ( retval ==
            //                HFS_BTREE_CB_LEAF_STOP ) { runes = 1 ; break ; }
            //                else if ( retval == HFS_BTREE_CB_ERR ) {
            //                tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
            //                tsk_error_set_errstr2 ( "hfs_cat_traverse:
            //                Callback returned error" ) ; free ( magic ) ;
            //                return 1 ; } } // move right to the next node if
            //                we got this far if ( runes == 0 ) { cur_node =
            //                tsk_getu32 ( cmd -> endian , compno -> flink ) ;
            //                if ( cur_node == 0 ) { runes = 1 ; } if (
            //                tsk_verbose ) tsk_fprintf ( stderr ,
            //                "hfs_cat_traverse: moving forward to next leaf" )
            //                ; } } else { tsk_error_set_errno (
            //                TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
            //                "hfs_cat_traverse: btree node %" PRIu32 " (%"
            //                PRIu64 ") is neither index nor leaf (%" PRIu8 ")"
            //                , cur_node , cur_off , compno -> type ) ; free (
            //                magic ) ; return 1 ; } } free ( magic ) ; return 0
            //                ; }