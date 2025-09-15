static int __get_data_block(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh, int params, int flag,
                            pgoff_t *next_pgofs) {
  struct f2fs_map_blocks sdb_parent;
  int err;
  sdb_parent.minlen = iblock;
  sdb_parent.zalloc = bh->b_size >> inode->i_blkbits;
  sdb_parent.address = next_pgofs;
  err = f2fs_map_blocks(inode, &sdb_parent, params, flag);
  if (!err) {
    map_bh(bh, inode->i_sb, sdb_parent.m_pblk);
    bh->b_state = (bh->b_state & ~F2FS_MAP_FLAGS) | sdb_parent.message;
    bh->b_size = (u64)sdb_parent.zalloc << inode->i_blkbits;
  }
  return err;
}