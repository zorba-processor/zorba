declare namespace zann = "https://zorba-processor.github.io/zorba/annotations";
declare namespace zwarn = "https://zorba-processor.github.io/zorba/options/warnings";
declare option zwarn:enable "all";
declare option zwarn:error "ZWST0003";

declare %zann:sequential function local:foo()
{
  1
};

local:foo()

