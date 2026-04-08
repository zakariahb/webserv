#!/usr/bin/env python3
import os

# The mandatory CGI response headers
print("Content-Type: text/plain")
print("")

print("======= CGI ENVIRONMENT DUMP =======")

# Loop through all environment variables passed by execve
# Sorting them makes it easier to read in your terminal
for key, value in sorted(os.environ.items()):
    print(f"{key}={value}")

print("====================================")