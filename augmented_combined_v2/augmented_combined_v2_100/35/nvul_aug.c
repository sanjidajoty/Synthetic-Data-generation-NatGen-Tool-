static void rds_tcp_kill_sock(struct net *net) {
  struct rds_tcp_connection *inet_opt, *klinux_errno;
  struct sock *flags;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *src_out = net_generic(net, rds_tcp_netid);
  rds_tcp_listen_stop(src_out->rds_tcp_listen_sock);
  src_out->rds_tcp_listen_sock = NULL;
  flush_work(&src_out->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(inet_opt, klinux_errno, &rds_tcp_conn_list,
                           t_tcp_node) {
    struct net *dev = read_pnet(&inet_opt->conn->dev);
    if (dev != net)
      continue;
    list_move_tail(&inet_opt->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(inet_opt, klinux_errno, &tmp_list, t_tcp_node) {
    if (inet_opt->t_sock) {
      flags = inet_opt->t_sock->flags;
      flags->sk_prot->disconnect(flags, 0);
      tcp_done(flags);
    }
    if (inet_opt->conn->c_passive)
      rds_conn_destroy(inet_opt->conn->c_passive);
    rds_conn_destroy(inet_opt->conn);
  }
}