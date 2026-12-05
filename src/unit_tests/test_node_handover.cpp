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

// init(store::Item_t&) of the children and attributes iterators takes over the
// caller's reference: the handle is left null and the node and tree counts do
// not change, also when the iterator already holds that node. close() releases
// the reference. init() of a node that is not an element (or document) throws.
#include <iostream>

#include <zorba/iterator.h>
#include <zorba/store_manager.h>
#include <zorba/zorba.h>
#include <zorba/zorba_exception.h>

#include "api/unmarshaller.h"
#include "store/api/item.h"
#include "store/naive/node_items.h"
#include "store/naive/node_iterators.h"

using namespace std;

namespace zorba {
namespace UnitTests {

namespace {

int failures;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      cerr << __FILE__ << ':' << __LINE__ << ": check failed: "         \
           << #cond << endl;                                            \
      ++failures;                                                       \
    }                                                                   \
  } while (0)


struct Counts
{
  long node;
  long tree;

  explicit Counts(store::Item* item)
    : node(item->getRefCount()),
      tree(static_cast<simplestore::XmlNode*>(item)->getTree()->getRefCount())
  {
  }

  bool operator==(const Counts& other) const
  {
    return node == other.node && tree == other.tree;
  }
};


template <class Iter>
void check_handover(store::Item* parent, csize numItems)
{
  Counts const before(parent);
  {
    Iter it;

    store::Item_t handle = parent;
    Counts const held(parent);
    CHECK(held.node == before.node + 1 && held.tree == before.tree + 1);

    it.init(handle);
    CHECK(handle == NULL);
    CHECK(Counts(parent) == held);

    it.open();
    csize n = 0;
    while (it.next() != NULL)
      ++n;
    CHECK(n == numItems);

    // The iterator holds parent already: the second reference is dropped.
    handle = parent;
    it.init(handle);
    CHECK(handle == NULL);
    CHECK(Counts(parent) == held);

    it.close();
    CHECK(Counts(parent) == before);

    handle = parent;
    it.init(handle);
  }
  CHECK(Counts(parent) == before);
}


template <class Iter>
void check_rejects(store::Item* node)
{
  Counts const before(node);
  bool thrown = false;
  try
  {
    Iter it;
    store::Item_t handle = node;
    it.init(handle);
  }
  catch (ZorbaException const&)
  {
    thrown = true;
  }
  CHECK(thrown);
  CHECK(Counts(node) == before);
}

} // namespace


int test_node_handover(int, char*[])
{
  failures = 0;

  Zorba* const z = Zorba::getInstance(StoreManager::getStore());
  XQuery_t q = z->compileQuery("<a x='1' y='2'><b/>text<c/></a>");
  Iterator_t result = q->iterator();
  result->open();
  Item root;
  CHECK(result->next(root));
  result->close();

  store::Item* const a = Unmarshaller::getInternalItem(root);

  check_handover<simplestore::ChildrenIteratorImpl>(a, 3);
  check_handover<simplestore::ChildrenReverseIteratorImpl>(a, 3);
  check_handover<simplestore::AttributesIteratorImpl>(a, 2);

  store::Iterator_t children = a->getChildren();
  children->open();
  store::Item_t b, text;
  CHECK(children->next(b));
  CHECK(children->next(text));
  children->close();

  store::Iterator_t attrs = a->getAttributes();
  attrs->open();
  store::Item_t x;
  CHECK(attrs->next(x));
  attrs->close();

  if (text != NULL && x != NULL)
  {
    check_rejects<simplestore::ChildrenIteratorImpl>(text.getp());
    check_rejects<simplestore::ChildrenIteratorImpl>(x.getp());
    check_rejects<simplestore::AttributesIteratorImpl>(text.getp());
  }

  cout << (failures ? "FAILED" : "passed") << endl;
  return failures ? 1 : 0;
}

} // namespace UnitTests
} // namespace zorba
/* vim:set et sw=2 ts=2: */
