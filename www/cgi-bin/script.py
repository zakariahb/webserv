#!/usr/bin/python3
import sys
import os

# 1. CGI scripts MUST print headers first, followed by a blank line
print("Content-Type: text/html\r\n\r\n")

# 2. Access the environment variables your C++ server set
method = os.environ.get("REQUEST_METHOD", "UNKNOWN")
content_length = int(os.environ.get("CONTENT_LENGTH", 0))

print(f"<h1>Python CGI Test</h1>")
print(f"<p>Method: {method}</p>")
print(f"<p>Expected Bytes: {content_length}</p>")

# 3. Read the body from the pipe (stdin)
if content_length > 0:
    # We read exactly the number of bytes specified in the header
    body = sys.stdin.read(content_length)
    print("<h3>Post Body Received:</h3>")
    print(f"<pre>{body}</pre>")
else:
    print("<p>No body data received.</p>")