Status GraphConstructor
    : : MakeEdge(Node *src, int substream, Node *idx, int input_index) {
  if (substream >= src->num_outputs()) {
    return msg
        : : InvalidArgument("Output ", substream, " of node ", src->name(),
                            " does not exist. Node only has ",
                            src->num_outputs(), " outputs.");
  }
  if (input_index >= idx->num_inputs()) {
    return msg
        : : InvalidArgument("Input ", input_index, " of node ", idx->name(),
                            " does not exist. Node only has ",
                            idx->num_inputs(), " inputs.");
  }
  DataType entry = src->output_type(substream);
  DataType dst_in = idx->input_type(input_index);
  if (!TypesCompatible(dst_in, entry)) {
    return msg
        : : InvalidArgument(
                "Input ", input_index, " of node ", idx->name(), " was passed ",
                DataTypeString(entry), " from ", src->name(), ":", substream,
                " incompatible with expected ", DataTypeString(dst_in), ".");
  }
  g_->AddEdge(src, substream, idx, input_index);
  return Status : : OK();
}