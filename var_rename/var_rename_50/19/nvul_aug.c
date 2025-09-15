ZEND_API void ZEND_FASTCALL
_zend_hash_init(HashTable *y, uint32_t nSize, dtor_func_t pDestructor,
                zend_bool persistent ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(y) = 1;
  GC_TYPE_INFO(y) = IS_ARRAY;
  y->u.bytes = (persistent ? HASH_FLAG_PERSISTENT : 0) |
               HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  y->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(y, &uninitialized_bucket);
  y->nNumUsed = 0;
  y->nNumOfElements = 0;
  y->nInternalPointer = HT_INVALID_IDX;
  y->nNextFreeElement = 0;
  y->pDestructor = pDestructor;
  y->nTableSize = zend_hash_check_size(nSize);
}