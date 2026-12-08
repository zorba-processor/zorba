(: The purpose of the query is to the parsing of annotations
   literals. The value will be ignored :)

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential(123, "string literal", 456, "just random") function
local:func() {   1 };

local:func()
