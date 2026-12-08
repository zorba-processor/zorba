(: x:parse-html of the empty sequence is the empty sequence; of the empty
   string, a document node without children. :)
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";

<result>
  <empty-sequence>{ empty(x:parse-html(())) }</empty-sequence>
  <document>{ x:parse-html("") instance of document-node() }</document>
  <children>{ count(x:parse-html("")/node()) }</children>
</result>
