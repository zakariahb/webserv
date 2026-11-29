*This project has been created as part of the 42 curriculum by aessaadi, amsaq, zalaksya.*

# webserv

## Description

`webserv` is an HTTP 1.0 server written in C++98. The goal of the project is to understand how a real web server works by building the main parts manually: configuration parsing, socket setup, event polling, HTTP request parsing, response generation, static file serving, CGI execution, uploads, redirects, and error handling.

This project uses `poll()` to manage multiple clients without creating one process per connection. The server reads one or more `server` blocks from a configuration file, opens the requested listening sockets, matches requests to the right location, and returns the correct response according to the configured rules.

From the current codebase and `default.conf`, the project includes:

- multiple virtual servers and listening ports.
- `GET`, `POST`, and `DELETE` handling.
- static file serving with MIME type detection.
- directory listing with `autoindex`.
- custom error pages.
- file upload endpoints.
- HTTP redirects.
- CGI execution for Python and PHP.
- simple cookie/session support.
- Client timeout when there is no action x seconds ago.


### Limitations

- HTTP/1.1 features (chunked transfer, keep-alive) are not supported
- HTTPS / TLS is not supported
- CGI timeout is fixed (60 seconds)


## Instructions

### Requirements

- `c++`
- `make`
- a Unix-like environment
- `python3` for Python CGI endpoints
- `php-cgi` for PHP CGI endpoints

### Build

```bash
make
```

This creates the executable:

```bash
./webserv
```

### Run

Run with the default configuration:

```bash
./webserv
```

Run with a custom configuration file:

```bash
./webserv path/to/config.conf
```


<!-- ### Quick Tests

Open a page in the browser:

```bash
http://127.0.0.1:8081/
```
---
Test a static page:

```bash
curl http://127.0.0.1:8081/static
```
---
Test autoindex:

```bash
curl http://127.0.0.1:8081/
```
---
Test redirect:

```bash
curl -i http://127.0.0.1:8081/redirect
```
---
Test CGI:

```bash
http://127.0.0.1:8087/index.py
http://127.0.0.1:8087/index.php
```
*test `POST` and `GET` in the browser.*

---
Test upload, Open this page in the browser:

```bash
http://127.0.0.1:8084/upload.html
```
Select a file and click upload button.

---

Test DELETE method:

```bash
telnet localhost 8081
```
type the command above tghen press ENTER:
```bash
DELETE /uri/you/wish/to/delete HTTP/1.0
```
*Note: to delete a file, its parent folder should have eXecute and Write permissions.* 

---

Test sessions management:
open the url in the browser

```bash
http://127.0.0.1:8081/session
```
`login.html` / `logout.html` / `index.html` will demonstrate our example of sessions management.

-->

## Configuration Overview

The configuration format supports classic directives such as:

- `listen`
- `root`
- `index`
- `autoindex`
- `client_max_body_size`
- `error_page`
- `allowed_methods`
- `return`
- `upload`
- `upload_path`
- `cgi`

See `default.conf` for a complete example.



## Resources

Classic references related to HTTP servers and CGI:

- RFC 1945: Hypertext Transfer Protocol (HTTP/1.0):
  - HTTP Message
  - Request
  - Response
  - Method Definitions (GET, POST)
  - Header Field Definitions
- RFC 3875: The Common Gateway Interface (CGI) Version 1.1
- Nginx documentation: configuration, location matching, redirects, and error pages
- MDN Web Docs: HTTP methods, status codes, headers, MIME types, and cookies
- `man 2 socket`, `man 2 bind`, `man 2 listen`, `man 2 accept`, `man 2 poll`, `man 2 recv`, `man 2 send`



## Notes

- Some example routes depend on local binaries such as `/usr/bin/python3` and `/usr/bin/php-cgi`, as configured in `default.conf`.
- The project contains several example websites and test assets inside `www/`.
- If you change ports, roots, CGI paths, or upload paths, update your configuration file before running the server.
