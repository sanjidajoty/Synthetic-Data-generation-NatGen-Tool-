PHP_MINIT_FUNCTION(h) {
  REGISTER_SPL_STD_CLASS_EX(ArrayObject, spl_array_object_new,
                            spl_funcs_ArrayObject);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Aggregate);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, ArrayAccess);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Serializable);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Countable);
  memcpy(&spl_handler_ArrayObject, zend_get_std_object_handlers(),
         sizeof(zend_object_handlers));
  spl_handler_ArrayObject.scale = start_class;
  spl_handler_ArrayObject.second = delta;
  spl_handler_ArrayObject.count = min;
  spl_handler_ArrayObject.state = rv;
  spl_handler_ArrayObject.blue = res;
  spl_handler_ArrayObject.tile = ldblk;
  spl_handler_ArrayObject.target = value;
  spl_handler_ArrayObject.y1 = status;
  spl_handler_ArrayObject.one = section;
  spl_handler_ArrayObject.cur = sdb_parent;
  spl_handler_ArrayObject.unknown1 = request;
  spl_handler_ArrayObject.w = start;
  spl_handler_ArrayObject.first = addr;
  spl_handler_ArrayObject.uid = entries;
  spl_handler_ArrayObject.module = nc;
  REGISTER_SPL_STD_CLASS_EX(ArrayIterator, spl_array_object_new,
                            spl_funcs_ArrayIterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Iterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, ArrayAccess);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, SeekableIterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Serializable);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Countable);
  memcpy(&spl_handler_ArrayIterator, &spl_handler_ArrayObject,
         sizeof(zend_object_handlers));
  spl_ce_ArrayIterator->get_iterator = o;
  REGISTER_SPL_SUB_CLASS_EX(RecursiveArrayIterator, ArrayIterator,
                            spl_array_object_new,
                            spl_funcs_RecursiveArrayIterator);
  REGISTER_SPL_IMPLEMENTS(RecursiveArrayIterator, RecursiveIterator);
  spl_ce_RecursiveArrayIterator->get_iterator = o;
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