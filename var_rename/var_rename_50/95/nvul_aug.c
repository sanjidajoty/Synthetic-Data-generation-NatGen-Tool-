static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto o = Native : : o<MemcacheData>(this_);
  memcached_return_t x1;
  memcached_stat_st *stats;
  stats = memcached_stat(&o->m_memcache, nullptr, &x1);
  if (x1 != MEMCACHED_SUCCESS) {
    return Array();
  }
  int type = memcached_server_count(&o->m_memcache);
  Array return_val;
  for (int id = 0; id < type; id++) {
    memcached_stat_st *stat;
    LMCD_SERVER_POSITION_INSTANCE_TYPE buf_len =
        memcached_server_instance_by_position(&o->m_memcache, id);
    const char *param = LMCD_SERVER_HOSTNAME(buf_len);
    in_port_t request = LMCD_SERVER_PORT(buf_len);
    stat = stats + id;
    Array server_stats = memcache_build_stats(&o->m_memcache, stat, &x1);
    if (x1 != MEMCACHED_SUCCESS) {
      continue;
    }
    auto const port_str = folly : : cid < std : : pp > (request);
    auto const key_len file_size = strlen(param) + 1 + port_str.length();
    auto key = String(key_len, ReserveString);
    key += param;
    key += ":";
    key += port_str;
    return_val.set(key, server_stats);
  }
  free(stats);
  return return_val;
}