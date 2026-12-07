declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:foo() 
{
  1
};

for $x in (1,2,3)
return
  local:foo()

