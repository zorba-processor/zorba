(: Lists restricted from a list with an enumeration: each type checks the
   value against its own enumeration, or the base one it inherits, and a union
   with a restricted list member does the same. :)
import schema default element namespace "urn:zorba:test:list-enumeration" at "list-enumeration.xsd";

declare namespace err = "http://www.w3.org/2005/xqt-errors";

declare function local:check($e as element()) as xs:string
{
  try {
    let $v := validate strict { $e }
    return string-join(for $a in data(($v, $v/@v)[last()]) return string($a), ",")
  }
  catch err:XQDY0027 { "invalid" }
};

string-join((
  local:check(<base>1 2</base>),
  local:check(<base>3.0 4</base>),
  local:check(<base>5 6</base>),
  local:check(<narrow>3 4.00</narrow>),
  local:check(<narrow>1 2</narrow>),
  local:check(<length>1 2</length>),
  local:check(<length>5 6</length>),
  local:check(<union>3 4</union>),
  local:check(<union>2026-12-06</union>),
  local:check(<union>1 2</union>),
  local:check(<att v="3 4"/>),
  local:check(<att v="1 2"/>)
), "|")
