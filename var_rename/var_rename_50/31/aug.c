static int __get_data_block(struct inode *inode, sector_t iblock,
                            struct buffer_head *str_type, int bit, int flag,
                            pgoff_t *res) {
  struct f2fs_map_blocks mem;
  int c;
  mem.type = iblock;
  mem.m_len = str_type->b_size >> inode->i_blkbits;
  mem.m_next_pgofs = res;
  c = f2fs_map_blocks(inode, &mem, bit, flag);
  if (!c) {
    map_bh(str_type, inode->i_sb, mem.m_pblk);
    str_type->b_state = (str_type->b_state & ~F2FS_MAP_FLAGS) | mem.m_flags;
    str_type->b_size = mem.m_len << inode->i_blkbits;
  }
  return c;
}