
declare namespace op = "https://zorba-processor.github.io/zorba/options/features";

declare option op:disable "scripting";


try { delete node <a/> } catch * { 1 }
