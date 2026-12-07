import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";

declare function local:foo()
{
  variable $a;
  1
};

dctx:snapshot-id(), local:foo(), dctx:snapshot-id()