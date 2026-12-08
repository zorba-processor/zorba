
declare namespace op = "https://zorba-processor.github.io/zorba/options/features";

declare option op:disable "scripting";


try { 1 } catch * { delete node <a/> }


