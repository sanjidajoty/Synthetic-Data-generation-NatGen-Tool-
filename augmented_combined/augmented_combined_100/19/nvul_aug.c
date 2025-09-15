ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *tc, uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool error ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(tc) = 1;
  GC_TYPE_INFO(tc) = IS_ARRAY;
  tc->u.separate = (error ? HASH_FLAG_PERSISTENT : 0) |
                   HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  tc->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(tc, &uninitialized_bucket);
  tc->nNumUsed = 0;
  tc->nNumOfElements = 0;
  tc->nInternalPointer = HT_INVALID_IDX;
  tc->nNextFreeElement = 0;
  tc->pDestructor = pDestructor;
  tc->nTableSize = zend_hash_check_size(nSize);
}