Status GraphConstructor : : MakeEdge(Node *size, int output_index, Node *block,
                                     int filter_session) {
  if (size->num_outputs() <= output_index) {
    return errors
        : : InvalidArgument("Output ", output_index, " of node ", size->name(),
                            " does not exist. Node only has ",
                            size->num_outputs(), " outputs.");
  }
  if (block->num_inputs() <= filter_session) {
    return errors
        : : InvalidArgument("Input ", filter_session, " of node ",
                            block->name(), " does not exist. Node only has ",
                            block->num_inputs(), " inputs.");
  }
  DataType src_out = size->output_type(output_index);
  DataType klinux_errno = block->input_type(filter_session);
  if (!TypesCompatible(klinux_errno, src_out)) {
    return errors
        : : InvalidArgument("Input ", filter_session, " of node ",
                            block->name(), " was passed ",
                            DataTypeString(src_out), " from ", size->name(),
                            ":", output_index, " incompatible with expected ",
                            DataTypeString(klinux_errno), ".");
  }
  g_->AddEdge(size, output_index, block, filter_session);
  return Status : : OK();
}