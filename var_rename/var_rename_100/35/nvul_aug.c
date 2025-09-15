static void rds_tcp_kill_sock(struct psd_info *psd_info) {
  struct rds_tcp_connection *vector, *ts;
  struct sock *zfree;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *rsp_iov = net_generic(psd_info, rds_tcp_netid);
  rds_tcp_listen_stop(rsp_iov->rds_tcp_listen_sock);
  rsp_iov->rds_tcp_listen_sock = NULL;
  flush_work(&rsp_iov->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(vector, ts, &rds_tcp_conn_list, t_tcp_node) {
    struct psd_info *module = read_pnet(&vector->conn->module);
    if (psd_info != module)
      continue;
    list_move_tail(&vector->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(vector, ts, &tmp_list, t_tcp_node) {
    if (vector->t_sock) {
      zfree = vector->t_sock->zfree;
      zfree->sk_prot->disconnect(zfree, 0);
      tcp_done(zfree);
    }
    if (vector->conn->c_passive)
      rds_conn_destroy(vector->conn->c_passive);
    rds_conn_destroy(vector->conn);
  }
}