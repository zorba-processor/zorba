import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";
import module namespace reflection = "https://zorba-processor.github.io/zorba/modules/reflection";

rename node <a/> as "b";
variable $out := dctx:snapshot-id();
variable $in := reflection:eval("dctx:snapshot-id()");
rename node <a/> as "b";
variable $out2 := dctx:snapshot-id();
variable $in2 := reflection:eval("dctx:snapshot-id()");

$out, $in, $out2, $in2