# Copyright 2006-2016 zorba.io
# 
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
# 
# http://www.apache.org/licenses/LICENSE-2.0
# 
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

SET(UNIT_TEST_SRCS
  instantiate_string.cpp
  memory_manager.cpp
  test_ato_.cpp
  test_base64.cpp
  test_base64_streambuf.cpp
  test_decimal_storage.cpp
  test_fs_util.cpp
  test_hashmaps.cpp
  test_hexbinary.cpp
  test_hexbinary_streambuf.cpp
  test_json_array_pul.cpp
  test_json_object_pul.cpp
  test_json_object.cpp
  test_json_parser.cpp
  test_mapm_threads.cpp
  test_mem_sizeof.cpp
  test_mmap_file.cpp
  test_node_edit_iterator.cpp
  test_node_handover.cpp
  test_node_packing.cpp
  test_node_swap.cpp
  test_float_equality.cpp
  test_numeric_hash.cpp
  test_numeric_items.cpp
  test_ordpath.cpp
  test_parameters.cpp
  test_profile_data.cpp
  test_root_type_names.cpp
  test_security_policy.cpp
  test_small_integers.cpp
  test_string.cpp
  test_temp_seq_iterator.cpp
  test_time.cpp
  test_time_parse.cpp
  test_uri.cpp
  test_utf8_streambuf.cpp
  test_uuid.cpp
  unit_tests.cpp
)

IF (ZORBA_CONTAINER_CHECKS)
  LIST (APPEND UNIT_TEST_SRCS
    test_container_checks.cpp)
ENDIF (ZORBA_CONTAINER_CHECKS)

IF (NOT ZORBA_NO_XMLSCHEMA)
  LIST (APPEND UNIT_TEST_SRCS
    test_xerces_utf8.cpp)
ENDIF (NOT ZORBA_NO_XMLSCHEMA)

IF (NOT ZORBA_NO_FULL_TEXT)
  LIST (APPEND UNIT_TEST_SRCS
    test_stemmer.cpp
    test_thesaurus.cpp
    test_tokenizer.cpp)
ENDIF (NOT ZORBA_NO_FULL_TEXT)

IF (NOT ZORBA_NO_ICU)
  LIST (APPEND UNIT_TEST_SRCS
    test_icu_streambuf.cpp)
ENDIF (NOT ZORBA_NO_ICU)

IF (NOT ZORBA_HAVE_UNIQUE_PTR)
  LIST (APPEND UNIT_TEST_SRCS
    test_unique_ptr.cpp)
ENDIF (NOT ZORBA_HAVE_UNIQUE_PTR)

IF (NOT ZORBA_HAVE_UNORDERED_MAP)
  LIST (APPEND UNIT_TEST_SRCS
    instantiate_unordered_map.cpp
    test_unordered_map.cpp)
ENDIF (NOT ZORBA_HAVE_UNORDERED_MAP)

IF (NOT ZORBA_HAVE_UNORDERED_SET)
  LIST (APPEND UNIT_TEST_SRCS
    test_unordered_set.cpp)
ENDIF (NOT ZORBA_HAVE_UNORDERED_SET)

# vim:set et sw=2 ts=2:
