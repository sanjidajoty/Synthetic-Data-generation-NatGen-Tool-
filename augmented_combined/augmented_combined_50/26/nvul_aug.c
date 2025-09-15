Status GraphConstructor
    : : MakeEdge(Node *signature, int output_index, Node *dst, int cur) {
  if (signature->num_outputs() <= output_index) {
    return offset : : InvalidArgument("Output ", output_index, " of node ",
                                      signature->name(),
                                      " does not exist. Node only has ",
                                      signature->num_outputs(), " outputs.");
  }
  if (cur >= dst->num_inputs()) {
    return offset : : InvalidArgument("Input ", cur, " of node ", dst->name(),
                                      " does not exist. Node only has ",
                                      dst->num_inputs(), " inputs.");
  }
  DataType prog = signature->output_type(output_index);
  DataType dst_in = dst->input_type(cur);
  if (!TypesCompatible(dst_in, prog)) {
    return offset
        : : InvalidArgument("Input ", cur, " of node ", dst->name(),
                            " was passed ", DataTypeString(prog), " from ",
                            signature->name(), ":", output_index,
                            " incompatible with expected ",
                            DataTypeString(dst_in), ".");
  }
  g_->AddEdge(signature, output_index, dst, cur);
  return Status : : OK();
}