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

// XML parser hardening under the SecurityPolicy (include/zorba/security.h):
// external entities (XXE through a SYSTEM entity, a parameter entity and an
// external DTD subset) and entity expansion (billion laughs), for policies
// set on a StaticContext and on the Zorba instance.

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <libxml/globals.h>
#include <libxml/xmlerror.h>
#include <libxml/xmlversion.h>

#include <zorba/config.h>
#include <zorba/diagnostic_list.h>
#include <zorba/item.h>
#include <zorba/item_factory.h>
#include <zorba/item_sequence.h>
#include <zorba/iterator.h>
#include <zorba/security.h>
#include <zorba/static_context.h>
#include <zorba/store_manager.h>
#include <zorba/xmldatamanager.h>
#include <zorba/xquery_exception.h>
#include <zorba/xquery.h>
#include <zorba/zorba.h>
#include <zorba/zorba_exception.h>

using namespace zorba;
namespace sfs = std::filesystem;

namespace {

int theFailures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      std::cerr << __FILE__ << ":" << __LINE__ << ": check failed: "    \
                << #cond << std::endl;                                  \
      ++theFailures;                                                    \
    }                                                                   \
  } while (0)

const char SECRET[] = "SECRET-VALUE-7f3a";

// Files referenced by the test documents, in a fresh directory.
struct Files
{
  sfs::path dir;
  std::string secretURI;    // text file holding SECRET
  std::string entitiesURI;  // declares <!ENTITY e SECRET>
  std::string dtdURI;       // external DTD subset declaring r and e

  Files()
  {
    dir = sfs::temp_directory_path() /
      ("zorba-xml-parser-security-" + std::to_string(std::rand()) + "-" +
       std::to_string(std::chrono::steady_clock::now()
                        .time_since_epoch().count()));
    sfs::create_directories(dir);
    secretURI = write("secret.txt", SECRET);
    entitiesURI = write("entities.ent",
                        std::string("<!ENTITY e \"") + SECRET + "\">");
    dtdURI = write("ext.dtd",
                   std::string("<!ELEMENT r (#PCDATA)>\n<!ENTITY e \"") +
                   SECRET + "\">\n");
  }

  ~Files()
  {
    std::error_code ec;
    sfs::remove_all(dir, ec);
  }

  std::string write(const char* aName, const std::string& aContent) const
  {
    sfs::path const p = dir / aName;
    std::ofstream(p) << aContent;
    return "file://" + p.generic_string();
  }
};

std::string xxe_system(const Files& f)
{
  return "<?xml version=\"1.0\"?>\n"
         "<!DOCTYPE r [<!ENTITY xxe SYSTEM \"" + f.secretURI + "\">]>\n"
         "<r>&xxe;</r>";
}

[[maybe_unused]] std::string xxe_parameter(const Files& f)
{
  return "<?xml version=\"1.0\"?>\n"
         "<!DOCTYPE r [<!ENTITY % pe SYSTEM \"" + f.entitiesURI + "\"> %pe;]>\n"
         "<r>&e;</r>";
}

[[maybe_unused]] std::string xxe_external_dtd(const Files& f)
{
  return "<?xml version=\"1.0\"?>\n"
         "<!DOCTYPE r SYSTEM \"" + f.dtdURI + "\">\n"
         "<r>&e;</r>";
}

const char INTERNAL_ENTITY[] =
  "<?xml version=\"1.0\"?>\n"
  "<!DOCTYPE r [<!ENTITY g \"hello\">]>\n"
  "<r>&g;</r>";

std::string billion_laughs()
{
  std::string s = "<?xml version=\"1.0\"?>\n<!DOCTYPE lolz [\n"
                  "<!ENTITY lol0 \"lol\">\n";
  for (int i = 1; i < 10; ++i)
  {
    s += "<!ENTITY lol" + std::to_string(i) + " \"";
    for (int j = 0; j < 10; ++j)
      s += "&lol" + std::to_string(i - 1) + ";";
    s += "\">\n";
  }
  s += "]>\n<lolz>&lol9;</lolz>";
  return s;
}

struct Outcome
{
  bool ok = false;
  std::string value;     // string value of the result, if ok
  std::string code;      // local name of the error code, if not ok
  std::string message;   // error message, if not ok
  std::string dataURI;   // document of the error's data location, if any
};

