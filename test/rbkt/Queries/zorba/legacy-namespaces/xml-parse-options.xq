(: x:parse accepts its options element in the current namespace and in the
   former one, written with an xmlns attribute. :)
import module namespace x = "https://zorba-processor.github.io/zorba/modules/xml";
import schema namespace opt = "http://zorba.io/modules/xml-options";

x:parse("<a/><b/>",
  <options xmlns="http://zorba.io/modules/xml-options">
    <parse-external-parsed-entity/>
  </options>),
x:parse("<c/><d/>",
  <options xmlns="https://zorba-processor.github.io/zorba/modules/xml-options">
    <parse-external-parsed-entity/>
  </options>)
