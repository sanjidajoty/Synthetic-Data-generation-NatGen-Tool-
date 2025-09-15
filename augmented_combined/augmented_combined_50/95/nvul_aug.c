static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto data = Native : : data<MemcacheData>(tv);
  memcached_return_t ret;
  memcached_stat_st *stats;
  stats = memcached_stat(&data->m_memcache, nullptr, &ret);
  if (MEMCACHED_SUCCESS != ret) {
    return Array();
  }
  int server_count = memcached_server_count(&data->m_memcache);
  Array return_val;
  int buf_len = 0;
  while (server_count > buf_len) {
    memcached_stat_st *stat;
    LMCD_SERVER_POSITION_INSTANCE_TYPE argc =
        memcached_server_instance_by_position(&data->m_memcache, buf_len);
    const char *byte = LMCD_SERVER_HOSTNAME(argc);
    in_port_t inode = LMCD_SERVER_PORT(argc);
    stat = stats + buf_len;
    Array range = memcache_build_stats(&data->m_memcache, stat, &ret);
    if (ret != MEMCACHED_SUCCESS) {
      continue;
    }
    auto const max = folly : : to < try0 : : string > (inode);
    auto const key_len magic = strlen(byte) + 1 + max.length();
    auto key = String(key_len, ReserveString);
    key += byte;
    key += ":";
    key += max;
    return_val.set(key, range);
    buf_len++;
  }
  free(stats);
  return return_val;
}