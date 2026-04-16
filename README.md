*This project has been created as part of the 42 curriculum by aessaadi, amsaq, zalaksya.*

# webserv

## Description

`webserv` is a small HTTP server written in C++98. The goal of the project is to understand how a real web server works by building the main parts manually: configuration parsing, socket setup, event polling, HTTP request parsing, response generation, static file serving, CGI execution, uploads, redirects, and error handling.

This project uses `poll()` to manage multiple clients without creating one process per connection. The server reads one or more `server` blocks from a configuration file, opens the requested listening sockets, matches requests to the right location, and returns the correct response according to the configured rules.

From the current codebase and `default.conf`, the project includes:

- multiple virtual servers and listening ports
- `GET`, `POST`, and `DELETE` handling
- static file serving with MIME type detection
- directory listing with `autoindex`
- custom error pages
- file upload endpoints
- HTTP redirects
- CGI execution for Python and PHP
- simple cookie/session support

## Project Structure

- `config/`: parser and configuration objects for `server` and `location` blocks
- `server/`: socket management, polling loop, and client lifecycle
- `parse/`: request parsing, request context resolution, sessions, and response building
- `www/`: example websites, CGI scripts, error pages, and test assets
- `nginx_test/`: local Nginx setup used to compare behaviour
- `default.conf`: example server configuration used by default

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

Note: the current `Makefile` builds with `-fsanitize=address -g`, so the binary is intended for development and debugging.

### Run

Run with the default configuration:

```bash
./webserv
```

Run with a custom configuration file:

```bash
./webserv path/to/config.conf
```

### Default Ports

The provided `default.conf` defines servers on:

- `127.0.0.1:8081`
- `127.0.0.1:8082`
- `127.0.0.1:8084`
- `127.0.0.1:8087`
- `*:8083`

### Quick Tests

Open a page in the browser:

```bash
http://127.0.0.1:8081/
```

Test a static page:

```bash
curl http://127.0.0.1:8081/static
```

Test autoindex:

```bash
curl http://127.0.0.1:8083/
```

Test redirect:

```bash
curl -i http://127.0.0.1:8081/redirect
```

Test CGI:

```bash
curl http://127.0.0.1:8081/cgi-bin/index.py
curl http://127.0.0.1:8087/index.php
```

Test upload:

```bash
curl -X POST --data-binary @README.md http://127.0.0.1:8084/upload
```

### Nginx Comparison Setup

The repository also contains an `nginx_test/` folder with helper targets:

```bash
make srv
make srv-exec
make srv-down
```

This can be useful when comparing your server behaviour with Nginx during testing.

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

See [`default.conf`](/goinfre/aessaadi/webserv/default.conf) for a complete example.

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
<!-- - Beej's Guide to Network Programming: sockets, binding, listening, and polling -->
- `man 2 socket`, `man 2 bind`, `man 2 listen`, `man 2 accept`, `man 2 poll`, `man 2 recv`, `man 2 send`

AI usage in this repository for this delivery:

- AI was used to draft and refine this `README.md`.
- The AI help was limited to documentation work: organizing sections, rewriting explanations in simple English, and turning the existing codebase and configuration into user-facing instructions.
- The source code remains the main reference for implementation details, especially in [`config/`](/goinfre/aessaadi/webserv/config), [`server/`](/goinfre/aessaadi/webserv/server), and [`parse/`](/goinfre/aessaadi/webserv/parse).

## Notes

- Some example routes depend on local binaries such as `/usr/bin/python3` and `/usr/bin/php-cgi`, as configured in `default.conf`.
- The project contains several example websites and test assets inside `www/`.
- If you change ports, roots, CGI paths, or upload paths, update your configuration file before running the server.
