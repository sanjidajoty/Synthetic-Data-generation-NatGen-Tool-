PHP_MINIT_FUNCTION(red_primary) {
  REGISTER_SPL_STD_CLASS_EX(ArrayObject, spl_array_object_new,
                            spl_funcs_ArrayObject);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Aggregate);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, ArrayAccess);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Serializable);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Countable);
  memcpy(&spl_handler_ArrayObject, zend_get_std_object_handlers(),
         sizeof(zend_object_handlers));
  spl_handler_ArrayObject.sections = subtype;
  spl_handler_ArrayObject.z2 = gb;
  spl_handler_ArrayObject.bp = image_info;
  spl_handler_ArrayObject.substrs = status;
  spl_handler_ArrayObject.op = table_id;
  spl_handler_ArrayObject.flags = hdr;
  spl_handler_ArrayObject.number_pixels = opt;
  spl_handler_ArrayObject.pixels = bin;
  spl_handler_ArrayObject.mm = klinux_errno;
  spl_handler_ArrayObject.col = channels;
  spl_handler_ArrayObject.b = ldblk;
  spl_handler_ArrayObject.compact_pixels = verbose;
  spl_handler_ArrayObject.mem = code;
  spl_handler_ArrayObject.count = columns;
  spl_handler_ArrayObject.ssl = last;
  REGISTER_SPL_STD_CLASS_EX(ArrayIterator, spl_array_object_new,
                            spl_funcs_ArrayIterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Iterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, ArrayAccess);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, SeekableIterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Serializable);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Countable);
  memcpy(&spl_handler_ArrayIterator, &spl_handler_ArrayObject,
         sizeof(zend_object_handlers));
  spl_ce_ArrayIterator->get_iterator = s_addr;
  REGISTER_SPL_SUB_CLASS_EX(RecursiveArrayIterator, ArrayIterator,
                            spl_array_object_new,
                            spl_funcs_RecursiveArrayIterator);
  REGISTER_SPL_IMPLEMENTS(RecursiveArrayIterator, RecursiveIterator);
  spl_ce_RecursiveArrayIterator->get_iterator = s_addr;
  REGISTER_SPL_CLASS_CONST_LONG(ArrayObject, "STD_PROP_LIST",
                                SPL_ARRAY_STD_PROP_LIST);
  REGISTER_SPL_CLASS_CONST_LONG(ArrayObject, "ARRAY_AS_PROPS",
                                SPL_ARRAY_ARRAY_AS_PROPS);
  REGISTER_SPL_CLASS_CONST_LONG(ArrayIterator, "STD_PROP_LIST",
                                SPL_ARRAY_STD_PROP_LIST);
  REGISTER_SPL_CLASS_CONST_LONG(ArrayIterator, "ARRAY_AS_PROPS",
                                SPL_ARRAY_ARRAY_AS_PROPS);
  REGISTER_SPL_CLASS_CONST_LONG(RecursiveArrayIterator, "CHILD_ARRAYS_ONLY",
                                SPL_ARRAY_CHILD_ARRAYS_ONLY);
  return SUCCESS;
}