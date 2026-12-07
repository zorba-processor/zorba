import module namespace r = "https://zorba-processor.github.io/zorba/modules/random";

(: test call to a nondeterministic function in an element constructor :)
element book {
   element title { r:random() ; "Harold and the Purple Crayon" }
}

