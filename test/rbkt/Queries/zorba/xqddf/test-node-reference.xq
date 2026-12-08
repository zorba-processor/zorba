import module namespace ref = "https://zorba-processor.github.io/zorba/modules/reference";

declare namespace zerr = "https://zorba-processor.github.io/zorba/errors";

declare function local:foo($ref as xs:anyURI) {
  ref:dereference($ref) 
};

fn:empty(local:foo(xs:anyURI("sausalito://www.google.com")))