std::ostream& operator<<(std::ostream& os, const Outcome& o)
{
  if (o.ok)
    return os << "ok: \"" << o.value << "\"";
  return os << o.code << ": " << o.message;
}

Outcome run(Zorba* z, StaticContext_t sctx, const char* aQuery,
            const char* aVar, const std::string& aValue)
{
  Outcome o;
  try
  {
    XQuery_t q = z->compileQuery(aQuery, sctx);
    q->getDynamicContext()->setVariable(
        aVar, z->getItemFactory()->createString(aValue));
    Iterator_t it = q->iterator();
    it->open();
    Item item;
    while (it->next(item))
      o.value += item.getStringValue().str();
    it->close();
    o.ok = true;
  }
  catch (ZorbaException const& e)
  {
    o.code = e.diagnostic().qname().localname();
    o.message = e.what();
    if (auto const* xe = dynamic_cast<XQueryException const*>(&e))
      if (xe->has_data())
        o.dataURI = xe->data_uri();
  }
  return o;
}

Outcome parse_xml(Zorba* z, StaticContext_t sctx, const std::string& aXml)
{
  return run(z, sctx,
             "declare variable $input as xs:string external;\n"
             "fn:parse-xml($input)/string()",
             "input", aXml);
}

// x:canonicalize builds a libxml2 tree with the default SAX2 handler, the
// parse path where parameter entities are processed (the store's SAX loader
// behind fn:parse-xml ignores them).
[[maybe_unused]] Outcome canonicalize(Zorba* z, StaticContext_t sctx,
                                      const std::string& aXml)
{
  return run(z, sctx,
             "import module namespace x = \"https://zorba-processor.github.io/zorba/modules/xml\";\n"
             "declare namespace opt = \"https://zorba-processor.github.io/zorba/modules/xml-options\";\n"
             "declare variable $input as xs:string external;\n"
             "x:canonicalize($input, <opt:options><opt:substitute-entities/>"
             "</opt:options>)",
             "input", aXml);
}

// x:parse with DTD validation builds the document from a libxml2 tree, not
// from SAX events (the store's DtdXmlLoader).
[[maybe_unused]] Outcome parse_dtd_valid(Zorba* z, StaticContext_t sctx,
                                         const std::string& aXml)
{
  return run(z, sctx,
             "import module namespace x = \"https://zorba-processor.github.io/zorba/modules/xml\";\n"
             "import schema namespace opt = "
             "\"https://zorba-processor.github.io/zorba/modules/xml-options\";\n"
             "declare variable $input as xs:string external;\n"
             "x:parse($input,<opt:options><opt:DTD-validate/></opt:options>)"
             "/string()",
             "input", aXml);
}

Outcome doc(Zorba* z, StaticContext_t sctx, const std::string& aURI)
{
  return run(z, sctx,
             "declare variable $uri as xs:string external;\n"
             "fn:doc($uri)/string()",
             "uri", aURI);
}

StaticContext_t context(Zorba* z, const SecurityPolicy& p)
{
  StaticContext_t sctx = z->createStaticContext();
  sctx->setSecurityPolicy(p);
  return sctx;
}

bool expanded(const Outcome& o, const char* aExpected)
{
  if (!o.ok || o.value.find(aExpected) == std::string::npos)
  {
    std::cerr << "  expected \"" << aExpected << "\", got " << o << std::endl;
    return false;
  }
  return true;
}

bool denied(const Outcome& o, const char* aCode, const std::string& aURI)
{
  if (o.ok || o.code != aCode ||
      o.message.find("URI access not allowed") == std::string::npos ||
      o.message.find(aURI) == std::string::npos ||
      o.message.find(SECRET) != std::string::npos)
  {
    std::cerr << "  expected " << aCode << " denial of " << aURI
              << ", got " << o << std::endl;
    return false;
  }
  return true;
}

// Before 5.0.0 the instance default is unrestricted(): external entities are
// expanded as they always were.
void test_unrestricted(Zorba* z, const Files& f)
{
  StaticContext_t sctx = context(z, SecurityPolicy::unrestricted());
  CHECK(expanded(parse_xml(z, sctx, xxe_system(f)), SECRET));
#ifndef ZORBA_NO_XMLSCHEMA
  CHECK(expanded(canonicalize(z, sctx, xxe_parameter(f)), SECRET));
  CHECK(expanded(canonicalize(z, sctx, xxe_system(f)), SECRET));
#endif
  CHECK(expanded(parse_xml(z, sctx, INTERNAL_ENTITY), "hello"));

  // The instance default is secure(): external entities are refused.
  StaticContext_t dflt = z->createStaticContext();
  CHECK(denied(parse_xml(z, dflt, xxe_system(f)), "FODC0006", f.secretURI));
}

