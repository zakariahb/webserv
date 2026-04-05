<?php
// 1. Send the header
header("Content-Type: text/html");

// 2. Access environment (C++ server sets these)
$method = $_SERVER['REQUEST_METHOD'];
$content_length = $_SERVER['CONTENT_LENGTH'] ?? 0;

echo "<h1>PHP CGI Test</h1>";
echo "<p>Method: $method</p>";

// 3. Read the raw POST body
if ($method === "POST") {
    $body = file_get_contents('php://input');
    echo "<h3>Post Body Received:</h3>";
    echo "<pre>" . htmlspecialchars($body) . "</pre>";
} else {
    echo "<p>Not a POST request.</p>";
}
?>