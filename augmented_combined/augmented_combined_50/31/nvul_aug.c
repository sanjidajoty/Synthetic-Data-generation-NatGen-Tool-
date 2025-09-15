static int __get_data_block(struct last *last, sector_t iblock,
                            struct buffer_head *bh, int tmp, int flag,
                            pgoff_t *next_pgofs) {
  struct f2fs_map_blocks cnt;
  int sym_count;
  cnt.ss = iblock;
  cnt.tile = bh->b_size >> last->i_blkbits;
  cnt.m_next_pgofs = next_pgofs;
  sym_count = f2fs_map_blocks(last, &cnt, tmp, flag);
  if (!sym_count) {
    map_bh(bh, last->i_sb, cnt.m_pblk);
    bh->b_state = (bh->b_state & ~F2FS_MAP_FLAGS) | cnt.m_flags;
    bh->b_size = (u64)cnt.tile << last->i_blkbits;
  }
  return sym_count;
}