void test_secure_context(Zorba* z, const Files& f)
{
  StaticContext_t sctx = context(z, SecurityPolicy::secure());

  CHECK(denied(parse_xml(z, sctx, xxe_system(f)), "FODC0006", f.secretURI));
#ifndef ZORBA_NO_XMLSCHEMA
  CHECK(denied(canonicalize(z, sctx, xxe_parameter(f)), "FOCZ0001",
               f.entitiesURI));
  CHECK(denied(canonicalize(z, sctx, xxe_system(f)), "FOCZ0001",
               f.secretURI));
#endif

  // Internal entities do not need any capability.
  CHECK(expanded(parse_xml(z, sctx, INTERNAL_ENTITY), "hello"));

  // A child context without a policy of its own inherits the denial.
  StaticContext_t child = sctx->createChildContext();
  CHECK(denied(parse_xml(z, child, xxe_system(f)), "FODC0006", f.secretURI));

  // fn:doc of a document with an XXE: reading the document needs FileRead;
  // its external entity also needs ExternalEntities.
  std::string const lDocURI = f.write("doc-with-xxe.xml", xxe_system(f));
  StaticContext_t readable = context(z, SecurityPolicy::secure()
      .allow(Capability::FileRead));
  CHECK(denied(doc(z, readable, lDocURI), "FODC0002", f.secretURI));
}

void test_allow_lists(Zorba* z, const Files& f)
{
  // ExternalEntities alone is not enough for file: entities.
  StaticContext_t noFile = context(z, SecurityPolicy::secure()
      .allow(Capability::ExternalEntities));
  CHECK(denied(parse_xml(z, noFile, xxe_system(f)), "FODC0006", f.secretURI));

  // FileRead restricted to the directory of the entity.
  StaticContext_t inDir = context(z, SecurityPolicy::secure()
      .allow(Capability::ExternalEntities)
      .allow(Capability::FileRead)
      .addReadPath(f.dir.string()));
  CHECK(expanded(parse_xml(z, inDir, xxe_system(f)), SECRET));
#ifndef ZORBA_NO_XMLSCHEMA
  CHECK(expanded(canonicalize(z, inDir, xxe_parameter(f)), SECRET));
#endif

  // FileRead restricted to another directory.
  StaticContext_t otherDir = context(z, SecurityPolicy::secure()
      .allow(Capability::ExternalEntities)
      .allow(Capability::FileRead)
      .addReadPath((f.dir / "elsewhere").string()));
  CHECK(denied(parse_xml(z, otherDir, xxe_system(f)), "FODC0006",
               f.secretURI));

  // FileRead without ExternalEntities.
  StaticContext_t noEntities = context(z, SecurityPolicy::secure()
      .allow(Capability::FileRead));
  CHECK(denied(parse_xml(z, noEntities, xxe_system(f)), "FODC0006",
               f.secretURI));
}

