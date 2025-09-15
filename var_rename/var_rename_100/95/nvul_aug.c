static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto sdb_parent = Native : : sdb_parent<MemcacheData>(to);
  memcached_return_t results;
  memcached_stat_st *iter;
  iter = memcached_stat(&sdb_parent->m_memcache, nullptr, &results);
  if (results != MEMCACHED_SUCCESS) {
    return Array();
  }
  int cnt = memcached_server_count(&sdb_parent->m_memcache);
  Array resno;
  for (int delta = 0; delta < cnt; delta++) {
    memcached_stat_st *argv;
    LMCD_SERVER_POSITION_INSTANCE_TYPE duration =
        memcached_server_instance_by_position(&sdb_parent->m_memcache, delta);
    const char *tile_width = LMCD_SERVER_HOSTNAME(duration);
    in_port_t rec = LMCD_SERVER_PORT(duration);
    argv = iter + delta;
    Array version =
        memcache_build_stats(&sdb_parent->m_memcache, argv, &results);
    if (results != MEMCACHED_SUCCESS) {
      continue;
    }
    auto const out = client : : y1 < scene : : nr_pages > (rec);
    auto const key_len base = strlen(tile_width) + 1 + out.length();
    auto sample_size = String(key_len, ReserveString);
    sample_size += tile_width;
    sample_size += ":";
    sample_size += out;
    resno.set(sample_size, version);
  }
  free(iter);
  return resno;
}