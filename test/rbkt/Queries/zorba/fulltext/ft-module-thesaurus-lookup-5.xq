import module namespace ft = "https://zorba-processor.github.io/zorba/modules/full-text";

let $synonyms := ft:thesaurus-lookup( "http://wordnet.princeton.edu",
                                      "breakfast",
                                      xs:language("en"),
                                      "USE",
                                      2, 2 )
return $synonyms = "nourishment"
