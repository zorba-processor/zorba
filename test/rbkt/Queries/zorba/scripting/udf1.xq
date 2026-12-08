import module namespace x = "https://zorba-processor.github.io/zorba/modules/unordered-maps";

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:foo()
{
  if (fn:true())
  then
  {
    variable $req := <a/>;
    variable $result := x:create("first",
                                 fn:QName("http://www.w3.org/2001/XMLSchema", "xs:integer"));

    $result
  }
  else
  ()
};


let $x := local:foo()
return $x
