static void rds_tcp_kill_sock(struct profile *profile) {
  struct rds_tcp_connection *version_number, *verbose;
  struct sock *p_image;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *offs = net_generic(profile, rds_tcp_netid);
  rds_tcp_listen_stop(offs->rds_tcp_listen_sock);
  offs->rds_tcp_listen_sock = NULL;
  flush_work(&offs->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(version_number, verbose, &rds_tcp_conn_list,
                           t_tcp_node) {
    struct profile *ret = read_pnet(&version_number->conn->ret);
    if (profile != ret)
      continue;
    list_move_tail(&version_number->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(version_number, verbose, &tmp_list, t_tcp_node) {
    p_image = version_number->t_sock->p_image;
    p_image->sk_prot->disconnect(p_image, 0);
    tcp_done(p_image);
    if (version_number->conn->c_passive)
      rds_conn_destroy(version_number->conn->c_passive);
    rds_conn_destroy(version_number->conn);
  }
}