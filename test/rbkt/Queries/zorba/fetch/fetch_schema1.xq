(: Fetch a schemas's content :)
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";

fn:parse-xml(
  fetch:content("http://zorba-tests.example.org/modules/theschema", "SCHEMA")
)/*:schema/*:element/@name/data()
