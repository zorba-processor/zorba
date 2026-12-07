import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";

variable $x := dctx:snapshot-id();
variable $i := 0;
while($i < 3)
{
    $i := $i + 1;
};
$x, dctx:snapshot-id()