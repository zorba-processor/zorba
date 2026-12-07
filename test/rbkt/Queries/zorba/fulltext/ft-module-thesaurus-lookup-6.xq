import module namespace ft = "https://zorba-processor.github.io/zorba/modules/full-text";

declare ft-option using language "en";

let $synonyms := ft:thesaurus-lookup( "no_such_word" )
return fn:empty( $synonyms )
