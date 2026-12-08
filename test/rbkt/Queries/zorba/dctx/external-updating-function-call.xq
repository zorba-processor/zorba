import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";
import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";

variable $y := dctx:snapshot-id();
doc:put("foo", document { <foo>bar</foo> });
$y, dctx:snapshot-id()