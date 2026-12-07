declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

{
  %ann:nonassignable variable $var := 3;

  $var := 5;
  $var
}

