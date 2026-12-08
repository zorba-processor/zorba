(: x:canonicalize accepts its options element in the current namespace and
   in the former one. :)
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";

let $xml := "<a xmlns:n='urn:n'><b xmlns:n='urn:n'/></a>"
return (
  x:canonicalize($xml,
    <options xmlns="http://zorba.io/modules/xml-options"><remove-redundant-ns/></options>),
  x:canonicalize($xml,
    <options xmlns="https://zorba-processor.github.io/zorba/modules/xml-options"><remove-redundant-ns/></options>)
)
