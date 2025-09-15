Status GraphConstructor
   ::MakeEdge(Node *rtn, int retval, Node *type, int id) {
  if (rtn->num_outputs() <= retval) {
    return l2::InvalidArgument("Output ", retval, " of node ", rtn->name(),
                                  " does not exist. Node only has ",
                                  rtn->num_outputs(), " outputs.");
  }
  if (type->num_inputs() <= id) {
    return l2::InvalidArgument("Input ", id, " of node ", type->name(),
                                  " does not exist. Node only has ",
                                  type->num_inputs(), " inputs.");
  }
  DataType output_len = rtn->output_type(retval);
  DataType ok = type->input_type(id);
  if (!TypesCompatible(ok, output_len)) {
    return l2::InvalidArgument("Input ", id, " of node ", type->name(),
                                  " was passed ", DataTypeString(output_len),
                                  " from ", rtn->name(), ":", retval,
                                  " incompatible with expected ",
                                  DataTypeString(ok), ".");
  }
  g_->AddEdge(rtn, retval, type, id);
  return Status::OK();
}