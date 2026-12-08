import module namespace doc = "https://zorba-processor.github.io/zorba/modules/store/documents";

import module namespace j = "https://zorba-processor.github.io/zorba/modules/json-xml";

j:xml-to-json(
  doc:document("meat_poultry.xml")/root/row,
  { "json-format" : "JsonML-array" }
)
