# Alang

PHP-like interpreter written in C++17.

## Build

    g++ -std=c++17 -O3 -march=native -flto -Wall -Wextra -Wpedantic -o prog main.cpp lexer.cpp parser.cpp interpreter.cpp vm.cpp http.cpp mysql.cpp fs.cpp -lssl -lcrypto -l:libmysqlclient.so.21

## Run

Run the built-in demo:

    ./prog

Run a source file:

    ./prog program.alang

Dump the tokens for a source file (or the demo when no file is given):

    ./prog --tokens program.alang

## Language

Types: `int`, `float`, `double`, `string` / `str`, `bool`, `char`, `void`.

Declarations and assignment:

    int a = 15;
    float c = 14.3;
    string s = "hello";
    a = 35;

Constants require an initializer and cannot be reassigned:

    const int limit = 100;
    const name = "Alang";

Functions with parameters and return values. Parameters can use C-style types, `$` sigils, or a mix of both:

    int add(int a, int b) { return a + b; }
    function add($a, $b) { return $a + $b; }
    function mixed(int a, $b) { return a + $b; }

`var` infers a fixed type from the initializer. Reassigning a different type is rejected:

    var s = "qq";
    var num = 13.5;
    var fn = function () { return 1; };

A `$` sigil is part of the variable name, so `$name` and `name` are separate variables with separate values:

    $name = "eeeeeeee";
    string name = "aaa";
    println($name);
    println(name);

A `$`-prefixed assignment declares the variable implicitly, with the type fixed from the first value, just like `var`:

    $score = 10;
    $label = "alang";
    $double = function (int n) { return n * 2; };

PHP-style classes with properties, constants, methods, visibility, constructors, and static members:

    class Point {
        public $x = 0;
        private $y = 0;
        const ORIGIN = "zero";

        function __construct($a, $b) {
            $this->x = $a;
            $this->y = $b;
        }

        public function sum() { return $this->x + $this->y; }
        static function describe() { return "a point"; }
    }

    var p = new Point(3, 4);
    println(p->sum(), Point::ORIGIN, Point::describe());

`__construct` runs on `new`; `__destruct` runs when the object is released (scope exit, or program end):

    class Resource {
        function __construct() { println("open"); }
        function __destruct() { println("close"); }
    }

Inheritance accepts PHP `extends`, C++ `: public Base`, and `extend`. `parent::` calls base methods:

    class Dog extends Animal {
        function speak() { return parent::speak() + " woof"; }
    }

Namespaces with C++-style `using namespace` and `Name::member` lookup:

    namespace stD {
        class Vec { }
        function hello() { return "hi"; }
        const PI = 3;
    }
    using namespace stD;
    var v = new Vec();
    println(stD::PI, hello(), PI);


## Filesystem

The `File` class gives open/read/write/close with modes like `r`, `w`, `a`, `rb`, `wb`: `open(path, mode)`, `close()`, `read(size)`, `readAll()`, `readLine()`, `write(data)`, `seek(pos)`, `tell()`, `eof()`, `flush()`, `isOpen()`, `path()`. Global helpers: `file_exists(path)`, `file_delete(path)`, `file_size(path)`, `list_dir(path)` (returns an array), `mkdir(path)`, `copy_file(src, dst)`, `rename_file(src, dst)`:

    var f = new File();
    if (f->open("test.txt", "w")) {
        f->write("hello\n");
        f->close();
    }
    println(file_size("test.txt"));

## Collections, switch and exceptions

Arrays and maps use `[...]` and `{"key": value}` literals with `[]` indexing. `len(x)` and methods `size()`, `push()`, `get()`, `set()`, `join()`, `keys()`, `values()`, `has()`, `remove()` are available. `foreach` comes in value and key/value forms; strings are iterable too:

    var a = [1, 2, 3];
    for (x in a) { println(x); }
    var m = {"a": 1};
    for (k, v in m) { println(k, v); }

`switch` supports `case`, `default`, `break` and fall-through. Exceptions use `throw`, `try`, `catch (name)` and optional `finally`:

    try { throw "oops"; }
    catch (e) { println(e); }
    finally { println("cleanup"); }

## Structs

C++-style `struct` declarations are supported. Members are public by default (fields do not need a `$` sigil, though `$` names are accepted). Structs may have methods, constructors, destructors and inheritance, and are instantiated with `new`:

    struct Point {
        int x = 0;
        int y = 0;
        function sum() { return $this->x + $this->y; }
    }
    var p = new Point();
    p->x = 3;
    p->y = 4;
    println(p->sum());

