(: xqd:xqdoc-content and xqd:xqdoc accept their options element in the
   current namespace and in the former one. :)
import module namespace xqd = "https://zorba-processor.github.io/zorba/modules/xqdoc";

declare namespace xqds = "http://www.xqdoc.org/1.0";

let $module := "module namespace m = 'urn:m'; declare function m:f() { 1 };"
return (
  xqd:xqdoc-content($module,
    <enable xmlns="http://zorba.io/modules/xqdoc-options"><functions>true</functions></enable>)
  //xqds:function/xqds:name/string(),
  xqd:xqdoc-content($module,
    <enable xmlns="https://zorba-processor.github.io/zorba/modules/xqdoc-options"><functions>true</functions></enable>)
  //xqds:function/xqds:name/string(),
  exists(xqd:xqdoc("https://zorba-processor.github.io/zorba/modules/random",
    <enable xmlns="http://www.zorba.io/modules/xqdoc-options"><functions>true</functions></enable>)
  //xqds:function)
)
