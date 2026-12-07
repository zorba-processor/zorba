import module namespace ft = "https://zorba-processor.github.io/zorba/modules/full-text";

let $synonyms := ft:thesaurus-lookup( "http://wordnet.princeton.edu",
                                      "marmite",
                                      xs:language("en") )
return $synonyms = "pot"
