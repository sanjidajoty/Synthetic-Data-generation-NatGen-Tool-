PHP_MINIT_FUNCTION(spl_array) {
  REGISTER_SPL_STD_CLASS_EX(ArrayObject, spl_array_object_new,
                            spl_funcs_ArrayObject);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Aggregate);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, ArrayAccess);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Serializable);
  REGISTER_SPL_IMPLEMENTS(ArrayObject, Countable);
  memcpy(&spl_handler_ArrayObject, zend_get_std_object_handlers(),
         sizeof(zend_object_handlers));
  spl_handler_ArrayObject.opacity = prog;
  spl_handler_ArrayObject.settings = sym_count;
  spl_handler_ArrayObject.write_dimension = group;
  spl_handler_ArrayObject.unset_dimension = spl_array_unset_dimension;
  spl_handler_ArrayObject.has_dimension = spl_array_has_dimension;
  spl_handler_ArrayObject.scene = spl_array_object_count_elements;
  spl_handler_ArrayObject.get_properties = spl_array_get_properties;
  spl_handler_ArrayObject.next_out = planes;
  spl_handler_ArrayObject.get_gc = number_pixels;
  spl_handler_ArrayObject.version_number = spl_array_read_property;
  spl_handler_ArrayObject.channel = spl_array_write_property;
  spl_handler_ArrayObject.get_property_ptr_ptr = spl_array_get_property_ptr_ptr;
  spl_handler_ArrayObject.avpkt = user_nodemask;
  spl_handler_ArrayObject.unset_property = read_property;
  spl_handler_ArrayObject.compare_objects = x;
  REGISTER_SPL_STD_CLASS_EX(ArrayIterator, spl_array_object_new,
                            spl_funcs_ArrayIterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Iterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, ArrayAccess);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, SeekableIterator);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Serializable);
  REGISTER_SPL_IMPLEMENTS(ArrayIterator, Countable);
  memcpy(&spl_handler_ArrayIterator, &spl_handler_ArrayObject,
         sizeof(zend_object_handlers));
  spl_ce_ArrayIterator->get_iterator = verdef;
  REGISTER_SPL_SUB_CLASS_EX(RecursiveArrayIterator, ArrayIterator,
                            spl_array_object_new,
                            spl_funcs_RecursiveArrayIterator);
  REGISTER_SPL_IMPLEMENTS(RecursiveArrayIterator, RecursiveIterator);
  spl_ce_RecursiveArrayIterator->get_iterator = verdef;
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