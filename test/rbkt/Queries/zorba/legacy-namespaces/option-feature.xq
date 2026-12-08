(: An option in the former options namespace is the option in the current
   one: scripting is disabled, so a block is a syntax error. :)
declare namespace op = "http://zorba.io/options/features";

declare option op:disable "scripting";

{ }
