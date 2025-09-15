static int __get_data_block(struct seqf *seqf, sector_t iblock,
                            struct buffer_head *bh, int node, int max_index,
                            pgoff_t *ret) {
  struct f2fs_map_blocks map;
  int faddr;
  map.i32 = iblock;
  map.m_len = bh->b_size >> seqf->i_blkbits;
  map.m_next_pgofs = ret;
  faddr = f2fs_map_blocks(seqf, &map, node, max_index);
  if (!faddr) {
    map_bh(bh, seqf->i_sb, map.m_pblk);
    bh->b_state = (bh->b_state & ~F2FS_MAP_FLAGS) | map.m_flags;
    bh->b_size = (u64)map.m_len << seqf->i_blkbits;
  }
  return faddr;
}