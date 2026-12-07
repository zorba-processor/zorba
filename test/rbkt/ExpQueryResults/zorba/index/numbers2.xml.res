<?xml version="1.0" encoding="UTF-8"?>
xs:long 

TEST 1:

<exception>err:XPTY0004 : "xs:integer": search key can not be compared with a key value of a node in index "num:idx-g-h-untyped"</exception>

TEST 2:

 
  <s:integer xmlns:s="https://zorba-processor.github.io/zorba/numbers.xsd">2</s:integer>

TEST 3:

<s:integer xmlns:s="https://zorba-processor.github.io/zorba/numbers.xsd">2</s:integer><untyped>2</untyped>
<s:integer xmlns:s="https://zorba-processor.github.io/zorba/numbers.xsd">2</s:integer><untyped>2</untyped>
<s:integer xmlns:s="https://zorba-processor.github.io/zorba/numbers.xsd">2</s:integer><untyped>2</untyped>
<s:integer xmlns:s="https://zorba-processor.github.io/zorba/numbers.xsd">2</s:integer><untyped>2</untyped>
<exception>err:XPTY0004 : "xs:string": search key can not be compared with a key value of a node in index "num:idx-g-h-untyped"</exception>
