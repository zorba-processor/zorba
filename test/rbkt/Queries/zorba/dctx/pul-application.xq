import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";
variable $x := <x/>;
variable $y := dctx:snapshot-id();
rename node $x as "y";
$y, dctx:snapshot-id()