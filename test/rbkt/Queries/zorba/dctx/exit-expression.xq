import module namespace dctx = "https://zorba-processor.github.io/zorba/modules/dctx";
declare namespace an = "https://zorba-processor.github.io/zorba/annotations";

declare %an:sequential function local:test()
{
    exit returning dctx:snapshot-id();
};

dctx:snapshot-id(), local:test(), dctx:snapshot-id()