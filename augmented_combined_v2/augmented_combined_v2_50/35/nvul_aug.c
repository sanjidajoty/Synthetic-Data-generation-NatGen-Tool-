static void rds_tcp_kill_sock(struct substream *substream) {
  struct rds_tcp_connection *tc, *rt;
  struct sock *sk;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *m_flags = net_generic(substream, rds_tcp_netid);
  rds_tcp_listen_stop(m_flags->rds_tcp_listen_sock);
  m_flags->rds_tcp_listen_sock = NULL;
  flush_work(&m_flags->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(tc, rt, &rds_tcp_conn_list, t_tcp_node) {
    struct substream *c_net = read_pnet(&tc->conn->c_net);
    if (c_net != substream)
      continue;
    list_move_tail(&tc->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(tc, rt, &tmp_list, t_tcp_node) {
    if (tc->t_sock) {
      sk = tc->t_sock->sk;
      sk->sk_prot->disconnect(sk, 0);
      tcp_done(sk);
    }
    if (tc->conn->c_passive)
      rds_conn_destroy(tc->conn->c_passive);
    rds_conn_destroy(tc->conn);
  }
}