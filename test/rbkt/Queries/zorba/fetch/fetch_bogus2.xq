(: Fetch a valid module URI but as SOME_CONTENT :)
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";

fetch:content("http://zorba-tests.example.org/modules/ext", "SOME_CONTENT")
