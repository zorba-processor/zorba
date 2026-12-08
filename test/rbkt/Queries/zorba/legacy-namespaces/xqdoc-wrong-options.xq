(: An element other than opt:enable is a type error. :)
import module namespace xqd = "https://zorba-processor.github.io/zorba/modules/xqdoc";

xqd:xqdoc-content("module namespace m = 'urn:m';",
  <options xmlns="http://zorba.io/modules/xml-options"/>)
