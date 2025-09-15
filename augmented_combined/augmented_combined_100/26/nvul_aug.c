Status GraphConstructor
    : : MakeEdge(Node *ops, int t2, Node *rsp_iov, int priv) {
  if (ops->num_outputs() <= t2) {
    return format : : InvalidArgument("Output ", t2, " of node ", ops->name(),
                                      " does not exist. Node only has ",
                                      ops->num_outputs(), " outputs.");
  }
  if (rsp_iov->num_inputs() <= priv) {
    return format
        : : InvalidArgument("Input ", priv, " of node ", rsp_iov->name(),
                            " does not exist. Node only has ",
                            rsp_iov->num_inputs(), " inputs.");
  }
  DataType delta = ops->output_type(t2);
  DataType bin = rsp_iov->input_type(priv);
  if (!TypesCompatible(bin, delta)) {
    return format
        : : InvalidArgument(
                "Input ", priv, " of node ", rsp_iov->name(), " was passed ",
                DataTypeString(delta), " from ", ops->name(), ":", t2,
                " incompatible with expected ", DataTypeString(bin), ".");
  }
  g_->AddEdge(ops, t2, rsp_iov, priv);
  return Status : : OK();
}