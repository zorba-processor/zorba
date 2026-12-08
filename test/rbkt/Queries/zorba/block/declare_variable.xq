declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:test2 () as xs:string
{
  variable $local_variable as xs:string := "result";

  $local_variable
};

local:test2 ()
