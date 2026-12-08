import module namespace map = "https://zorba-processor.github.io/zorba/modules/unordered-maps";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:nonsequential function local:foo() 
{
  map:create("mymap", xs:QName("xs:integer"));
};

local:foo()
