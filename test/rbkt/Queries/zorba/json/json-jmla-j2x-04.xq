import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

let $json :=
  [ "ul",
    [ "li",
      { "style" : "color:red" },
      "First Item"
    ],
    [ "li",
      {
        "title" : "Some hover text.",
        "style" : "color:green"
      },
      "Second Item"
    ],
    [ "li",
      [ "span",
        { "class" : "code-example-third" },
        "Third"
      ],
      " Item"
    ]
  ]
let $options := { "json-format" : "JsonML-array" }
return jx:json-to-xml( $json, $options )

(: vim:se et sw=2 ts=2: :)
