import module namespace ft = "https://zorba-processor.github.io/zorba/modules/full-text";

declare ft-option using language "en";

let $synonyms := ft:thesaurus-lookup( "http://wordnet.princeton.edu",
                                      "marmite" )
return $synonyms = "pot"
