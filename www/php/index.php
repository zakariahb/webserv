<?php 

session_start();

if (isset($_COOKIE["name"]))
    echo "the cookie name is ".$_COOKIE["name"]."<br />";
else 
    echo "the cookie name is not exist<br />";


echo "hello world from index.php<br />";

echo "The method is " . $_SERVER['REQUEST_METHOD'] . "<br /><br />";

// Show PATH_INFO if exists
if (isset($_SERVER['PATH_INFO'])) {
    echo "PATH_INFO: " . $_SERVER['PATH_INFO'] . "<br /><br />";
} else {
    echo "PATH_INFO: not set<br /><br />";
}

// for ($i = 0; $i < 5; $i++) {
//     sleep(1);
// }

if ($_SERVER['REQUEST_METHOD'] == "POST") {
    echo "POST data is : <br />";
    echo "- first_name : " . ($_POST['first_name'] ?? '') . "<br />";
    echo "- last_name : " . ($_POST['last_name'] ?? '') . "<br />";
    echo "- age : " . ($_POST['age'] ?? '') . "<br /><br />";
} 
else if ($_SERVER['REQUEST_METHOD'] == "GET") {
    echo "GET data is : <br />";
    echo "- first_name : " . ($_GET['first_name'] ?? '') . "<br />";
    echo "- last_name : " . ($_GET['last_name'] ?? '') . "<br />";
    echo "- age : " . ($_GET['age'] ?? '') . "<br /><br />";
}

// for($i=0; $i < 7; $i++)
//     sleep(1);
?>


<hr>

<h3>POST Form</h3>
<form action="/index.php" method="POST">
    <label>First name:</label><br />
    <input type="text" name="first_name"><br />

    <label>Last name:</label><br />
    <input type="text" name="last_name"><br />

    <label>Age:</label><br />
    <input type="number" name="age"><br /><br />

    <button type="submit">Send POST</button>
</form>

<hr>

<h3>GET Form</h3>
<form action="/index.php" method="GET">
    <label>First name:</label><br />
    <input type="text" name="first_name"><br />

    <label>Last name:</label><br />
    <input type="text" name="last_name"><br />

    <label>Age:</label><br />
    <input type="number" name="age"><br /><br />

    <button type="submit">Send GET</button>
</form>