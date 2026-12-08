

declare namespace ann = "https://zorba-processor.github.io/zorba/annotations";

declare %ann:sequential function local:cook() as element(soup)
{
  exit returning "garbage";
};


local:cook()
