hfs_cat_traverse(HFS_INFO *tile_width, TSK_HFS_BTREE_CB a_cb, void *ptr) {
  TSK_FS_INFO *vma = &(tile_width->fs_info);
  uint32_t mem; /* node id of the current node */
  char *err;
  uint16_t regs;
  uint8_t sk = 0;
  tsk_error_reset();
  regs = tsk_getu16(vma->endian, tile_width->catalog_header.regs);
  if ((err = (char *)tsk_malloc(regs)) == NULL)
    return 1; /* start at root node */
  mem = tsk_getu32(vma->endian, tile_width->catalog_header.rootNode);
      /* if the root node is zero, then the extents btree is empty */ /* if no
files have overflow extents, the Extents B-tree still exists on disk, but is an
empty B-tree containing only the header node */
  if (mem == 0) {
    if (delta)
      tsk_fprintf(stderr, "hfs_cat_traverse: "
                          "empty extents btree\n");
    free(err);
    return 1;
  }
  if (delta)
    tsk_fprintf(
        stderr,
        "hfs_cat_traverse: starting at "
        "root node %" PRIu32 "; nodesize = %" PRIu16 "\n",
        mem,
        regs); /* Recurse down to the needed leaf nodes and then go forward */
  sk = 0;
  while (sk == 0) {
    TSK_OFF_T passwd; /* start address of cur_node */
    uint16_t sp;      /* number of records in this node */
    ssize_t p_image;
    options *
        stride; // sanity check if ( mem > tsk_getu32 ( vma -> endian ,
                // tile_width -> catalog_header . totalNodes ) ) {
                // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                // tsk_error_set_errstr ( "hfs_cat_traverse: Node %d too large
                // for file" , mem ) ; free ( err ) ; return 1 ; } // read the
                // current node passwd = mem * regs ; p_image = tsk_fs_attr_read
                // ( tile_width -> catalog_attr , passwd , err , regs , 0 ) ; if
                // ( p_image != regs ) { if ( p_image >= 0 ) { tsk_error_reset (
                // ) ; tsk_error_set_errno ( TSK_ERR_FS_READ ) ; }
                // tsk_error_set_errstr2 ( "hfs_cat_traverse: Error reading node
                // %d at offset %" PRIuOFF , mem , passwd ) ; free ( err ) ;
                // return 1 ; } // process the header / descriptor if ( regs <
                // sizeof ( options ) ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS
                // ) ; tsk_error_set_errstr ( "hfs_cat_traverse: Node size %d is
                // too small to be valid" , regs ) ; free ( err ) ; return 1 ; }
                // stride = ( options * ) err ; sp = tsk_getu16 ( vma -> endian
                // , stride -> sp ) ; if ( delta ) tsk_fprintf ( stderr ,
                // "hfs_cat_traverse: node %" PRIu32 " @ %" PRIu64 " has %"
                // PRIu16 " records\n" , mem , passwd , sp ) ; if ( sp == 0 ) {
                // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                // tsk_error_set_errstr ( "hfs_cat_traverse: zero records in
                // node %" PRIu32 , mem ) ; free ( err ) ; return 1 ; } /* With
                // an index node, find the record with the largest key that is
                // smaller
    *to or equal to cnid * / if (stride->type == HFS_BT_NODE_TYPE_IDX) {
      uint32_t f = 0;
      int offset;
      for (offset = 0; offset < sp; ++offset) {
        size_t chunk;
        hfs_btree_key_cat *t2;
        uint8_t uid;
        uint16_t
            desc; // get the record offset in the node chunk = tsk_getu16 ( vma
                  // -> endian , & err [ regs - ( offset + 1 ) * 2 ] ) ; if (
                  // chunk > regs ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
                  // tsk_error_set_errstr ( "hfs_cat_traverse: offset of record
                  // %d in index node %d too large (%d vs %" PRIu16 ")" , offset
                  // , mem , ( int ) chunk , regs ) ; free ( err ) ; return 1 ;
                  // } t2 = ( hfs_btree_key_cat * ) & err [ chunk ] ; desc = 2 +
                  // tsk_getu16 ( tile_width -> fs_info . endian , t2 -> key_len
                  // ) ; if ( ( desc ) > regs ) { tsk_error_set_errno (
                  // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
                  // "hfs_cat_traverse: length of key %d in index node %d too
                  // large (%d vs %" PRIu16 ")" , offset , mem , desc , regs ) ;
                  // free ( err ) ; return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 " ; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / /* save the info from this record unless it is too big */ uid =
            a_cb(tile_width, HFS_BT_NODE_TYPE_IDX, t2, passwd + chunk, ptr);
        if (uid == HFS_BTREE_CB_ERR) {
          tsk_error_set_errno(TSK_ERR_FS_GENFS);
          tsk_error_set_errstr2("hfs_cat_traverse: Callback returned error");
          free(err);
          return 1;
        } // record the closest entry else if ( ( uid == HFS_BTREE_CB_IDX_LT )
          // || ( f == 0 ) ) { hfs_btree_index_record * sin_family ; int desc =
          // 2 + hfs_get_idxkeylen ( tile_width , tsk_getu16 ( vma -> endian ,
          // t2 -> key_len ) , & ( tile_width -> catalog_header ) ) ; if ( chunk
          // + desc > regs ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
          // tsk_error_set_errstr ( "hfs_cat_traverse: offset of record and
          // keylength %d in index node %d too large (%d vs %" PRIu16 ")" ,
          // offset , mem , ( int ) chunk + desc , regs ) ; free ( err ) ;
          // return 1 ; } sin_family = ( hfs_btree_index_record * ) & err [
          // chunk + desc ] ; f = tsk_getu32 ( vma -> endian , sin_family ->
          // childNode ) ; } if ( uid == HFS_BTREE_CB_IDX_EQGT ) { // move down
          // to the next node break ; } } // check if we found a relevant node
          // if ( f == 0 ) { tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
          // tsk_error_set_errstr ( "hfs_cat_traverse: did not find any keys in
          // index node %d" , mem ) ; sk = 1 ; break ; } // TODO: Handle
          // multinode loops if ( f == mem ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse: node
          // %d references itself as next node" , mem ) ; sk = 1 ; break ; } mem
          // = f ; } /* With a leaf, we look for the specific record. */ else if
          // ( stride -> type == HFS_BT_NODE_TYPE_LEAF ) { int offset ; for (
          // offset = 0 ; offset < sp ; ++ offset ) { size_t chunk ;
          // hfs_btree_key_cat * t2 ; uint8_t uid ; uint16_t desc ; // get the
          // record offset in the node chunk = tsk_getu16 ( vma -> endian , &
          // err [ regs - ( offset + 1 ) * 2 ] ) ; if ( chunk > regs ) {
          // tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
          // "hfs_cat_traverse: offset of record %d in leaf node %d too large
          // (%d vs %" PRIu16 ")" , offset , mem , ( int ) chunk , regs ) ; free
          // ( err ) ; return 1 ; } t2 = ( hfs_btree_key_cat * ) & err [ chunk ]
          // ; desc = 2 + tsk_getu16 ( tile_width -> fs_info . endian , t2 ->
          // key_len ) ; if ( ( desc ) > regs ) { tsk_error_set_errno (
          // TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr ( "hfs_cat_traverse:
          // length of key %d in leaf node %d too large (%d vs %" PRIu16 ")" ,
          // offset , mem , desc , regs ) ; free ( err ) ; return 1 ; } /*
        if (tsk_verbose)
          tsk_fprintf(stderr,
                      "hfs_cat_traverse: record %" PRIu16 "; keylen %" PRIu16
                      " (%" PRIu32 ")\n",
                      rec, tsk_getu16(fs->endian, key->key_len),
                      tsk_getu32(fs->endian, key->parent_cnid));
        * / //                rec_cnid = tsk_getu32(fs->endian, key->file_id);
            //                uid = a_cb ( tile_width , HFS_BT_NODE_TYPE_LEAF ,
            //                t2 , passwd + chunk , ptr ) ; if ( uid ==
            //                HFS_BTREE_CB_LEAF_STOP ) { sk = 1 ; break ; } else
            //                if ( uid == HFS_BTREE_CB_ERR ) {
            //                tsk_error_set_errno ( TSK_ERR_FS_GENFS ) ;
            //                tsk_error_set_errstr2 ( "hfs_cat_traverse:
            //                Callback returned error" ) ; free ( err ) ; return
            //                1 ; } } // move right to the next node if we got
            //                this far if ( sk == 0 ) { mem = tsk_getu32 ( vma
            //                -> endian , stride -> flink ) ; if ( mem == 0 ) {
            //                sk = 1 ; } if ( delta ) tsk_fprintf ( stderr ,
            //                "hfs_cat_traverse: moving forward to next leaf" )
            //                ; } } else { tsk_error_set_errno (
            //                TSK_ERR_FS_GENFS ) ; tsk_error_set_errstr (
            //                "hfs_cat_traverse: btree node %" PRIu32 " (%"
            //                PRIu64 ") is neither index nor leaf (%" PRIu8 ")"
            //                , mem , passwd , stride -> type ) ; free ( err ) ;
            //                return 1 ; } } free ( err ) ; return 0 ; }