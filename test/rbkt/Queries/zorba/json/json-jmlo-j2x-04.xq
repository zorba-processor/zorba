import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  {
    "tagName" : "ul",
    "childNodes" : [
      {
        "tagName" : "li",
        "style" : "color:red",
        "childNodes" : [ "First Item" ]
      },
      {
        "tagName" : "li",
        "title" : "Some hover text.",
        "style" : "color:green",
        "childNodes" : [ "Second Item" ]
      },
      {
        "tagName" : "li",
        "childNodes" : [
          {
            "tagName" : "span",
            "class" : "code-example-third",
            "childNodes" : [ "Third" ]
          },
          " Item"
        ]
      }
    ]
  }
let $options := { "json-format" : "JsonML-object" }
return jx:json-to-xml( $json, $options )

(: vim:se et sw=2 ts=2: :)
