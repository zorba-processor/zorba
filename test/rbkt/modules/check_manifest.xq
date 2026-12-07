import schema namespace mani = "https://zorba-processor.github.io/zorba/manifest";

declare variable $manifest as xs:string external;

validate strict {
  fn:doc($manifest)
}
