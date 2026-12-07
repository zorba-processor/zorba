/*
 * Copyright 2006-2010 2006-2016 zorba.io.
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
#pragma once
#ifndef ZORBA_DEFAULT_URL_RESOLVERS_H
#define ZORBA_DEFAULT_URL_RESOLVERS_H


/**
 * This file contains the Zorba built-in URI Mappers and URL
 * Resolvers.  This comprises the file: and http: URLResolvers and the
 * module-versioning and automatic filesystem URIMappers.
 */

#include <istream>
#include <zorbatypes/zstring.h>
#include "context/uri_resolver.h"

namespace zorba {

namespace internal {

///////////////////////////////////////////////////////////////////////////////

/**
 * @brief http: URL Resolver.
 */
class HTTPURLResolver : public internal::URLResolver
{
public:

  static bool isHTTPScheme(zstring const& aUrl);

  /**
   * Whether the URL is one that HTTPURLResolver never fetches as a module or
   * schema: its host is zorba.io or www.zorba.io, or it is under
   * zorba-processor.github.io/zorba (the Zorba namespaces).
   */
  static bool isZorbaIoUrl(zstring const& aUrl);

  virtual Resource* resolveURL(zstring const& aUrl,
    EntityData const* aEntityData);

  virtual bool isBuiltin() const { return true; }
};

/**
 * @brief file: URL Resolver.
 */
class FileURLResolver : public internal::URLResolver
{
public:

  virtual Resource* resolveURL(zstring const& aUrl,
    EntityData const* aEntityData);

  virtual bool isBuiltin() const { return true; }
};

/**
 */
class ZorbaCollectionURLResolver : public internal::URLResolver
{
public:

  virtual ~ZorbaCollectionURLResolver();

  virtual Resource* resolveURL(zstring const& aUrl,
    EntityData const* aEntityData);

  virtual bool isBuiltin() const { return true; }
};

#ifndef ZORBA_NO_FULL_TEXT

class ThesaurusURLResolver : public URLResolver
{
public:
  // inherited
  Resource* resolveURL( zstring const &aUrl, EntityData const* );

  virtual bool isBuiltin() const { return true; }
};

#endif /* ZORBA_NO_FULL_TEXT */

///////////////////////////////////////////////////////////////////////////////

} /* namespace zorba::impl */

} /* namespace zorba */

#endif /* ZORBA_DEFAULT_URL_RESOLVERS_H */
/*
 * Local variables:
 * mode: c++
 * End:
 */
/* vim:set et sw=2 ts=2: */
