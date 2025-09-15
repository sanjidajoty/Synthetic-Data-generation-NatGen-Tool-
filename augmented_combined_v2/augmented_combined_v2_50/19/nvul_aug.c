ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *r, uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool ppos ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(r) = 1;
  GC_TYPE_INFO(r) = IS_ARRAY;
  r->u.flags = (ppos ? HASH_FLAG_PERSISTENT : 0) | HASH_FLAG_APPLY_PROTECTION |
               HASH_FLAG_STATIC_KEYS;
  r->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(r, &uninitialized_bucket);
  r->nNumUsed = 0;
  r->nNumOfElements = 0;
  r->nInternalPointer = HT_INVALID_IDX;
  r->nNextFreeElement = 0;
  r->pDestructor = pDestructor;
  r->nTableSize = zend_hash_check_size(nSize);
}