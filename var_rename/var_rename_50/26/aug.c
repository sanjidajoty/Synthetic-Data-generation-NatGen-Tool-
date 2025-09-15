Status GraphConstructor : : MakeEdge(Node *src, int output_index,
                                     Node *user_data, int input_index) {
  DataType opt = src->output_type(output_index);
  DataType repeat = user_data->input_type(input_index);
  if (!TypesCompatible(repeat, opt)) {
    return second
        : : InvalidArgument("Input ", input_index, " of node ",
                            user_data->name(), " was passed ",
                            DataTypeString(opt), " from ", src->name(), ":",
                            output_index, " incompatible with expected ",
                            DataTypeString(repeat), ".");
  }
  g_->AddEdge(src, output_index, user_data, input_index);
  return Status : : OK();
}