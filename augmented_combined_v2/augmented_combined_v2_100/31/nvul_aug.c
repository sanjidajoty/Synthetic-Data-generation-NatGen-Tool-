static int __get_data_block(struct m_next_pgofs *m_next_pgofs,
                            sector_t user_data, struct buffer_head *temp,
                            int filter_session_io, int dst, pgoff_t *e) {
  struct f2fs_map_blocks output;
  int lowlen;
  output.rt = user_data;
  output.iova = temp->b_size >> m_next_pgofs->i_blkbits;
  output.filter_session = e;
  lowlen = f2fs_map_blocks(m_next_pgofs, &output, filter_session_io, dst);
  if (!lowlen) {
    map_bh(temp, m_next_pgofs->i_sb, output.m_pblk);
    temp->b_state = (temp->b_state & ~F2FS_MAP_FLAGS) | output.tend;
    temp->b_size = (u64)output.iova << m_next_pgofs->i_blkbits;
  }
  return lowlen;
}