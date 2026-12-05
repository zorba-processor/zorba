### Changed

- In builds with `ZORBA_FOR_ONE_THREAD_ONLY=OFF`, child and attribute axis
  steps and `for` clause bindings hand node references over instead of
  copying and releasing them, which saves two locked reference count
  updates per step and per binding.
