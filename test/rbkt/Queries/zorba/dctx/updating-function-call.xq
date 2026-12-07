import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";

declare variable $x := <x/>;
declare updating function local:update()
{
  rename node $x as "y"
};

variable $y := dctx:snapshot-id();
local:update();
$y, dctx:snapshot-id()