## MySQL

A native MySQL/MariaDB client is built in (requires the client runtime library). Use `new MySQL()`, then `connect(host, user, password, database, port)`, `query(sql)`, `escape(str)`, `lastError()`, `insertId()`, `affectedRows()`, `ping()` and `close()`. `query()` returns a result with `columns()`, `rows()`, `affectedRows()`, `insertId()`, `fetch()` (returns a row) and `each(function(row))`. Rows expose `get(name)`, `get(index)` and `size()`.

With `async`/`await`, each worker gets its own interpreter. A MySQL connection is bound to the thread that created it — create, use and close it **inside the worker**, and return only data (strings/numbers), not the connection object itself. Passing a connection to another thread returns `false`/`void` with a clear `lastError()` instead of undefined behavior:

    async function fetchName() {
        var db = new MySQL();
        db->connect("127.0.0.1", "fantom", "123456", "test", 3306);
        var row = db->query("SELECT name FROM users LIMIT 1")->fetch();
        var name = row->get("name");
        db->close();
        return name;
    }
    var future = fetchName();
    println(await future);

    var db = new MySQL();
    if (db->connect("127.0.0.1", "root", "", "test", 3306)) {
        var res = db->query("SELECT id, name FROM users");
        var row = res->fetch();
        println(row->get("name"));
        db->close();
    }

## Web library

An Express.js-style HTTP server is built in. Each request is handled on its own OS thread with an isolated interpreter copy. `Server` supports `get`/`post`/`put`/`del`/`listen`; `Request` provides `method()`, `path()`, `query()`, `body()`, `header()`, `headers()`, `cookie()`, `cookies()`, `form()`, `param()`, `file()`, `files()`; `Response` provides `status()`, `send()`, `json()`, `setHeader()`, `getHeader()`, `removeHeader()`, `setCookie()`, `getCookie()`, `removeCookie()`, `sendFile()`, `redirect()`; uploaded files expose `filename()`, `contentType()`, `size()`, `data()`, `save()`:

    var app = new Server();
    app->get("/", function (req, res) {
        res->send("Hello!");
    });
    app->listen(8080);

HTTPS is supported too — call `app->secure(certPath, keyPath)` before `listen(port)`. Server control methods: `limit(n)` caps simultaneous connections (extra requests get 503), `connections()` / `served()` report activity, and `close()` shuts the listener down. See `demo/web/` for HTTP, HTTPS, upload and download examples.

Concurrency with true OS threads. `async function` calls return a future immediately, `await` unwraps it, and `Thread` runs a function on its own thread:

    async function work(int n) { return n * 2; }
    var future = work(21);
    println(await future);

    function job(int n) { return n * 2; }
    var t = new Thread(job);
    t->start(21);
    println(t->join());

Each thread gets an isolated copy of the interpreter state, so there are no data races on shared variables.

Control flow: `if` / `else` / `else if`, `while`, `for`, `break`, `continue`.

Loops also accept Rust-style forms. `for { }` and `while { }` are infinite loops that exit with `break`, and conditions do not need parentheses:

    for {
        if (done) { break; }
    }
    while count < 10 {
        count = count + 1;
    }
    for count < 10 {
        count = count + 1;
    }

Operators: `=`, `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `>`, `>=`, `<`, `<=`, `!`, `&&`, `||`.
Strings concatenate with `+` or the PHP-style `.` operator (`"a" . 1`).
String literals support `\n`, `\t`, `\r`, `\\`, `\"` and `\'` escapes.

Double-quoted strings interpolate `$name` and `${name}` variables at evaluation time:

    $name = "Alang";
    println("hello $name", "size ${name}"); // hello Alang size Alang

Use `\$` for a literal dollar sign (`"$100"` is already literal since digits cannot start a name). Single-quoted strings are never interpolated.
Source comments use double-slash, hash, or slash-star delimiters.
Built-in output functions: `print`, `echo`, `println`.

See `demo/` for runnable programs that exercise the supported syntax.

## Tests

The regression suite covers literals, variables, operators, control flow, functions, closures, classes, inheritance, namespaces, destructors, threads/async, and error cases, plus randomized fuzz inputs. It checks exact output, exit codes and sanitizer reports:

    g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fsanitize-recover=all \
        -o alang_test main.cpp lexer.cpp parser.cpp interpreter.cpp vm.cpp
    python3 tests/run.py ./alang_test
