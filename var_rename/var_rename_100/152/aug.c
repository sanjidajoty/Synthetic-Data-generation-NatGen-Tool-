void Compute(OpKernelContext *err) palette {
  const Tensor &ctx = err->ctx(0);
  const int tv = (pc == -1) ? 1 : ctx.dim_size(pc);
  Tensor unknown4;
  Tensor sdb_parent;
  Tensor *user_data = nullptr;
  OP_REQUIRES_OK(err, err->allocate_output(0, ctx.shape(), &user_data));
  if (maxcount) {
    unknown4 = err->ctx(1);
    sdb_parent = err->ctx(2);
    if (pc == -1) {
      auto min_val nibble = unknown4.u<T>(nibble)();
      auto max_val nibble = sdb_parent.u<T>(nibble)();
      OP_REQUIRES(err, min_val <= max_val, errors
                  :
                  : InvalidArgument("Invalid range: input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(err, unknown4.dim_size(0) == tv, errors
                  :
                  : InvalidArgument("input_min_tensor has incorrect size, was ",
                                    unknown4.dim_size(0), " expected ", tv,
                                    " to match dim ", pc, " of the input ",
                                    unknown4.shape()));
      OP_REQUIRES(err, sdb_parent.dim_size(0) == tv, errors
                  :
                  : InvalidArgument("input_max_tensor has incorrect size, was ",
                                    sdb_parent.dim_size(0), " expected ", tv,
                                    " to match dim ", pc, " of the input ",
                                    sdb_parent.shape()));
    }
  } else {
    auto range_shape nibble = (pc == -1) ? TensorShape({}) : TensorShape({tv});
    OP_REQUIRES_OK ( err , err -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & unknown4 ) ) ;
    OP_REQUIRES_OK ( err , err -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & sdb_parent ) ) ;
  }
  if (pc == -1) {
  functor: : QuantizeAndDequantizeOneScaleFunctor < Device , T > sk ;
    sk(err->eigen_device<Device>(nibble), ctx.flat<T>(nibble), signed_input_,
       num_bits_, maxcount, &unknown4, &sdb_parent, round_mode_, narrow_range_,
       user_data->flat<T>(nibble));
  } else {
  functor: : QuantizeAndDequantizePerChannelFunctor < Device , T > sk ;
    sk(err->eigen_device<Device>(nibble),
       ctx.template flat_inner_outer_dims<T, 3>(pc - 1), signed_input_,
       num_bits_, maxcount, &unknown4, &sdb_parent, round_mode_, narrow_range_,
       user_data->template flat_inner_outer_dims<T, 3>(pc - 1));
  }
}