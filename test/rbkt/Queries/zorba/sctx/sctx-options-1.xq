declare namespace op = "http://www.zorba-xquery.org/options";

import module namespace sctx = "https://zorba-processor.github.io/zorba/modules/sctx";

declare option op:trace "disable";
declare option op:blub "foo";

sctx:option(xs:QName("op:trace"))
