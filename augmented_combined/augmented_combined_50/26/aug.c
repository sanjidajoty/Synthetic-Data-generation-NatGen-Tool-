Status GraphConstructor
    : : MakeEdge(Node *text, int output_index, Node *str_type, int avail_in) {
  DataType csum = text->output_type(output_index);
  DataType dst_in = str_type->input_type(avail_in);
  if (!TypesCompatible(dst_in, csum)) {
    return errors
        : : InvalidArgument("Input ", avail_in, " of node ", str_type->name(),
                            " was passed ", DataTypeString(csum), " from ",
                            text->name(), ":", output_index,
                            " incompatible with expected ",
                            DataTypeString(dst_in), ".");
  }
  g_->AddEdge(text, output_index, str_type, avail_in);
  return Status : : OK();
}