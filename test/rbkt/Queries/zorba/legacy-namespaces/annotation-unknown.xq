(: An annotation in the former annotations namespace is checked like one in
   the current namespace: an unknown name is an error. :)
declare namespace an = "http://zorba.io/annotations";

declare %an:no-such-annotation function local:f() { 1 };

local:f()
