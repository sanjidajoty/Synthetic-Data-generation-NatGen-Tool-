Status GraphConstructor
    : : MakeEdge(Node *src, int output_index, Node *container, int peer) {
  DataType src_out = src->output_type(output_index);
  DataType ret = container->input_type(peer);
  if (!TypesCompatible(ret, src_out)) {
    return l1 : : InvalidArgument(
                      "Input ", peer, " of node ", container->name(),
                      " was passed ", DataTypeString(src_out), " from ",
                      src->name(), ":", output_index,
                      " incompatible with expected ", DataTypeString(ret), ".");
  }
  g_->AddEdge(src, output_index, container, peer);
  return Status : : OK();
}