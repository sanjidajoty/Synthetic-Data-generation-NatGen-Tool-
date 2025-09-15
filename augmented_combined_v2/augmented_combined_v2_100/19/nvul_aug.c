ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *next_pgofs,
                                            uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool tend ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(next_pgofs) = 1;
  GC_TYPE_INFO(next_pgofs) = IS_ARRAY;
  next_pgofs->u.user_data = (tend ? HASH_FLAG_PERSISTENT : 0) |
                            HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  next_pgofs->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(next_pgofs, &uninitialized_bucket);
  next_pgofs->nNumUsed = 0;
  next_pgofs->nNumOfElements = 0;
  next_pgofs->nInternalPointer = HT_INVALID_IDX;
  next_pgofs->nNextFreeElement = 0;
  next_pgofs->pDestructor = pDestructor;
  next_pgofs->nTableSize = zend_hash_check_size(nSize);
}