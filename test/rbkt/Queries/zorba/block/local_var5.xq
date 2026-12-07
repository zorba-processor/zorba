declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare variable $x as xs:integer := 1;

declare %ann:sequential function local:f() 
{
  variable $y as xs:integer := 2;
  $x + $y
};


local:f()

