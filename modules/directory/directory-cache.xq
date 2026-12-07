xquery version "3.0";

(:
 : Copyright 2006-2016 zorba.io
 :
 : Licensed under the Apache License, Version 2.0 (the "License");
 : you may not use this file except in compliance with the License.
 : You may obtain a copy of the License at
 :
 : http://www.apache.org/licenses/LICENSE-2.0
 :
 : Unless required by applicable law or agreed to in writing, software
 : distributed under the License is distributed on an "AS IS" BASIS,
 : WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 : See the License for the specific language governing permissions and
 : limitations under the License.
 :)

(:~
 : The document cache hook of the directory module
 : (<code>https://zorba-processor.github.io/zorba/modules/directory</code>).
 : <p/>
 : The directory module asks <code>dc:get</code> for the record of a
 : document before it reads and parses the file itself. This implementation
 : caches nothing: every call reads the file again. An application that
 : keeps a Zorba instance across queries (e.g. <code>zorba-mcp</code>) can
 : resolve this module to an external function of its own that keeps the
 : records it builds itself, validated against the file's metadata. The hook
 : has no function to store a record: a query cannot hand the cache content
 : that later queries would receive.
 :
 : @author Zorba contributors
 : @project Zorba/Data Converters/Directory
 :)
module namespace dc = "https://zorba-processor.github.io/zorba/modules/directory-cache";

declare namespace an = "https://zorba-processor.github.io/zorba/annotations";
declare namespace ver = "https://zorba-processor.github.io/zorba/options/versioning";
declare option ver:module-version "1.0";

(:~
 : Returns the record of a document, if the hook provides one.
 :
 : @param $root the root directory the document is opened under.
 : @param $path the path of the document relative to <code>$root</code>.
 : @return the empty sequence (nothing is cached).
 :)
declare %an:nondeterministic function dc:get(
  $root as xs:string,
  $path as xs:string ) as object()?
{
  ()
};
