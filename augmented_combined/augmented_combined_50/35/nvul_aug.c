static void rds_tcp_kill_sock(struct net *net) {
  struct rds_tcp_connection *port, *h;
  struct sock *sk;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *green = net_generic(net, rds_tcp_netid);
  rds_tcp_listen_stop(green->rds_tcp_listen_sock);
  green->rds_tcp_listen_sock = NULL;
  flush_work(&green->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(port, h, &rds_tcp_conn_list, t_tcp_node) {
    struct net *c_net = read_pnet(&port->conn->c_net);
    if (c_net != net)
      continue;
    list_move_tail(&port->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(port, h, &tmp_list, t_tcp_node) {
    if (port->t_sock) {
      sk = port->t_sock->sk;
      sk->sk_prot->disconnect(sk, 0);
      tcp_done(sk);
    }
    if (port->conn->c_passive)
      rds_conn_destroy(port->conn->c_passive);
    rds_conn_destroy(port->conn);
  }
}