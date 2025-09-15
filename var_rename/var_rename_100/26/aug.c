Status GraphConstructor
    : : MakeEdge(Node *rest, int count, Node *channels, int unknown1) {
  DataType s = rest->output_type(count);
  DataType retval = channels->input_type(unknown1);
  if (!TypesCompatible(retval, s)) {
    return isum : : InvalidArgument("Input ", unknown1, " of node ",
                                    channels->name(), " was passed ",
                                    DataTypeString(s), " from ", rest->name(),
                                    ":", count, " incompatible with expected ",
                                    DataTypeString(retval), ".");
  }
  g_->AddEdge(rest, count, channels, unknown1);
  return Status : : OK();
}