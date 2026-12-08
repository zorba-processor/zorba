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

ADD_DEFINITIONS(-DZORBA_HTTP_TEST_SERVER_DEFAULT="${ZORBA_HTTP_TEST_SERVER}")

# schema_utf8 and xml_input_encoding (parse options) need XML Schema support
# (Xerces-C)
SET(SchemaTests)
IF (NOT ZORBA_NO_XMLSCHEMA)
  SET(SchemaTests schema_utf8.cpp xml_input_encoding.cpp)
ENDIF (NOT ZORBA_NO_XMLSCHEMA)

CREATE_TEST_SOURCELIST(APITests
  APITests.cpp
  itemfactory.cpp
  xmldatamanager.cpp
  jsondatamanager.cpp
  xquery.cpp
  test_static_context.cpp
  test_dynamic_context.cpp
  serializer.cpp
  annotations.cpp
  external_function_errors.cpp
  userdefined_uri_resolution.cpp
  validate.cpp
  security_policy.cpp
  secure_default.cpp
  xml_parser_security.cpp
  uri_access_security.cpp
  evaluation_limits.cpp
  recursion_limits.cpp
  window_memory.cpp
  timeout_bounds.cpp
  expr_depth_limit.cpp
  json_depth_limit.cpp
  xml_depth_limit.cpp
  module_security.cpp
  invoke_module_globals.cpp
  load_prolog_child_context.cpp
  load_prolog_failure.cpp
  load_prolog_overrides_api.cpp
  function_item_lifetime.cpp
  json_parse_members.cpp
  window_running_query.cpp
  iterator_after_close.cpp
  closed_query.cpp
  file_write_checks.cpp
  itemfactory_empty_items.cpp
  host_date_time.cpp
  environment_variables.cpp
  sequential_profile.cpp
  index_maintenance_queries.cpp
  ${SchemaTests}
)

# add the executable
ZORBA_GENERATE_EXE(APITests "${APITests}" "" "" "")

# remove the test driver source file
SET (TestsToRun ${APITests})
LIST (FILTER TestsToRun EXCLUDE REGEX "(^|/)APITests\\.cpp$")

MESSAGE(STATUS "Adding API tests for CTest")

# json_depth_limit runs case by case, so that each case reports its own result
LIST (FILTER TestsToRun EXCLUDE REGEX "(^|/)json_depth_limit\\.cpp$")
FOREACH (_c parse_arrays parse_objects parse_mixed parse_truncated
         ctor_arrays ctor_objects ctor_mixed ctor_function ctor_union
         serialize deep_equal flatten copy atomize hash item_size collection
         json_xml roundtrip jsound api update
         chain_serialize chain_copy chain_deep_equal chain_destroy
         chain_walkers chain_collection measure second_thread)
  ZORBA_ADD_TEST("test/api/json_depth_limit/${_c}" APITests json_depth_limit
    ${_c})
ENDFOREACH (_c)

# xml_depth_limit runs case by case, so that each case reports its own result
LIST (FILTER TestsToRun EXCLUDE REGEX "(^|/)xml_depth_limit\\.cpp$")
FOREACH (_c levels deep_load deep_construct deep_copy deep_update deep_validate
         deep_equal deep_serialize deep_string deep_result doc_uri second_thread
         namespaces measure)
  ZORBA_ADD_TEST("test/api/xml_depth_limit/${_c}" APITests xml_depth_limit
    ${_c})
ENDFOREACH (_c)

# itemfactory_empty_items runs case by case, so that a case that crashes
# reports itself
LIST (FILTER TestsToRun EXCLUDE REGEX "(^|/)itemfactory_empty_items\\.cpp$")
FOREACH (_c element_name attribute_name attribute_value attribute_list_name
         attribute_list_value assign_element assign_value assign_list_element
         assign_list_value json_object_name json_object_value json_array
         legal_arguments)
  ZORBA_ADD_TEST("test/api/itemfactory_empty_items/${_c}" APITests
    itemfactory_empty_items ${_c})
ENDFOREACH (_c)

# add all the ADD_TEST for each testing
FOREACH (test ${TestsToRun})
  GET_FILENAME_COMPONENT(TName ${test} NAME_WE)
  SET (TestName "test/api/${TName}")
  ZORBA_ADD_TEST(${TestName} APITests ${TName}
    "${CMAKE_BINARY_DIR}/TEST_URI_PATH")
ENDFOREACH(test)

# Schema import/validation with non-ASCII names must not depend on the process
# locale (the test also switches LC_CTYPE to a non-UTF-8 locale if available).
IF (NOT ZORBA_NO_XMLSCHEMA)
  SET_TESTS_PROPERTIES("test/api/schema_utf8" PROPERTIES
    ENVIRONMENT "LC_ALL=C;LANG=C")
ENDIF (NOT ZORBA_NO_XMLSCHEMA)

# Add importing schema for userdefined_uri_resolution test
DECLARE_ZORBA_SCHEMA(FILE import-hello.xsd
  URI http://www.zorba-xquery.com/import-hello TEST_ONLY)

EXPECTED_FAILURE(test/api/test_static_context 3118348)

IF (NOT ZORBA_FOR_ONE_THREAD_ONLY)
  ADD_SUBDIRECTORY(mt)
ENDIF (NOT ZORBA_FOR_ONE_THREAD_ONLY)
