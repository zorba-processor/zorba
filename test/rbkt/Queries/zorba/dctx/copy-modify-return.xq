import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";
variable $x := <x/>;
variable $y := dctx:snapshot-id();
variable $z := 
  copy $copy := $x
  modify rename node $copy as "y"
  return $copy;
$y, dctx:snapshot-id()