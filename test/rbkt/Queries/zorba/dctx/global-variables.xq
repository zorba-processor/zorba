import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";

declare variable $x := 0;
variable $y := dctx:snapshot-id();
$x := 1;
$y, dctx:snapshot-id()