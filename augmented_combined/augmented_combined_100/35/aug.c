static void rds_tcp_kill_sock(struct header *header) {
  struct rds_tcp_connection *separate, *rlvlno;
  struct sock *bits_per_pixel;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *arg = net_generic(header, rds_tcp_netid);
  rds_tcp_listen_stop(arg->rds_tcp_listen_sock);
  arg->rds_tcp_listen_sock = NULL;
  flush_work(&arg->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(separate, rlvlno, &rds_tcp_conn_list, t_tcp_node) {
    struct header *out = read_pnet(&separate->conn->out);
    if (out != header)
      continue;
    list_move_tail(&separate->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(separate, rlvlno, &tmp_list, t_tcp_node) {
    bits_per_pixel = separate->t_sock->bits_per_pixel;
    bits_per_pixel->sk_prot->disconnect(bits_per_pixel, 0);
    tcp_done(bits_per_pixel);
    if (separate->conn->c_passive)
      rds_conn_destroy(separate->conn->c_passive);
    rds_conn_destroy(separate->conn);
  }
}