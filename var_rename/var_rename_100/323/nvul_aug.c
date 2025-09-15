hfs_cat_traverse(HFS_INFO *endp, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *sg = &(endp->fs_info);
  uint32_t next_out; /* node id of the current node */
  char *next_in;
  uint16_t parameters;
  uint8_t stride = 0;
  tsk_error_reset();
  parameters = tsk_getu16(sg->endian, endp->catalog_header.parameters);
  if ((next_in = (char *)tsk_malloc(parameters)) == NULL)
    return 1; /* start at root node */
  next_out = tsk_getu32(sg->endian, endp->catalog_header.rootNode);
      /* if the root node is zero, then the extents btree is empty */ /* if no
files have overflow extents, the Extents B-tree still exists on disk, but is an
empty B-tree containing only the header node */
  if (next_out == 0) {
    if (link_shdr)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(next_in);
    return 1;
  }
  if (link_shdr)
    tsk_fprintf(stderr,
                "hfs_cat_traverse: starting at "
                "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
                next_out, parameters); /* Recurse down to the needed leaf nodes
                                          and then go forward */
  stride = 0;
  while (stride == 0) {
    TSK_OFF_T s_len; /* start address of cur_node */
    uint16_t noff;   /* number of records in this node */
    ssize_t tv_usec;
    p_cp
        *sock; // sanity check if ( next_out > tsk_getu32 ( sg -> endian , endp
               // -> catalog_header . totalNodes ) ) { tsk_error_set_errno (
               // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
               // Node %d too large for file" , next_out ) ; free ( next_in ) ;
               // return 1 ; } // read the current node s_len = next_out *
               // parameters ; tv_usec = tsk_fs_attr_read ( endp -> catalog_attr
               // , s_len , next_in , parameters , 0 ) ; if ( tv_usec !=
               // parameters ) { if ( tv_usec >= 0 ) { tsk_error_reset ( ) ;
               // tsk_error_set_errno ( TSK_ERR_FS_READ ) ; }
               // tsk_error_set_errstr2 ( "hfs_cat_traverse: Error reading node
               // %d at offset %" PRIuOFF , next_out , s_len ) ; free ( next_in
               // ) ; return 1 ; } // process the header / descriptor if (
               // parameters < sizeof ( p_cp ) ) { tsk_error_set_errno (
               // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
               // Node size %d is too small to be valid" , parameters ) ; free (
               // next_in ) ; return 1 ; } sock = ( p_cp * ) next_in ; noff =
               // tsk_getu16 ( sg -> endian , sock -> noff ) ; if ( link_shdr )
               // tsk_fprintf ( stderr , "hfs_cat_traverse: node %" PRIu32 " @
               // %" PRIu64 " has %" PRIu16 " records\n" , next_out , s_len ,
               // noff ) ; if ( noff == 0 ) { tsk_error_set_errno (
               // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
               // zero records in node %" PRIu32 , next_out ) ; free ( next_in )
               // ; return 1 ; } /* With an index node, find the record with the
               // largest key that is smaller
    *to or equal to cnid * / if (sock->type == HFS_BT_NODE_TYPE_IDX) {
      uint32_t ret = 0;
      int offsets;
      for (offsets = 0; offsets < noff; ++offsets) {
        size_t vda_name;
        hfs_btree_key_cat *packets;
        uint8_t mm;
        int rv; // get the record offset in the node vda_name = tsk_getu16 ( sg
                // -> endian , & next_in [ parameters - ( offsets + 1 ) * 2 ] )
                // ; if ( vda_name > parameters ) { tsk_error_set_errno (
                // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                // "hfs_cat_traverse: offset of record %d in index node %d too
                // large (%d vs %" PRIu16 ")" , offsets , next_out , ( int )
                // vda_name , parameters ) ; free ( next_in ) ; return 1 ; }
                // packets = ( hfs_btree_key_cat * ) & next_in [ vda_name ] ; rv
                // = 2 + tsk_getu16 ( endp -> fs_info . endian , packets ->
                // key_len ) ; if ( ( rv ) > parameters ) { tsk_error_set_errno
                // ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                // "hfs_cat_traverse: length of key %d in index node %d too
                // large (%d vs %" PRIu16 ")" , offsets , next_out , rv ,
                // parameters ) ; free ( next_in ) ; return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 " ; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / /* save the info from this record unless it is too big */ mm =
            a_cb(endp, HFS_BT_NODE_TYPE_IDX, packets, s_len + vda_name, ptr);
        if (mm == HFS_BTREE_CB_ERR) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
          free(next_in);
          return 1;
        } // record the closest entry else if ( ( mm == HFS_BTREE_CB_IDX_LT ) ||
          // ( ret == 0 ) ) { hfs_btree_index_record * diff ; int rv = 2 +
          // hfs_get_idxkeylen ( endp , tsk_getu16 ( sg -> endian , packets ->
          // key_len ) , & ( endp -> catalog_header ) ) ; if ( vda_name + rv >
          // parameters ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
          // tsk_error_set_errstr ( "hfs_cat_traverse: offset of record and
          // keylength %d in index node %d too large (%d vs %" PRIu16 ")" ,
          // offsets , next_out , ( int ) vda_name + rv , parameters ) ; free (
          // next_in ) ; return 1 ; } diff = ( hfs_btree_index_record * ) &
          // next_in [ vda_name + rv ] ; ret = tsk_getu32 ( sg -> endian , diff
          // -> childNode ) ; } if ( mm == HFS_BTREE_CB_IDX_EQGT ) { // move
          // down to the next node break ; } } // check if we found a relevant
          // node if ( ret == 0 ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
          // tsk_error_set_errstr ( "hfs_cat_traverse: did not find any keys in
          // index node %d" , next_out ) ; stride = 1 ; break ; } // TODO:
          // Handle multinode loops if ( ret == next_out ) { tsk_error_set_errno
          // ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
          // node %d references itself as next node" , next_out ) ; stride = 1 ;
          // break ; } next_out = ret ; } /* With a leaf, we look for the
          // specific record. */ else if ( sock -> type == HFS_BT_NODE_TYPE_LEAF
          // ) { int offsets ; for ( offsets = 0 ; offsets < noff ; ++ offsets )
          // { size_t vda_name ; hfs_btree_key_cat * packets ; uint8_t mm ; int
          // rv ; // get the record offset in the node vda_name = tsk_getu16 (
          // sg -> endian , & next_in [ parameters - ( offsets + 1 ) * 2 ] ) ;
          // if ( vda_name > parameters ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
          // offset of record %d in leaf node %d too large (%d vs %" PRIu16 ")"
          // , offsets , next_out , ( int ) vda_name , parameters ) ; free (
          // next_in ) ; return 1 ; } packets = ( hfs_btree_key_cat * ) &
          // next_in [ vda_name ] ; rv = 2 + tsk_getu16 ( endp -> fs_info .
          // endian , packets -> key_len ) ; if ( ( rv ) > parameters ) {
          // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
          // "hfs_cat_traverse: length of key %d in leaf node %d too large (%d
          // vs %" PRIu16 ")" , offsets , next_out , rv , parameters ) ; free (
          // next_in ) ; return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 "; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / //                rec_cnid = tsk_getu32(fs->endian, key->file_id);
            //                mm = a_cb ( endp , HFS_BT_NODE_TYPE_LEAF , packets
            //                , s_len + vda_name , ptr ) ; if ( mm ==
            //                HFS_BTREE_CB_LEAF_STOP ) { stride = 1 ; break ; }
            //                else if ( mm == HFS_BTREE_CB_ERR ) {
            //                tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
            //                tsk_error_set_errstr2 ( "hfs_cat_traverse:
            //                Callback returned error" ) ; free ( next_in ) ;
            //                return 1 ; } } // move right to the next node if
            //                we got this far if ( stride == 0 ) { next_out =
            //                tsk_getu32 ( sg -> endian , sock -> flink ) ; if (
            //                next_out == 0 ) { stride = 1 ; } if ( link_shdr )
            //                tsk_fprintf ( stderr , "hfs_cat_traverse: moving
            //                forward to next leaf" ) ; } } else {
            //                tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
            //                tsk_error_set_errstr ( "hfs_cat_traverse: btree
            //                node %" PRIu32 " (%" PRIu64 ") is neither index
            //                nor leaf (%" PRIu8 ")" , next_out , s_len , sock
            //                -> type ) ; free ( next_in ) ; return 1 ; } } free
            //                ( next_in ) ; return 0 ; }