// fn:parse-xml resolves a relative system identifier against the static base
// URI, and the resolved URI is what the policy checks: the entity is expanded
// when the policy allows it and refused with zerr:ZXQP0029 naming the
// resolved URI otherwise, never silently dropped.
void test_relative_entity(Zorba* z, const Files& f)
{
  std::string const lDoc =
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE r [<!ENTITY xxe SYSTEM \"secret.txt\">]>\n"
    "<r>&xxe;</r>";
  std::string const lBase = "file://" + f.dir.generic_string() + "/";

  StaticContext_t open = context(z, SecurityPolicy::unrestricted());
  open->setBaseURI(lBase);
  CHECK(expanded(parse_xml(z, open, lDoc), SECRET));

  StaticContext_t inDir = context(z, SecurityPolicy::secure()
      .allow(Capability::ExternalEntities)
      .allow(Capability::FileRead)
      .addReadPath(f.dir.string()));
  inDir->setBaseURI(lBase);
  CHECK(expanded(parse_xml(z, inDir, lDoc), SECRET));

  StaticContext_t secure = context(z, SecurityPolicy::secure());
  secure->setBaseURI(lBase);
  CHECK(denied(parse_xml(z, secure, lDoc), "FODC0006", f.secretURI));

  StaticContext_t noFile = context(z, SecurityPolicy::secure()
      .allow(Capability::ExternalEntities));
  noFile->setBaseURI(lBase);
  CHECK(denied(parse_xml(z, noFile, lDoc), "FODC0006", f.secretURI));
}

void test_instance_default(Zorba* z, const Files& f)
{
  z->setSecurityPolicy(SecurityPolicy::secure());

  CHECK(denied(parse_xml(z, z->createStaticContext(), xxe_system(f)),
               "FODC0006", f.secretURI));

  XmlDataManager_t mgr = z->getXmlDataManager();
  {
    std::istringstream in(xxe_system(f));
    Outcome o;
    try
    {
      Item item = mgr->parseXML(in);
      o.ok = !item.isNull();
      if (o.ok)
        o.value = item.getStringValue().str();
    }
    catch (ZorbaException const& e)
    {
      o.code = e.diagnostic().qname().localname();
      o.message = e.what();
    }
    CHECK(denied(o, "FODC0006", f.secretURI));
  }

#ifndef ZORBA_NO_XMLSCHEMA
  // External DTD subset, loaded for DTD validation.
  for (int lSecure = 1; lSecure >= 0; --lSecure)
  {
    z->setSecurityPolicy(lSecure ? SecurityPolicy::secure()
                                 : SecurityPolicy::unrestricted());
    std::istringstream in(xxe_external_dtd(f));
    XmlDataManager::ParseOptions opts;
    opts.setDtdValidation(true);
    Outcome o;
    try
    {
      ItemSequence_t seq = mgr->parseXML(in, opts);
      Iterator_t it = seq->getIterator();
      it->open();
      Item item;
      while (it->next(item))
        o.value += item.getStringValue().str();
      it->close();
      o.ok = true;
    }
    catch (ZorbaException const& e)
    {
      o.code = e.diagnostic().qname().localname();
      o.message = e.what();
    }
    if (lSecure)
      CHECK(denied(o, "FODC0006", f.dtdURI));
    else
      CHECK(expanded(o, SECRET));
  }
#endif

  z->setSecurityPolicy(SecurityPolicy::unrestricted());
}

#ifndef ZORBA_NO_XMLSCHEMA
bool failed(const Outcome& o, const char* aCode)
{
  if (o.ok || o.code != aCode)
  {
    std::cerr << "  expected " << aCode << ", got " << o << std::endl;
    return false;
  }
  return true;
}

// With DTD validation, an entity reference in the content either gets the
// entity's replacement text or fails the parse; the text around it is never
// returned alone.
void test_dtd_entities(Zorba* z, const Files& f)
{
  auto const lDoc = [](const std::string& aDecl)
  {
    return "<?xml version=\"1.0\"?>\n"
           "<!DOCTYPE r [<!ELEMENT r (#PCDATA)>" + aDecl + "]>\n"
           "<r>[&e;]</r>";
  };
  std::string const lInternal = lDoc("<!ENTITY e \"hello\">");
  std::string const lExternal =
    lDoc("<!ENTITY e SYSTEM \"" + f.secretURI + "\">");
  std::string const lMissingURI =
    "file://" + (f.dir / "missing.txt").generic_string();
  std::string const lMissing =
    lDoc("<!ENTITY e SYSTEM \"" + lMissingURI + "\">");
  // Declared only in an external subset that does not exist.
  std::string const lUndeclared =
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE r SYSTEM \"file://" +
    (f.dir / "missing.dtd").generic_string() + "\">\n"
    "<r>[&e;]</r>";

  StaticContext_t secure = context(z, SecurityPolicy::secure());
  CHECK(expanded(parse_dtd_valid(z, secure, lInternal), "[hello]"));
  CHECK(denied(parse_dtd_valid(z, secure, lExternal), "FODC0006",
               f.secretURI));

  StaticContext_t open = context(z, SecurityPolicy::unrestricted());
  CHECK(expanded(parse_dtd_valid(z, open, lInternal), "[hello]"));
  CHECK(expanded(parse_dtd_valid(z, open, lExternal),
                 (std::string("[") + SECRET + "]").c_str()));
  CHECK(failed(parse_dtd_valid(z, open, lMissing), "FODC0006"));
  CHECK(failed(parse_dtd_valid(z, open, lUndeclared), "FODC0006"));

  // An undeclared entity in a document whose declarations may be incomplete
  // (a parameter entity reference, or an external subset that loads but does
  // not declare it): libxml2 2.9 leaves an entity reference node in the tree
  // with a non-fatal error, so the load must fail on that error.
  // The SAX loader behind fn:parse-xml fails on the same documents.
  std::string const lUndeclaredPERef =
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE r [<!ENTITY % p \"<!ELEMENT r (#PCDATA)>\"> %p;]>\n"
    "<r>[&u;]</r>";
  std::string const lUndeclaredInLoadedSubset =
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE r SYSTEM \"" +
    f.write("declares-r-only.dtd", "<!ELEMENT r (#PCDATA)>\n") + "\">\n"
    "<r>[&u;]</r>";

  CHECK(failed(parse_dtd_valid(z, secure, lUndeclaredPERef), "FODC0006"));
  CHECK(failed(parse_xml(z, secure, lUndeclaredPERef), "FODC0006"));
  CHECK(failed(parse_dtd_valid(z, open, lUndeclaredPERef), "FODC0006"));
  CHECK(failed(parse_dtd_valid(z, open, lUndeclaredInLoadedSubset),
               "FODC0006"));
  CHECK(failed(parse_xml(z, open, lUndeclaredInLoadedSubset), "FODC0006"));
}
#endif

#ifdef ZORBA_XQUERYX
// XQueryX query text is parsed by libxml2 too. The query uses an entity from
// an external DTD subset (the XQueryX detection does not accept an internal
// subset), which is loaded only with ExternalEntities and FileRead.
void test_xqueryx(Zorba* z, const Files& f)
{
  std::string const lQuery =
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE xqx:module SYSTEM \"" + f.dtdURI + "\">\n"
    "<xqx:module xmlns:xqx=\"http://www.w3.org/2005/XQueryX\">"
    "<xqx:mainModule><xqx:queryBody>"
    "<xqx:stringConstantExpr><xqx:value>&e;</xqx:value>"
    "</xqx:stringConstantExpr>"
    "</xqx:queryBody></xqx:mainModule></xqx:module>";

  for (int lSecure = 1; lSecure >= 0; --lSecure)
  {
    StaticContext_t sctx = context(z, lSecure ? SecurityPolicy::secure()
                                              : SecurityPolicy::unrestricted());
    Outcome o;
    try
    {
      XQuery_t q = z->compileQuery(lQuery, sctx);
      Iterator_t it = q->iterator();
      it->open();
      Item item;
      while (it->next(item))
        o.value += item.getStringValue().str();
      it->close();
      o.ok = true;
    }
    catch (ZorbaException const& e)
    {
      o.code = e.diagnostic().qname().localname();
      o.message = e.what();
    }
    if (lSecure)
    {
      // The external subset is not loaded: no secret, whatever the outcome.
      CHECK(o.value.find(SECRET) == std::string::npos);
      CHECK(o.message.find(SECRET) == std::string::npos);
    }
    else
      CHECK(expanded(o, SECRET));
  }
}
#endif

// Entity expansion must fail fast with an error under every policy; libxml2's
// amplification checks are never disabled. When libxml2's message tells the
// amplification limit apart from a real entity loop (from 2.11 on), the error
// is the implementation limit err:XPDY0130, whose message names the factor.
// aOtherCode is what the parse raises for an entity loop before 2.11.
void check_laughs(const Outcome& o, const SecurityPolicy& p, long long aSecs,
                  const char* aOtherCode, const char* aWhat)
{
  CHECK(!o.ok);
#if LIBXML_VERSION >= 21100
  (void)aOtherCode;
  CHECK(o.code == "XPDY0130");
  CHECK(o.message.find("entity amplification factor") != std::string::npos);
  if (p.getMaxEntityAmplification() != 0)
    CHECK(o.message.find("entity amplification factor of 5")
          != std::string::npos);
#else
  // libxml2 2.9 and 2.10 report the amplification limit as an entity
  // reference loop, unless the distribution backported the message of 2.11.
  bool const lExpected =
    o.code == aOtherCode ||
    (o.code == "XPDY0130" &&
     o.message.find("entity amplification factor") != std::string::npos);
  CHECK(lExpected);
  if (!lExpected)
    std::cerr << "  billion laughs, " << aWhat << ": " << o << std::endl;
#endif
  CHECK(aSecs < 30);
  if (o.ok || aSecs >= 30)
    std::cerr << "  billion laughs, " << aWhat << ": " << o << " after "
              << aSecs << " s" << std::endl;
}

// fn:parse-xml under every policy; fn:doc of a file under the policies that
// let it read files, with the file as the data location of the error.
void test_billion_laughs(Zorba* z, const Files& f)
{
  std::string const lDoc = billion_laughs();
  std::string const lDocURI = f.write("laughs.xml", lDoc);
  struct Case { SecurityPolicy policy; bool readsFiles; };
  const Case lCases[] = {
    { SecurityPolicy::secure(), false },
    { SecurityPolicy::unrestricted(), true },
    { SecurityPolicy::secure().setMaxEntityAmplification(5), false },
    { SecurityPolicy::unrestricted().setMaxEntityAmplification(5), true }
  };
  for (const Case& c : lCases)
  {
    auto t0 = std::chrono::steady_clock::now();
    auto lSeconds = [&t0] {
      return static_cast<long long>(
        std::chrono::duration_cast<std::chrono::seconds>(
          std::chrono::steady_clock::now() - t0).count());
    };
    check_laughs(parse_xml(z, context(z, c.policy), lDoc), c.policy,
                 lSeconds(), "FODC0006", "fn:parse-xml");
    if (!c.readsFiles)
      continue;

    t0 = std::chrono::steady_clock::now();
    Outcome const d = doc(z, context(z, c.policy), lDocURI);
    check_laughs(d, c.policy, lSeconds(), "FODC0002", "fn:doc");
    if (d.code == "XPDY0130")
      CHECK(d.dataURI.ends_with("/laughs.xml"));
  }
}

#ifndef ZORBA_NO_XMLSCHEMA
// libxml2 2.12 made the structured error handler take a const xmlError*.
#if LIBXML_VERSION >= 21200
void embedderHandler(void*, const xmlError*) {}
#else
void embedderHandler(void*, xmlErrorPtr) {}
#endif

// x:canonicalize records the libxml2 errors of its own call: the structured
// error handler an embedding application installed on the thread is back after
// the call, whether it succeeded or failed.
void test_embedder_error_handler(Zorba* z)
{
  int lContext = 0;
  xmlSetStructuredErrorFunc(&lContext, &embedderHandler);
  StaticContext_t sctx = context(z, SecurityPolicy::secure());

  CHECK(canonicalize(z, sctx, "<a/>").ok);
  CHECK(xmlStructuredError == &embedderHandler);
  CHECK(xmlStructuredErrorContext == &lContext);

  CHECK(!canonicalize(z, sctx, "<a xmlns:p=\"relative\"><p:b/></a>").ok);
  CHECK(xmlStructuredError == &embedderHandler);
  CHECK(xmlStructuredErrorContext == &lContext);

  xmlSetStructuredErrorFunc(NULL, NULL);
}
#endif

} // anonymous namespace


int
xml_parser_security(int argc, char* argv[])
{
  void* lStore = StoreManager::getStore();
  Zorba* lZorba = Zorba::getInstance(lStore);

  try
  {
    Files lFiles;
    test_secure_context(lZorba, lFiles);
    test_allow_lists(lZorba, lFiles);
    test_unrestricted(lZorba, lFiles);
    test_relative_entity(lZorba, lFiles);
    test_instance_default(lZorba, lFiles);
#ifndef ZORBA_NO_XMLSCHEMA
    test_dtd_entities(lZorba, lFiles);
#endif
#ifdef ZORBA_XQUERYX
    test_xqueryx(lZorba, lFiles);
#endif
    test_billion_laughs(lZorba, lFiles);
#ifndef ZORBA_NO_XMLSCHEMA
    test_embedder_error_handler(lZorba);
#endif
  }
  catch (ZorbaException const& e)
  {
    std::cerr << "unexpected exception: " << e << std::endl;
    ++theFailures;
  }
  catch (std::exception const& e)
  {
    std::cerr << "unexpected exception: " << e.what() << std::endl;
    ++theFailures;
  }

  lZorba->setSecurityPolicy(SecurityPolicy::unrestricted());
  lZorba->shutdown();
  StoreManager::shutdownStore(lStore);

  if (theFailures)
    std::cerr << theFailures << " check(s) failed" << std::endl;
  return theFailures == 0 ? 0 : 1;
}
/* vim:set et sw=2 ts=2: */
