import module namespace ft = "https://zorba-processor.github.io/zorba/modules/full-text";

(: Valid, but unsupported ISO 639-1 code. :)
ft:is-stop-word-lang-supported( xs:language("zu") )
