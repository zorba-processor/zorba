import module namespace zorba = "https://zorba-processor.github.io/zorba/modules/reference";

declare variable $input-context external;

let $persons := doc($input-context)/site/people
for $person in $persons
return zorba:dereference(zorba:reference($person))

