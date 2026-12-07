import module namespace x = "https://zorba-processor.github.io/zorba/modules/xqdoc";
import schema namespace xqds = "http://www.xqdoc.org/1.0";

exists(validate lax { x:xqdoc("http://www.zorba-xquery.com/modules/http-client")  })
