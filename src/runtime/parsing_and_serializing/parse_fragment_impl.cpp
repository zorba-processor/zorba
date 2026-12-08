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

#include <new>
#include "runtime/parsing_and_serializing/parse_fragment.h"
#include "runtime/parsing_and_serializing/invalid_content.h"

#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>

#include "zorbatypes/URI.h"
#include "context/static_context.h"

#include "store/api/store.h"
#include "store/api/item.h"
#include "store/api/item_factory.h"
#include "store/api/load_properties.h"

#include "runtime/sequences/load_document.h"
#include "system/globalenv.h"
#include "util/uri_util.h"
#include "util/xml_parser_security.h"

#include "types/schema/schema.h"
#include "types/root_typemanager.h"
#include "types/schema/validate.h"

#include <libxml/tree.h>
#include <libxml/parser.h>
#include <libxml/xmlreader.h>
#include <libxml/c14n.h>
#include <libxml/globals.h>
#include <libxml/xmlIO.h>

namespace zorba
{

/*******************************************************************************
  14.9.1 fn-zorba-xml:parse
********************************************************************************/

store::Item_t getFirstAttribute(store::Item_t node)
{
  store::Item_t attr;
  store::Iterator_t attributes = node->getAttributes();
  attributes->open();
  attributes->next(attr);
  attributes->close();
  return attr;
}


/*******************************************************************************
  A copy of an element, its attributes and its text, with the names under a
  former Zorba namespace moved to the current one (uri::zorba_ns).
********************************************************************************/
static store::Item_t copyInCurrentZorbaNs(store::Item* node, store::Item* parent)
{
  store::Item_t result;
  switch (node->getNodeKind())
  {
  case store::StoreConsts::elementNode:
  {
    store::Item_t name = static_context::zorba_qname(node->getNodeName());
    store::Item_t typeName = GENV_TYPESYSTEM.XS_UNTYPED_QNAME;
    store::NsBindings bindings;
    node->getNamespaceBindings(bindings, store::StoreConsts::ONLY_LOCAL_BINDINGS);
    for (std::pair<zstring, zstring>& binding : bindings)
      binding.second = uri::zorba_ns(binding.second);
    zstring baseUri;
    node->getBaseURI(baseUri);
    GENV_ITEMFACTORY->createElementNode(result, parent, name, typeName,
                                        false, false, bindings, baseUri);

    store::Item_t child;
    store::Iterator_t attributes = node->getAttributes();
    attributes->open();
    while (attributes->next(child))
      copyInCurrentZorbaNs(child.getp(), result.getp());
    attributes->close();

    store::Iterator_t children = node->getChildren();
    children->open();
    while (children->next(child))
      copyInCurrentZorbaNs(child.getp(), result.getp());
    children->close();
    break;
  }
  case store::StoreConsts::attributeNode:
  {
    store::Item_t name = static_context::zorba_qname(node->getNodeName());
    store::Item_t typeName = GENV_TYPESYSTEM.XS_UNTYPED_ATOMIC_QNAME;
    store::Item_t value;
    zstring text = node->getStringValue();
    GENV_ITEMFACTORY->createUntypedAtomic(value, text);
    GENV_ITEMFACTORY->createAttributeNode(result, parent, name, typeName, value);
    break;
  }
  case store::StoreConsts::textNode:
  {
    zstring text = node->getStringValue();
    GENV_ITEMFACTORY->createTextNode(result, parent, text);
    break;
  }
  default:
    break;
  }
  return result;
}


/*******************************************************************************
  The options element of a function of the xml module (the signature makes it
  an element): opt:options, in the current or in a former namespace of the
  module, moved to the current one. Raises err:XPTY0004 for another element,
  as the parameter type element(opt:options) did.
********************************************************************************/
static store::Item_t optionsElement(
    store::Item_t const& element,
    char const* functionName,
    const QueryLoc& loc)
{
  store::Item_t options = element;
  zstring const& ns = options->getNodeName()->getNamespace();
  if (uri::zorba_ns(ns) != ns)
    options = copyInCurrentZorbaNs(options.getp(), nullptr);

  if (options->getNodeName()->getNamespace() != static_context::ZORBA_XML_FN_OPTIONS_NS ||
      options->getNodeName()->getLocalName() != "options")
  {
    throw XQUERY_EXCEPTION(err::XPTY0004,
      ERROR_PARAMS(ZED(XPTY0004_NoParamTypePromote_234),
                   "element(Q{" + element->getNodeName()->getNamespace() + "}" +
                     element->getNodeName()->getLocalName() + ")",
                   "element(opt:options)", functionName),
      ERROR_LOC(loc));
  }
  return options;
}


void processOptions(
    store::Item_t item,
    store::LoadProperties& props,
    static_context* theSctx,
    char const* functionName,
    const QueryLoc& loc)
{
  URI lValidatedBaseUri;
  store::Item_t child, tempItem;

  if (item.getp() == NULL)
    return;

  item = optionsElement(item, functionName, loc);

#ifndef ZORBA_NO_XMLSCHEMA
  if (item->isValidated())
  {
    if (item->getNodeName() == NULL
        ||
        item->getNodeName()->getNamespace() != static_context::ZORBA_XML_FN_OPTIONS_NS)
    {
      throw XQUERY_EXCEPTION(zerr::ZXQD0003_INCONSISTENT_PARSE_FRAGMENT_OPTIONS,
                             ERROR_PARAMS(ZED(ParseFragmentInvalidOptions)), ERROR_LOC( loc ));
    }
  }
  else
  {
    tempItem = NULL; // used as the effectiveValidationValue()'s typeName
    Validator::effectiveValidationValue(
        item,
        item,
        tempItem,
        theSctx->get_typemanager(),
        ParseConstants::val_strict,
        theSctx,
        loc);
  }
#endif

  store::Iterator_t children = item->getChildren();
  children->open();

  while (children->next(child))
  {
    if (child->getNodeKind() != store::StoreConsts::elementNode)
      continue;

    if (child->getNodeName()->getLocalName() == "base-uri")
    {
      store::Item_t attr = getFirstAttribute(child);

      try {
        lValidatedBaseUri = URI(attr->getStringValue());
      } catch (ZorbaException const& /* e */) {
        throw XQUERY_EXCEPTION(
          err::FODC0007,
          ERROR_PARAMS( attr->getStringValue() ),
          ERROR_LOC( loc )
        );
      }

      if (!lValidatedBaseUri.is_absolute()) {
        throw XQUERY_EXCEPTION(
          err::FODC0007,
          ERROR_PARAMS( lValidatedBaseUri.toString() ),
          ERROR_LOC( loc )
        );
      }

      props.setBaseUri(attr->getStringValue());
    }
    else if (child->getNodeName()->getLocalName() == "no-error")
      props.setNoError(true);
    else if (child->getNodeName()->getLocalName() == "strip-boundary-space")
      props.setStripWhitespace(true);
    else if (child->getNodeName()->getLocalName() == "schema-validate")
    {
      store::Item_t attr = getFirstAttribute(child);
      if (attr->getStringValue() == "strict")
        props.setSchemaStrictValidate(true);
      else
        props.setSchemaLaxValidate(true);
    }
    else if (child->getNodeName()->getLocalName() == "DTD-validate")
      props.setDTDValidate(true);
    else if (child->getNodeName()->getLocalName() == "DTD-load")
      props.setDTDLoad(true);
    else if (child->getNodeName()->getLocalName() == "default-DTD-attributes")
      props.setDefaultDTDAttributes(true);
    else if (child->getNodeName()->getLocalName() == "parse-external-parsed-entity")
    {
      props.setParseExternalParsedEntity(true);
      store::Item_t attr;
      store::Iterator_t attribs = child->getAttributes();
      attribs->open();
      while (attribs->next(attr))
      {
        if (attr->getNodeName()->getLocalName() == "skip-root-nodes")
          props.setSkipRootNodes(ztd::aton<xs_int>(attr->getStringValue().c_str()));
        else if (attr->getNodeName()->getLocalName() == "skip-top-level-text-nodes")
          props.setSkipTopLevelTextNodes(true);
        else if (attr->getNodeName()->getLocalName() == "error-on-doctype")
          props.setErrorOnDoctype(true);
      }
      attribs->close();
    }
    else if (child->getNodeName()->getLocalName() == "substitute-entities")
      props.setSubstituteEntities(true);
    else if (child->getNodeName()->getLocalName() == "xinclude-substitutions")
      props.setXincludeSubstitutions(true);
    else if (child->getNodeName()->getLocalName() == "remove-redundant-ns")
      props.setRemoveRedundantNS(true);
    else if (child->getNodeName()->getLocalName() == "no-CDATA")
      props.setNoCDATA(true);
    else if (child->getNodeName()->getLocalName() == "no-xinclude-nodes")
      props.setNoXIncludeNodes(true);
    else if (child->getNodeName()->getLocalName() == "no-network-access")
      props.setNoNetworkAccess(true);
  }

  children->close();

  if (props.getSchemaLaxValidate() + props.getSchemaStrictValidate() +
      props.getDTDValidate() + props.getParseExternalParsedEntity() > 1)
  {
    throw XQUERY_EXCEPTION(zerr::ZXQD0003_INCONSISTENT_PARSE_FRAGMENT_OPTIONS,
                           ERROR_PARAMS(ZED(ParseFragmentOptionCombinationNotAllowed)), ERROR_LOC( loc ));
  }
}


void FnZorbaParseXmlFragmentIteratorState::reset(PlanState& planState)
{
  PlanIteratorState::reset(planState);
  theFragmentStream.reset();
  theProperties.reset();
  theProperties.setStoreDocument(false);
  baseUri = "";
  docUri = "";
}


bool FnZorbaParseXmlFragmentIterator::nextImpl(
    store::Item_t& result,
    PlanState& planState) const
{
  store::Store& lStore = GENV.getStore();
  zstring docString;
  store::Item_t tempItem;
  bool validated = true;

  FnZorbaParseXmlFragmentIteratorState* state;
  DEFAULT_STACK_INIT(FnZorbaParseXmlFragmentIteratorState, state, planState);

  if (consumeNext(result, theChildren[0].getp(), planState))
  {
    if (result->isStreamable())
    {
      state->theFragmentStream.theStream = &result->getStream();
      state->theFragmentStream.setStreamReleaser(result->getStreamReleaser());
      result->setStreamReleaser(nullptr);
    }
    else
    {
      result->getStringValue2(docString);
      state->theFragmentStream.theIss = new std::istringstream(docString.c_str());
      state->theFragmentStream.theStream = state->theFragmentStream.theIss;
    }

    // read options
    consumeNext(tempItem, theChildren[1].getp(), planState);
    state->theProperties.setBaseUri(theSctx->get_base_uri());
    state->theProperties.setStoreDocument(false);
    state->theProperties.setUseCachedDocument(false);
    processOptions(tempItem, state->theProperties, theSctx, "x:parse", loc);
    state->theProperties.setCreateDocParentLink(false);
    // A string is already decoded: its encoding declaration does not apply.
    state->theProperties.setIgnoreDeclaredEncoding(true);
    state->theProperties.setSecurityPolicy(theSctx->get_security_policy());

    // baseURI serves both as the base URI used by the XML parser
    // to resolve relative entity references within the document,
    // and as the base URI of the document node that is returned.
    state->baseUri = state->theProperties.getBaseUri();
    state->docUri = state->theProperties.getBaseUri();


    ////////////////////////////////////////////////////////////////////////
    // External parsed entity processing
    ////////////////////////////////////////////////////////////////////////
    if (state->theProperties.getParseExternalParsedEntity())
    {
      state->theFragmentStream.root_elements_to_skip =
      state->theProperties.getSkipRootNodes();

      while ( ! state->theFragmentStream.stream_is_consumed())
      {
        try
        {
          result = lStore.loadDocument(state->baseUri,
                                       state->docUri,
                                       state->theFragmentStream,
                                       state->theProperties);
        }
        catch ( ZorbaException const &e )
        {
          if ( !state->theProperties.getNoError() )
          {
            throw_invalid_content("parse-xml:parse()", e, loc);
          }
          result = nullptr;
        }

        if (result == NULL)
          continue;

        // Return the children of document node
        state->theFragmentStream.children = result->getChildren();
        while (state->theFragmentStream.children->next(result) && result != NULL)
        {
          if (state->theProperties.getSkipTopLevelTextNodes() && result->getNodeKind() == store::StoreConsts::textNode)
            continue;

          STACK_PUSH(true, state);
        }
      }
    }
    ////////////////////////////////////////////////////////////////////////
    // XML document processing
    ////////////////////////////////////////////////////////////////////////
    else  // if (!state->theProperties.getEnableExtParsedEntity())
    {
      try 
      {
        result = lStore.loadDocument(state->baseUri, state->docUri, *state->theFragmentStream.theStream, state->theProperties);
      }
      catch ( ZorbaException const &e )
      {
        if ( !state->theProperties.getNoError() )
        {
          throw_invalid_content("parse-xml:parse()", e, loc);
        }
        result = nullptr;
      }

      if (result != NULL)
      {
#ifndef ZORBA_NO_XMLSCHEMA
        if (state->theProperties.getSchemaLaxValidate() ||
            state->theProperties.getSchemaStrictValidate())
        {
          try
          {
            tempItem = NULL; // used as the effectiveValidationValue()'s typeName
            validated = Validator::effectiveValidationValue(
                          result,
                          result,
                          tempItem,
                          theSctx->get_typemanager(),
                          state->theProperties.getSchemaLaxValidate() ? ParseConstants::val_lax : ParseConstants::val_strict,
                          theSctx,
                          this->loc);
          }
          catch (ZorbaException& /*e*/)
          {
            if ( ! state->theProperties.getNoError())
              throw;
            else
            {
              result = NULL;
              validated = false;
            }
          }
        }
#endif
        // Ignore the schema validation options if Zorba is built without schema support

        STACK_PUSH(validated, state);
      } // if (result != NULL)
    } // if (state->theProperties.getEnableExtParsedEntity())
  } // if (consumeNext(result, theChildren[0].getp(), planState))

  STACK_END(state);
}


/*******************************************************************************
  14.9.1.1 fn-zorba-xml:canonicalize
********************************************************************************/
namespace {

struct XmlCtxtDeleter
{
  void operator()(xmlParserCtxtPtr p) const noexcept { xmlFreeParserCtxt(p); }
};
struct XmlDocDeleter
{
  void operator()(xmlDocPtr p) const noexcept { xmlFreeDoc(p); }
};
struct XmlOutputDeleter
{
  void operator()(xmlOutputBufferPtr p) const noexcept { xmlOutputBufferClose(p); }
};

// The first error libxml2 reported to the handler below. Plain storage: the
// handler is called from C code and must not throw.
struct XmlReportedError
{
  int code = 0;
  char message[256] = "";
};

// libxml2 2.12 made the structured error handler take a const xmlError*.
#if LIBXML_VERSION >= 21200
# define ZORBA_C14N_ERROR_PTR const xmlError*
#else
# define ZORBA_C14N_ERROR_PTR xmlErrorPtr
#endif

void recordXmlError(void* aData, ZORBA_C14N_ERROR_PTR aError)
{
  XmlReportedError& lReported = *static_cast<XmlReportedError*>(aData);
  if (lReported.code != 0 || aError == NULL)
    return;
  lReported.code = aError->code != 0 ? aError->code : -1;
  if (aError->message != NULL)
  {
    std::strncpy(lReported.message, aError->message,
                 sizeof(lReported.message) - 1);
    lReported.message[sizeof(lReported.message) - 1] = '\0';
  }
}
#undef ZORBA_C14N_ERROR_PTR

// Sends the libxml2 errors of this thread to a XmlReportedError, and puts back
// the handler the thread had.
class XmlErrorRecorder
{
public:
  explicit XmlErrorRecorder(XmlReportedError& aReported)
    : thePreviousHandler(xmlStructuredError),
      thePreviousContext(xmlStructuredErrorContext)
  {
    xmlSetStructuredErrorFunc(&aReported, &recordXmlError);
  }
  ~XmlErrorRecorder()
  {
    xmlSetStructuredErrorFunc(thePreviousContext, thePreviousHandler);
  }
  XmlErrorRecorder(const XmlErrorRecorder&) = delete;
  XmlErrorRecorder& operator=(const XmlErrorRecorder&) = delete;

private:
  xmlStructuredErrorFunc thePreviousHandler;
  void* thePreviousContext;
};

} // anonymous namespace

bool FnZorbaCanonicalizeIterator::nextImpl(store::Item_t& result, PlanState& planState) const
{
  zstring lDocString;
  std::istream* lInstream = NULL;
  char buf[1024];
  store::Item_t tempItem;

  FnZorbaCanonicalizeIteratorState* state;
  DEFAULT_STACK_INIT(FnZorbaCanonicalizeIteratorState, state, planState);
  // Read the XML string
  // if the XML string is a streamable string it will have to be materialized
  // since the libxml2 xmlReadMemory functions can't work with streamable strings
  consumeNext(result, theChildren[0].getp(), planState);

  // read options
  if (theChildren.size() == 2)
  {
    consumeNext(tempItem, theChildren[1].getp(), planState);
    zorba::processOptions(tempItem, state->theProperties, theSctx, "x:canonicalize", loc);
  }

  try
  {
   if (result->isStreamable())
    {
      lInstream = &result->getStream();
      while (lInstream->good())
      {
        lInstream->read(buf, 1024);
        lDocString.append(buf, static_cast<zstring::size_type>(lInstream->gcount()));
      }
    }
    else
    {
      result->getStringValue2(lDocString);  
    }
    // A push parser with the default (tree building) SAX handler, so that
    // the context can be configured before anything is parsed.
    xml::ParserSecurity lSecurity(theSctx->get_security_policy());
    std::unique_ptr<xmlDoc, XmlDocDeleter> lDoc;
    {
      xml::ParserSecurity::Scope lSecurityScope(lSecurity);
      std::unique_ptr<xmlParserCtxt, XmlCtxtDeleter> lCtxt(
        xmlCreatePushParserCtxt(NULL, NULL, NULL, 0, "input.xml"));
      // No context: libxml2 could not allocate it.
      if (!lCtxt)
        throw std::bad_alloc();
      lSecurity.configure(lCtxt.get(), XML_PARSE_NOERROR |
                                       state->theProperties.toLibXmlOptions());
      int const lParseStatus = xmlParseChunk(
        lCtxt.get(), lDocString.c_str(), static_cast<int>(lDocString.size()), 1);
      lDoc.reset(lCtxt->myDoc);
      lCtxt->myDoc = NULL;
      if (lParseStatus == XML_ERR_NO_MEMORY || lCtxt->errNo == XML_ERR_NO_MEMORY)
        throw std::bad_alloc();
      if (lDoc && (!lCtxt->wellFormed || lSecurity.denied()))
        lDoc.reset();
    }
    if (lSecurity.denied())
    {
      ZorbaException const lDenied(ZORBA_EXCEPTION(
        zerr::ZXQP0029_URI_ACCESS_DENIED, ERROR_PARAMS(lSecurity.deniedURI())));
      throw XQUERY_EXCEPTION(err::FOCZ0001,
        ERROR_PARAMS("x:canonicalize()", ERROR_TEXT( lDenied.what() )), ERROR_LOC(loc));
    }
    if (!lDoc)
    {
      zstring lErrorMsg;
      lErrorMsg = "\"" + lDocString + "\"";
      throw XQUERY_EXCEPTION(err::FOCZ0001, ERROR_PARAMS("x:canonicalize()", lErrorMsg), ERROR_LOC(loc));
    }

    std::unique_ptr<xmlOutputBuffer, XmlOutputDeleter> lOutput(
      xmlAllocOutputBuffer(NULL));
    if (!lOutput)
      throw std::bad_alloc();
    XmlReportedError lReported;
    int lStatus;
    {
      XmlErrorRecorder lRecorder(lReported);
      lStatus = xmlC14NDocSaveTo(lDoc.get(), NULL, XML_C14N_1_1, NULL, 1,
                                 lOutput.get());
    }
    zstring lCanonical;
    if (lStatus >= 0)
    {
      xmlChar const* const lContent = xmlOutputBufferGetContent(lOutput.get());
      lCanonical.assign(reinterpret_cast<char const*>(lContent),
                        static_cast<zstring::size_type>(
                          xmlOutputBufferGetSize(lOutput.get())));
    }
    // Closing the buffer reports an error of the buffer that the
    // canonicalization did not: a negative xmlParserErrors code.
    int const lClosed = xmlOutputBufferClose(lOutput.release());
    // libxml2 can report an error and still return success, with output that
    // lacks what it failed to write: an error reported counts as a failure.
    if (lStatus < 0 || lClosed < 0 || lReported.code != 0)
    {
      // The input is well formed, so a failure of the canonicalization is
      // either an allocation that failed or a document that the canonical form
      // cannot represent (a relative namespace URI): the error says which.
      int lCode = lReported.code;
      if (lCode == 0 && lClosed < -1)
        lCode = -lClosed;
      if (lCode == 0 || lCode == XML_ERR_NO_MEMORY)
        throw std::bad_alloc();
      zstring lCause(lReported.message);
      while (!lCause.empty() && (lCause[lCause.size() - 1] == '\n'))
        lCause.erase(lCause.size() - 1);
      throw XQUERY_EXCEPTION(err::FOCZ0001,
        ERROR_PARAMS("x:canonicalize()", ERROR_TEXT( lCause )), ERROR_LOC(loc));
    }
    lDocString = lCanonical;
  }
  catch ( ZorbaException const& )
  {
    throw;
  }
  catch ( std::bad_alloc const& ) {
    throw;
  }
  catch ( std::exception const& )
  {
      zstring lErrorMsg;
      lErrorMsg = "\"" + lDocString + "\"";
      throw XQUERY_EXCEPTION(err::FOCZ0001, ERROR_PARAMS("x:canonicalize()", lErrorMsg), ERROR_LOC(loc));
  }
  STACK_PUSH(GENV_ITEMFACTORY->createString(result, lDocString), state);
  STACK_END(state);
}

void FnZorbaCanonicalizeIteratorState::reset(PlanState& planState)
{
  PlanIteratorState::reset(planState);
  theProperties.reset();
  theProperties.setStoreDocument(false);
}


/*******************************************************************************
  14.9.2 fn:parse-xml-fragment
********************************************************************************/
bool FnParseXmlFragmentIterator::nextImpl(
    store::Item_t& result,
    PlanState& planState) const
{
  zstring docString;

  FnParseXmlFragmentIteratorState* state;
  DEFAULT_STACK_INIT(FnParseXmlFragmentIteratorState, state, planState);

  if (consumeNext(result, theChildren[0].getp(), planState))
  {
    if (result->isStreamable())
    {
      state->theFragmentStream.theStream = &result->getStream();
    }
    else
    {
      result->getStringValue2(docString);
      state->theFragmentStream.theIss = new std::istringstream(docString.c_str());
      state->theFragmentStream.theStream = state->theFragmentStream.theIss;
    }

    state->theProperties.setBaseUri(theSctx->get_base_uri());
    state->theProperties.setParseExternalParsedEntity(true);
    state->theProperties.setStoreDocument(false);
    // A string is already decoded (F&O 3.1, 14.7.2): its encoding
    // declaration does not apply.
    state->theProperties.setIgnoreDeclaredEncoding(true);
    state->theProperties.setSecurityPolicy(theSctx->get_security_policy());

    state->baseUri = state->theProperties.getBaseUri();    

    // create only one document node holding all fragment nodes
    state->theFragmentStream.only_one_doc_node = 1;
       
    try
    {
      result = GENV.getStore().loadDocument(state->baseUri,
                                            state->docUri,
                                            state->theFragmentStream,
                                            state->theProperties);
    }
    catch ( ZorbaException const &e )
    {
      if ( !state->theProperties.getNoError() )
      {
        throw_invalid_content("fn:parse-xml-fragment()", e, loc);
      }
      result = nullptr;
    }

    if (result != NULL)
      STACK_PUSH(true, state);
  } // if 

  STACK_END(state);
}


void FnParseXmlFragmentIteratorState::reset(PlanState& planState)
{
  PlanIteratorState::reset(planState);
  theFragmentStream.reset();
  theProperties.reset();
  theProperties.setStoreDocument(false);
  baseUri = "";
  docUri = "";
}

/*******************************************************************************
  14.9.3 fn-zorba-xml:parse-html
********************************************************************************/
bool FnZorbaParseHtmlIterator::nextImpl(
    store::Item_t& result,
    PlanState& planState) const
{
  store::Store& lStore = GENV.getStore();
  zstring lHtml;
  zstring lBaseUri;
  zstring lDocUri;
  std::unique_ptr<std::istringstream> lStream;

  PlanIteratorState* state;
  DEFAULT_STACK_INIT(PlanIteratorState, state, planState);

  if (consumeNext(result, theChildren[0].getp(), planState))
  {
    // The string is already decoded: the parser takes it as UTF-8 whatever
    // charset a meta element in it declares.
    result->getStringValue2(lHtml);
    lStream = std::make_unique<std::istringstream>(lHtml.str());
    lBaseUri = theSctx->get_base_uri();

    try
    {
      store::LoadProperties lProps;
      lProps.setStoreDocument(false);
      lProps.setUseCachedDocument(false);
      lProps.setParseHtml(true);
      lProps.setIgnoreDeclaredEncoding(true);
      lProps.setSecurityPolicy(theSctx->get_security_policy());
      result = lStore.loadDocument(lBaseUri, lDocUri, *lStream, lProps);
    }
    catch (const ZorbaException& e)
    {
      // A failed internal check says nothing about the content.
      if (e.diagnostic() == zerr::ZXQP0002_ASSERT_FAILED)
        throw;

      throw_invalid_content("x:parse-html()", e, loc);
    }

    STACK_PUSH(result != NULL, state);
  }

  STACK_END(state);
}


/*******************************************************************************
  14.9.4 fn-zorba-xml:html-doc
********************************************************************************/
bool FnZorbaHtmlDocIterator::nextImpl(
    store::Item_t& result,
    PlanState& planState) const
{
  store::Item_t lUriItem;
  zstring lUri;

  PlanIteratorState* state;
  DEFAULT_STACK_INIT(PlanIteratorState, state, planState);

  if (consumeNext(lUriItem, theChildren[0].getp(), planState))
  {
    lUriItem->getStringValue2(lUri);
    load_document_from_uri(lUri, theSctx, planState, loc, result, true);
    STACK_PUSH(true, state);
  }

  STACK_END(state);
}


} // namespace zorba
/* vim:set et sw=2 ts=2: */
