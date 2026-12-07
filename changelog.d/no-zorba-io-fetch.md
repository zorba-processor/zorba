### Security

- Never fetch a module or schema from a `zorba.io` or `www.zorba.io` URL over
  HTTP, HTTPS or FTP, under any security policy: the domain has no DNS and
  expires on 2027-02-15. The import fails with XQST0059 and the hint says the
  module is not installed.
