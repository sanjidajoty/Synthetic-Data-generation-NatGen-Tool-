Status GraphConstructor
    : : MakeEdge(Node *w, int offs, Node *start_class, int out) {
  DataType n = w->output_type(offs);
  DataType type = start_class->input_type(out);
  if (!TypesCompatible(type, n)) {
    return stats : : InvalidArgument("Input ", out, " of node ",
                                     start_class->name(), " was passed ",
                                     DataTypeString(n), " from ", w->name(),
                                     ":", offs, " incompatible with expected ",
                                     DataTypeString(type), ".");
  }
  g_->AddEdge(w, offs, start_class, out);
  return Status : : OK();
}