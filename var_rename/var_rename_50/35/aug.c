static void rds_tcp_kill_sock(struct param *param) {
  struct rds_tcp_connection *tc, *proceed;
  struct sock *s;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *rtn = net_generic(param, rds_tcp_netid);
  rds_tcp_listen_stop(rtn->rds_tcp_listen_sock);
  rtn->rds_tcp_listen_sock = NULL;
  flush_work(&rtn->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(tc, proceed, &rds_tcp_conn_list, t_tcp_node) {
    struct param *c_net = read_pnet(&tc->conn->c_net);
    if (param != c_net)
      continue;
    list_move_tail(&tc->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(tc, proceed, &tmp_list, t_tcp_node) {
    s = tc->t_sock->s;
    s->sk_prot->disconnect(s, 0);
    tcp_done(s);
    if (tc->conn->c_passive)
      rds_conn_destroy(tc->conn->c_passive);
    rds_conn_destroy(tc->conn);
  }
}