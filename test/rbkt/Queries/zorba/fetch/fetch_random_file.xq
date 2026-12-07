(: Fetch a random file from the filesystem :)
import module namespace fetch = "https://zorba-processor.github.io/zorba/modules/fetch";

fetch:content("http://zorba-tests.example.org/random-file", "SOME_CONTENT")
