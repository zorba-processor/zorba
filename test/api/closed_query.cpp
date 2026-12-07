/*
 * Copyright 2006-2016 zorba.io
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// A call on a closed query raises ZAPI0006 (XQuery already closed), also when
// the query has the default diagnostic handler, which close() destroys.

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>

#include <zorba/iterator.h>
#include <zorba/module_info.h>
#include <zorba/store_manager.h>
#include <zorba/xquery.h>
#include <zorba/zorba.h>
#include <zorba/zorba_exception.h>

using namespace zorba;

namespace {

int theFailures = 0;

void expect_closed(const std::string& aCall,
                   const std::function<void()>& aBody)
{
  std::string error = "none";
  try
  {
    aBody();
  }
  catch (ZorbaException const& e)
  {
    error = e.diagnostic().qname().localname();
  }
  if (error != "ZAPI0006")
  {
    std::cerr << "FAILED: " << aCall << ": error '" << error << "'"
              << std::endl;
    ++theFailures;
  }
}

} // namespace


int
closed_query(int, char*[])
{
  void* store = StoreManager::getStore();
  Zorba* z = Zorba::getInstance(store);

  try
  {
    XQuery_t q = z->compileQuery("1 to 3");
    q->close();

    std::ostringstream out;
    expect_closed("compile", [&]() { q->compile("1"); });
    expect_closed("execute(ostream)", [&]() { q->execute(out); });
    expect_closed("execute()", [&]() { q->execute(); });
    expect_closed("iterator", [&]() { q->iterator(); });
    expect_closed("getDynamicContext", [&]() { q->getDynamicContext(); });
    expect_closed("getStaticContext", [&]() { q->getStaticContext(); });
    expect_closed("isUpdating", [&]() { q->isUpdating(); });
    expect_closed("isSequential", [&]() { q->isSequential(); });
    expect_closed("clone", [&]() { q->clone(); });
    expect_closed("saveExecutionPlan", [&]() { q->saveExecutionPlan(out); });
    expect_closed("printPlan", [&]() { q->printPlan(out); });
    expect_closed("getExternalVariables", [&]()
    {
      Iterator_t vars;
      q->getExternalVariables(vars);
    });
    expect_closed("parse", [&]()
    {
      std::istringstream in("1");
      ModuleInfo_t info;
      q->parse(in, info);
    });
  }
  catch (std::exception const& e)
  {
    std::cerr << "FAILED: exception: " << e.what() << std::endl;
    ++theFailures;
  }

  z->shutdown();
  StoreManager::shutdownStore(store);
  return theFailures == 0 ? 0 : 1;
}
