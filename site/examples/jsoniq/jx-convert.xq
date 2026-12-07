(: The json-xml module converts generically between the two models. :)
import module namespace jx = "https://zorba-processor.github.io/zorba/modules/json-xml";

jx:json-to-xml({ "sku": "A1", "qty": 2, "tags": [ "new" ] })
