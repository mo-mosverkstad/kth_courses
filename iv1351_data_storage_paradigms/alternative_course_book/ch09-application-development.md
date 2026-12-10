# Chapter 9 — Application Development

> Silberschatz, Korth & Sudarshan, *Database System Concepts*, 7th ed. · Part Three: Application Design and Development · pp. 403–462
> **IV1351 relevance:** **Supporting.** Project 3 (JDBC application): application architecture layers, DAO / ORM, connection pooling, and application security (SQL injection, XSS, CSRF, authentication).
> **Main course book:** Elmasri & Navathe [Ch 10](../course_book/ch10-sql-programming-techniques.md), [Ch 11](../course_book/ch11-web-database-programming-php.md) (web programming in PHP) and [Ch 30](../course_book/ch30-database-security.md) (security, SQL injection, encryption).

## At a glance

- Almost all use of a database happens **indirectly, through application programs**. The two dominant user interfaces are the **web** and **mobile apps** (p. 403).
- A typical application has a **front end** (user interface), a **middle layer** of "business logic", and a **back end** that talks to the database. Old client–server GUIs gave user machines direct database access, which was a security risk and made every update a mass reinstall (p. 404).
- **Web fundamentals**: URLs, HTML and forms, HTTP `get` vs `post`, and the fact that HTTP is **connectionless**. Sessions are therefore rebuilt from a **cookie** holding a random session identifier (pp. 405–411).
- **Java servlets** (`HttpServlet`, `doGet`/`doPost`, `HttpSession`, life cycle `init` → `service` → `destroy`) are the book's main back-end technology. JSP, PHP and the Python **Django** framework are the alternatives (pp. 411–421).
- **Client-side code** (JavaScript, the DOM, Ajax with JSON) calls back-end **web services**, mostly **REST**. HTML5 local storage and IndexedDB support disconnected operation. Mobile apps and Progressive Web Apps are compared (pp. 421–429).
- Large applications are split into **presentation (MVC) / business-logic / data-access layers**. The data-access layer often uses an **object-relational mapping** such as **Hibernate** (Java, JPA) or the **Django ORM** (pp. 429–434).
- **Performance** comes from **connection pooling**, query-result and page **caching** (memcached, Redis), and many **application servers in parallel** in front of one shared database (pp. 434–437).
- **Security** covers SQL injection (use **prepared statements**), XSS and XSRF/CSRF, password leakage, two-factor authentication and single sign-on, application-level authorization, audit trails and privacy. **Encryption** covers symmetric (AES) and public-key schemes, encryption inside the database, challenge–response, digital signatures and certificates (pp. 437–453).

## Section by section

### Chapter introduction

- Practically all use of databases occurs from within application programs, so almost all user interaction with databases is indirect. The chapter studies tools and technologies for building interactive applications that store and retrieve data in databases (p. 403).
- Road map: application programs and UIs (9.1), web technologies (9.2), Java Servlets (9.3), other frameworks (9.4), client-side code with JavaScript and mobile apps (9.5), application architectures (9.6), performance (9.7), application security (9.8) and encryption (9.9) (p. 403).

### 9.1 Application Programs and User Interfaces

- Very few people use a query language directly. They use an **application program** with a user interface at the front end and a database at the back end. It takes input, typically through forms, enters or extracts data, and displays output (p. 403).
- Example: a **university registration system** first authenticates you by user name and password, then uses your identity to show your name and registered courses, and offers interfaces to register and to query course and instructor information. Organizations automate sales, purchases, accounting, payroll, HR and inventory this way (pp. 403–404).
- Applications may run without being visible: a news site customizes a page per user, for instance from the history of articles browsed, by running an application program (p. 404).
- A typical application has three parts (p. 404):
  - a **front-end** component, which deals with the user interface;
  - a **back-end** component, which communicates with a database;
  - a **middle layer** containing **business logic**: code that executes specific requests for information or updates, enforcing business rules such as which actions carry out a task or who may carry out which task.
- History: airline reservation applications date from the 1960s on mainframes with terminals. PCs led to GUI applications whose code ran on the PC and talked directly to a shared database, the **client–server architecture** (p. 404). It had two drawbacks:
  1. user machines had **direct access to the database**, a security risk;
  2. any change to the application or database required **all copies on individual computers** to be updated together.
- Two approaches evolved to avoid these problems (pp. 404–405):
  - **Web browsers as a universal front end.** HTML is standardized and independent of OS and browser, so no application-specific software has to be installed. Sophisticated interfaces are built with **JavaScript**, which runs in a safe mode and is downloaded transparently. Requests go to a web server, which runs a back-end application program written with Java servlets, JSP, ASP, PHP, Python and so on.
  - **Applications installed on (mainly mobile) devices** that talk to back-end applications through an **API** and have no direct database access. The back end provides services including authentication and ensures users only access what they are authorized for. Motivations: a display customized for small screens, and downloading large application code over a fast network rather than on each page access over a slow or expensive mobile network.
- With heavy use of JavaScript the two approaches have converged. The back end often exposes one API used by a web front end with JavaScript and by several mobile platforms (primarily Android and iOS) (p. 405).

### 9.2 Web Fundamentals

- A review of the technology behind the World Wide Web for readers unfamiliar with it (p. 405).

**9.2.1 Uniform Resource Locators**

- A **uniform resource locator (URL)** is a globally unique name for each document accessible on the web, e.g. `http://www.acm.org/sigmod` (p. 405).
- The first part says how to access the document: `http` is the HyperText Transfer Protocol; `https` is the secure version and is the preferred mode today. The second part names a machine with a web server. The rest is the path name of the file or another unique identifier within that machine (pp. 405–406).
- A URL can identify a **program** plus arguments: `https://www.google.com/search?q=silberschatz` runs the program `search` on `www.google.com` with argument `q=silberschatz`. The program returns an HTML document, which the web server sends back to the front end (p. 406).

**9.2.2 HyperText Markup Language**

- Figure 9.1 shows a table in HTML (p. 406):

```html
<html>
<body>
<table border>
<tr> <th>ID</th>    <th>Name</th>    <th>Department</th> </tr>
<tr> <td>00128</td> <td>Zhang</td>   <td>Comp. Sci.</td> </tr>
<tr> <td>12345</td> <td>Shankar</td> <td>Comp. Sci.</td> </tr>
<tr> <td>19991</td> <td>Brandt</td>  <td>History</td> </tr>
</table>
</body>
</html>
```

- Every page is enclosed in `html`, the body in `body`. A `table` contains rows (`tr`). Header cells use `th`, regular cells `td` (pp. 406–407).
- Figure 9.3 is the **person-query form** used throughout the chapter (p. 407):

```html
<html>
<body>
<form action="PersonQuery" method=get>
Search for:
<select name="persontype">
    <option value="student" selected>Student </option>
    <option value="instructor"> Instructor </option>
</select> <br>
Name: <input type=text size=20 name="name">
<input type=submit value="submit">
</form>
</body>
</html>
```

- The `action` attribute says that on submit the form data go to the (relative) URL `PersonQuery`. The web server is configured to invoke an application program for that URL with the user's values for `persontype` and `name`. The program generates an HTML document that is sent back (p. 407).
- **`get` vs `post`** (pp. 407–408). `get` encodes the values in the URL (`…/search?q=silberschatz`). `post` requests `https://www.google.com` and sends the parameter values as part of the HTTP protocol exchange. Figure 9.3 uses `get`.
- Graphical HTML editors exist. **Stylesheets** alter how constructs are displayed. The **cascading stylesheet (CSS)** standard lets one stylesheet give many pages a uniform look (p. 408).
- **HTML5** (released 2014) adds input types (p. 408):
  - date and time pickers: `<input type="date" name="abc">`, `<input type="time" name="xyz">`, with optional `min` and `max`;
  - file selection: `<input type="file" name="xyz">`;
  - input constraints (min, max, regular-expression format, …). `<input type="number" name="start" min="0" max="55" step="5" value="0">` allows 0, 5, 10, …, 55 with default 0.

**9.2.3 Web Servers and Sessions**

- A **web server** accepts requests from a browser and returns results as HTML documents, communicating via HTTP. Its most important feature is executing programs with user-supplied arguments and returning the results as HTML, so it can act as an intermediary to many information services (pp. 408–409).
- The **common gateway interface (CGI)** standard defines how a web server communicates with application programs. The application usually talks to a database server through ODBC, JDBC or other protocols (p. 409).
- Figure 9.5 is a **three-layer** architecture: web server, application server, database server. Multiple server levels add overhead, and CGI starts a **new process per request**, which adds even more. Most applications therefore use a **two-layer** architecture (Figure 9.6) where web and application servers are combined (pp. 409–410).
- **HTTP is connectionless.** A connection is created for a request and may be closed afterwards; the next request may come over a new connection. In contrast, logging on to a computer or connecting with ODBC/JDBC creates a **session** whose information is kept until it ends. HTTP is connectionless because computers limit simultaneous connections, and many sites holding connections open to one server would exceed that limit and deny service (pp. 409–410).
- Footnote 1: connections may be kept open briefly for reuse, but applications must assume a connection may close as soon as a request is serviced (p. 410).
- Applications still need sessions, e.g. to authenticate **once per session**. Extra information is stored at the client and returned with each request, and extra information is kept at the server (p. 410).
- A **cookie** is a small piece of text containing identifying information, with an associated name. Example: google.com sets a cookie `prefs` encoding preferred language and answers per page. **A domain can retrieve only the cookies it has set**, and cookie names can be reused across domains (p. 410).
- **Session tracking**: generate a session identifier (usually a random number not in use), send it in a cookie named e.g. `sessionid`, and store it at the server. On each request the server asks for that cookie. A missing or unknown value means the request is not in a current session; a matching value means it is (pp. 410–411).
- For secure identification, set the cookie only **after authentication** (p. 411). Footnote 2: storing the user identifier itself in a cookie (e.g. `userid`) is a security risk because a malicious user can change it and masquerade as someone else. A random identifier **from a large space** makes masquerading highly improbable; a **sequentially generated** identifier would be susceptible to it.
- Low-security sites (public news sites) may keep cookies permanently. Higher-security applications **invalidate** the session after a time-out or on logout. Invalidating just drops the identifier from the server's list of active sessions (p. 411).

### 9.3 Servlets

- The **Java servlet specification** defines an API between the web/application server and the application program. `HttpServlet` implements it; specific servlets are subclasses. "Servlet" often means a Java class implementing the interface. Footnote 3: the interface also supports non-HTTP requests (p. 411).
- Servlet code is loaded when the server starts or when a request for that servlet arrives. Its task is to process the request, possibly accessing a database, and dynamically generate an HTML page (p. 411).

**9.3.1 A Servlet Example**

- Figure 9.7 implements the form of Figure 9.3. The annotation `@WebServlet("PersonQuery")` tells the server which URL the servlet handles. The form uses `get`, so `doGet()` is invoked (pp. 412–413):

```java
import java.io.*;
import javax.servlet.*;
import javax.servlet.http.*;

@WebServlet("PersonQuery")
public class PersonQueryServlet extends HttpServlet {
    public void doGet(HttpServletRequest request,
                      HttpServletResponse response)
        throws ServletException, IOException
    {
        response.setContentType("text/html");
        PrintWriter out = response.getWriter();
        ... check if user is logged in ...
        out.println("<HEAD><TITLE> Query Result</TITLE></HEAD>");
        out.println("<BODY>");

        String persontype = request.getParameter("persontype");
        String name = request.getParameter("name");
        if(persontype.equals("student")) {
            ... code to find students with the specified name ...
            ... using JDBC to communicate with the database ..
            ... Assume ResultSet rs has been retrieved, and
            ... contains attributes ID, name, and department name
            String headers = new String[]{"ID", "Name", "Department Name"};
            Util::resultSetToHTML(rs, headers, out);
        }
        else {
            ... as above, but for instructors ...
        }
        out.println("</BODY>");
        out.close();
    }
}
```

  The `...` lines are the book's placeholders, not Java. `String headers = new String[]…` and `Util::resultSetToHTML` are printed so in the book; valid Java would be `String[] headers` and `Util.resultSetToHTML`.
- **Each request runs in a new thread**, so requests are handled in parallel. Form values and cookies arrive in an `HttpServletRequest` object; the reply goes through an `HttpServletResponse` object (p. 413).
- `doGet()` reads `persontype` and `name` with `request.getParameter()` and runs a JDBC query (details in Section 5.1.1.5). The result is printed as HTML to a `PrintWriter` obtained from `response` (p. 413).
- Figure 9.8 prints a `ResultSet` as an HTML table, using JDBC metadata for the column count. Column headers are passed in because database column names may not suit display (pp. 413–414):

```java
import java.io.*;
import javax.servlet.*;
import javax.servlet.http.*;

public class Util {
    public static void resultSetToHTML(ResultSet rs,
                                       String headers[], PrintWriter out) {
        ResultSetMetaData rsmd = rs.getMetaData();
        int numCols = rsmd.getColumnCount();
        out.println("<table border=1>");
        out.println("<tr>");
        for (int i=0; i < numCols; i++)
            out.println("<th>" + headers[i] + "</th>");
        out.println("</tr>");
        while (rs.next()) {
            out.println("<tr>");
            for (int i=0; i < numCols; i++)
                out.println("<td>" + rs.getString(i) + "</td>");
            out.println("</tr>");
        }
    }
}
```

  The extraction shows the closing `"</th>");` and `"</td>");` without quotes and parenthesis; they are restored here. Editorial note, not in the book: JDBC column indices start at 1, so `rs.getString(i)` with `i` from 0 would fail in real code (use `i+1`), and the code never prints `</table>`.

**9.3.2 Servlet Sessions**

- Browser–server interaction is stateless. Cookies are a low-level mechanism; the servlet API gives a better abstraction (p. 413).
- `request.getSession(false)` returns the `HttpSession` for the browser that sent the request. With `true`, a new session object is created if the request is new (p. 413).
- `getSession()` first asks the client for a cookie of a specified name. If there is none, or its value matches no ongoing session, the request is not part of a session: `getSession(false)` returns **null** and the servlet can redirect to a login page (p. 413).
- The login servlet checks the password against the database. If the user is authenticated it calls `getSession(true)`, and the server then (p. 414):
  1. sets a cookie (e.g. `sessionId`) holding a session identifier at the browser;
  2. creates a new session object;
  3. associates the identifier with the session object.
- **Footnote 4 — password storage** (p. 414). Storing unencrypted passwords is a bad idea, since a system administrator or a hacker could steal them. Store a **hash** of the password instead and compare hashes. To make equal passwords hash differently, store a random **salt** per user and hash password + salt: schema `user_password(user, salt, passwordhash)`, with `passwordhash = hash(append(password, salt))`.
- State is kept as (attribute-name, value) pairs: `session.setAttribute("userid", userid)` after login, and `session.getAttribute("userid")` later; null means the user is not authenticated (p. 415).
- The "check if user is logged in" placeholder of Figure 9.7, which prints an error and redirects to the login page after 5 seconds (p. 415):

```java
Session session = request.getSession(false);
if (session == null || session.getAttribute(userid) == null) {
    out.println("You are not logged in.");
    response.setHeader("Refresh", "5;url=login.html");
    return();
}
```

  Printed so in the book. In compilable Java the type is `HttpSession`, the attribute name is the string `"userid"`, and the statement is `return;`.

**9.3.3 Servlet Life Cycle**

- The life cycle is controlled by the web/application server (pp. 415–416):
  1. On a request for a servlet, the server checks whether an instance exists. If not, it loads the class into the **JVM**, creates an instance and calls **`init()`**. Each instance is initialized **only once**.
  2. The server invokes the **`service`** method with request and response objects, by default in a **new thread**, so requests run in parallel. `service` calls `doGet` or `doPost` as appropriate.
  3. When no longer required, the servlet is shut down with **`destroy()`**. The server can do this automatically after a configurable time-out without requests.

**9.3.4 Application Servers**

- Many application servers support servlets. One of the most popular is **Tomcat** (Apache Jakarta Project); others are Glassfish, JBoss, BEA Weblogic, Oracle Application Server and IBM WebSphere (p. 416).
- The best way to develop servlets is an IDE such as Eclipse or NetBeans with Tomcat or Glassfish built in (p. 416).
- Application servers also deploy and stop applications and monitor status and performance. Many support **J2EE**, with APIs for handling objects and parallel processing across application servers (p. 416).

### 9.4 Alternative Server-Side Frameworks

- Alternatives to servlets include scripting languages and web application frameworks such as those for Python (p. 416).

**9.4.1 Server-Side Scripting**

- Writing even a simple web application in Java or C takes many lines of code. **Server-side scripting** embeds script constructs in HTML. Before delivering the page, the server executes the scripts; each generates text added to the page (or deletes content). The script source is removed, so the client may not know there was code. Scripts may run SQL against a database (p. 416).
- Widely used frameworks: **JSP**, **ASP.NET**, **PHP**, **Ruby on Rails**, embedding Java, C#, VBScript or Ruby (p. 417).

**9.4.1.1 Java Server Pages**

- Most of a dynamic page is often static. Writing it as a servlet codes lots of HTML as Java strings. **JSP** embeds Java in static HTML instead. JSP scripts are **translated into servlet code** and compiled (p. 417).
- Figure 9.9; Java code is enclosed in `<% … %>` (p. 417):

```jsp
<html>
<head> <title> Hello </title> </head>
<body>
 <% if (request.getParameter("name") == null)
    { out.println("Hello World"); }
    else { out.println("Hello, " + request.getParameter("name")); }
 %>
</body>
</html>
```

- The HTML is output as is; each `<% … %>` is replaced by what it prints to `out`. Footnote 5: HTML may also sit inside a Java if-else and be output conditionally (pp. 417–418).
- JSP **tag libraries** provide HTML-like tags interpreted at the server: standard tags for variables and control flow (iterators, if-then-else), an expression language based on JavaScript but interpreted at the server, and extensible libraries, e.g. for paginated display of large data sets or date handling (p. 418).

**9.4.1.2 PHP**

- PHP code sits between `<?php` and `?>`. Same action as Figure 9.9 (p. 418):

```php
<html>
<head> <title> Hello </title> </head>
<body>
 <?php if (!isset($_REQUEST['name']))
   { echo 'Hello World'; }
   else { echo 'Hello, ' . $_REQUEST['name']; }
 ?>
</body>
</html>
```

  The extraction prints `$ REQUEST`; the PHP array is `$_REQUEST`.
- `$_REQUEST` holds the request parameters and is indexed by name (PHP arrays can be indexed by arbitrary strings). `isset` checks initialization, `echo` prints, `.` concatenates. A suitably configured server treats files ending in `.php` as PHP. PHP has database libraries including ODBC (p. 418).

**9.4.2 Web Application Frameworks**

- Frameworks provide (pp. 418–419):
  - a library supporting HTML and HTTP features, including sessions;
  - a template scripting system;
  - a **controller** mapping user events (e.g. form submits) to handler functions, which also manages authentication and sessions (some also authorization);
  - a relatively declarative way to specify forms with validation constraints, from which HTML and JavaScript/Ajax are generated;
  - an object-oriented model with an **object-relational mapping** (Section 9.6.2).
- Examples: **Django** (Python), **Ruby on Rails**, and Java/JSP-based Apache Struts, Swing, Tapestry and WebObjects. Many generate simple **CRUD** (create, read, update, delete) interfaces from an object model or database; the generated code can then be edited (p. 419).

**9.4.3 The Django Framework**

- **Views in Django are functions equivalent to servlets.** A mapping in `urls.py` maps URLs to view functions (p. 419).
- Figure 9.10 is the person query in Django. `PersonQuery` is assumed mapped to `person_query_view`; the root maps to a `login_view`, which submits to an `authenticate` view that redirects to the person-query form on success or back to login on failure (pp. 419–420):

```python
from django.http import HttpResponse
from django.db import connection

def result_set_to_html(headers, cursor):
    html = "<table border=1>"
    html += "<tr>"
    for header in headers:
        html += "<th>" + header + "</th>"
    html += "</tr>"
    for row in cursor.fetchall():
        html += "<tr>"
        for col in row:
            html += "<td>" + col + "</td>"
        html += "</tr>"
    html += "</table>"
    return html

def person_query_view(request):
    if "username" not in request.session:
        return login_view(request)
    persontype = request.GET.get("persontype")
    personname = request.GET.get("personname")
    if persontype == "student":
        query_tmpl = "select id, name, dept_name from student where name=%s"
    else:
        query_tmpl = "select id, name, dept_name from instructor where name=%s"
    with connection.cursor() as cursor:
        cursor.execute(query_tmpl, [personname])
        headers = ["ID", "Name", "Department Name"]
        return HttpResponse(result_set_to_html(headers, cursor))
```

  Underscores in identifiers (`person_query_view`, `dept_name`, …) are lost in the extraction and restored here.
- The view checks the session variable `username`, redirecting to login if unset. Connection details are in `settings.py`. A **cursor** (similar to a JDBC statement) executes the query; the first argument is the query with parameters marked `%s`, the second a list of values (p. 421).
- Django also supports forms with validation, annotations to simplify authentication checks, templates similar to JSP, and an ORM (Section 9.6.2.2) (p. 421).

### 9.5 Client-Side Code and Web Services

- The two most widely used UI classes are web interfaces and mobile app interfaces (p. 421).
- **Client-side scripting languages** run in the browser. They allow flexible interaction beyond HTML forms, and running at the client is much faster than sending every interaction to the server. **JavaScript** is by far the most widely used (p. 421).
- Client code must not access the database directly: that exposes low-level details and **exposes the database to attacks**. Back ends provide data access through **web services** (p. 421).
- Mobile app development is not covered; Section 9.5.4 gives pointers (p. 421).

**9.5.1 JavaScript**

- Used for validation, flexible user interfaces and interaction with web services (p. 421).

**9.5.1.1 Input Validation**

- JavaScript can check input (date format, value range such as age) in the browser before data are sent (p. 422).
- HTML5 constraints can be put on the input tag: `<input type="number" name="credits" size="2" min="1" max="15">` allows 1–15. More complex checks are best done in JavaScript (p. 422).
- Figure 9.11 rejects a start date later than the end date; `onsubmit` invokes the function, an alert is shown on failure, and the form is submitted on success (pp. 422–423):

```html
<html>
<head>
<script type="text/javascript">
    function validate() {
        var startdate = new Date (document.getElementById("start").value);
        var enddate = new Date (document.getElementById("end").value);
        if(startdate > enddate) {
            alert("Start date is > end date");
            return false;
        }
    }
</script>
</head>
<body>
<form action="submitDates" onsubmit="return validate()">
    Start Date: <input type="date" id="start"><br />
    End Date : <input type="date" id="end"><br />
    <input type="submit" value="Submit">
</form>
</body>
</html>
```

**9.5.1.2 Responsive User Interfaces**

- The key benefit of JavaScript is modifying the displayed HTML dynamically. The browser parses HTML into an in-memory tree defined by the **Document Object Model (DOM)**; JavaScript changes the tree, e.g. an "Add Item" button adds a row to a bill's table (p. 423).
- DOM details differ between browsers, so use a library such as **jQuery**, which detects the browser and generates appropriate code. Such libraries offer menus, tabs, sliders and autocomplete (p. 423).
- HTML5 also offers drag-and-drop, **geolocation** (with permission) and **Server-Side Events (SSE)**, letting a back end notify the front end of an event (p. 423).

**9.5.1.3 Interfacing with Web Services**

- **Ajax** is a set of technologies letting JavaScript communicate with the server **asynchronously** (in the background, without blocking the user) and display fetched data. **JSON** is the most widely used transfer format; XML is also used (p. 423).
- Back-end services that act as functions fetching required data are **web services**, implementable in servlets, Python or other frameworks (p. 424).
- **Autocomplete** suggests completions as the user types, useful when a drop-down list would be too large. jQuery associates a function with the text box that sends partial input to a web back end (p. 424).
- Figure 9.12 uses jQuery autocomplete and the **DataTables** plug-in (pp. 424–425):

```html
<html> <head>
<script src="https://code.jquery.com/jquery-3.3.1.js"> </script>
<script src="https://cdn.datatables.net/1.10.19/js/jquery.dataTables.min.js"></script>
<script src="https://code.jquery.com/ui/1.12.1/jquery-ui.min.js"></script>
<script src="https://cdn.datatables.net/1.10.19/js/jquery.dataTables.min.js"></script>
<link rel="stylesheet"
    href="https://code.jquery.com/ui/1.12.1/themes/base/jquery-ui.css" />
<link rel="stylesheet"
    href="https://cdn.datatables.net/1.10.19/css/jquery.dataTables.min.css"/>
<script>
    var myTable;
    $(document).ready(function() {
        $("#name").autocomplete({ source: "/autocomplete_name" });
        myTable = $("#personTable").DataTable({
            columns: [{data:"id"}, {data:"name"}, {data:"dept_name"}]
        });
    });
    function loadTableAsync() {
        var params = {persontype:$("#persontype").val(), name:$("#name").val()};
        var url = "/person_query_ajax?" + jQuery.param(params);
        myTable.ajax.url(url).load();
    }
</script>
</head> <body>
Search for:
<select id="persontype">
    <option value="student" selected>Student </option>
    <option value="instructor"> Instructor </option>
</select> <br>
Name: <input type=text size=20 id="name">
<button onclick="loadTableAsync()"> Show details </button>
<table id="personTable" border="1">
    <thead>
        <tr> <th>ID</th> <th>Name</th> <th>Dept. Name</th> </tr>
    </thead>
</table>
</body> </html>
```

  (The DataTables script line appears twice in the book's figure.)
- `$("#name")` locates the DOM node with id `name`. The servlet `/autocomplete_name` takes a parameter `term` (the letters typed so far) and returns a **JSON array** of matching names. The servlet `person_query_ajax` returns a JSON object whose attribute `data` holds an array of rows with attributes `id`, `name`, `dept_name` (p. 424).
- `myTable.ajax.url(url).load()` fills the table **asynchronously**: it returns immediately and fills rows when data arrive. Figure 9.13 is a screenshot (pp. 424–426).
- Another Ajax example: selecting a country downloads that country's list of states in the background and fills the state drop-down (pp. 425–426).

**9.5.2 Web Services**

- A **web service** is an application component invoked over the web, functioning like an API: the request goes over HTTP, executes at an application server, and results return to the caller (p. 426).
- **REST (Representation State Transfer)**: calls are standard HTTP requests to a URL with standard HTTP parameters. The server executes the request (possibly updating the database), encodes the result (mostly **JSON**, sometimes XML) and returns it as the HTTP result (p. 426).
- Requestors of **RESTful** services are often JavaScript in a browser, e.g. fetching newly visible map regions while scrolling (p. 426).
- Services may be internal or documented and public; public ones may be free, require login, or require payment (pp. 426–427).
- Web email, social media and web maps almost surely use JavaScript with back-end web services, and so does any mobile app storing data at the back end (p. 427).
- Back ends also use other back ends' services: web storage (**Amazon S3**, **Google Cloud Storage**, **Microsoft Azure**) supports very large data and operation rates beyond a centralized database. Text-to-speech, speech recognition and vision APIs exist too (p. 427).
- **"Big Web Services"**: XML-encoded parameters and results, a formal API definition in a special language, and a protocol layer on top of HTTP. More complex and less used (p. 427).

**9.5.3 Disconnected Operation**

- Some applications must work while disconnected (filling in a form, composing email) and sync on reconnect. This needs **local storage** at the client (p. 427).
- HTML5 local storage via JavaScript (pp. 427–428):

```javascript
if (typeof(Storage) !== "undefined") { // browser supports local storage
    ...
}

localStorage.setItem(key, value)
localStorage.getItem(key)
localStorage.deleteItem(key)   // as printed in the book; the standard API name is removeItem
```

- Browsers limit storage per site, typically **5 megabytes** by default. Only key/value access is supported; otherwise all pairs must be scanned (p. 428).
- **IndexedDB** stores JSON objects with **indices on multiple attributes**, supports schema versions, and lets developers supply migration code between versions (p. 428).

**9.5.4 Mobile Application Platforms**

- The two most widely used platforms are **Android** and **iOS**, each with GUI features for small touch screens (p. 428).
- Advantages of mobile apps over web apps (p. 428): downloaded ahead of time over fast networks; better tuned to small devices; can be compiled to machine code, lowering power demand; can store data locally for offline use; a well-developed authorization model for location, cameras, contacts, etc.
- Drawback: Android code does not run on iOS and vice versa, forcing developers to code twice. Cross-platform frameworks: **React Native** (JavaScript, Facebook) and **Flutter** (Dart, Google). Dart offers asynchronous invocation and functions on streams (pp. 428–429).
- **Progressive Web Apps (PWA)** combine benefits of both, built with JavaScript and HTML5 for mobile devices. Enablers: HTML5 local storage for offline use; **just-in-time compilation** of JavaScript written in a restricted syntax; HTML5 **service workers** running in the background for synchronization and notifications; device location. PWAs are likely to replace many, but not all, mobile-app use cases (p. 429).

### 9.6 Application Architectures

- Large applications are broken into layers (pp. 429–430):
  - **Presentation or user-interface layer.** There may be several versions (web, phone). It is often structured as **model-view-controller (MVC)**: the *model* is the business-logic layer; the *view* defines the presentation, and one model can have different views per device; the *controller* receives user events, executes actions on the model and returns a view.
  - **Business-logic layer**: a high-level view of data and actions on data (Section 9.6.1).
  - **Data-access layer**: the interface between business logic and the database. When the business logic is object-oriented and the database relational, it also provides the **object-to-relational mapping** (Section 9.6.2).
- Figure 9.14 request flow: the controller sends the request to the model; the model applies business logic, possibly updating model objects, and creates a result object; the model uses the data-access layer to update or retrieve database data; the result object goes to the view, which creates the HTML for the browser, tailored to the device. **Increasingly the view layer runs at the client** (p. 430).

**9.6.1 The Business-Logic Layer**

- For a university it provides abstractions of students, instructors, courses, sections and actions such as admitting a student or enrolling in a course, ensuring **business rules**: e.g. a student may enroll only after completing prerequisites and paying tuition (p. 431).
- It also includes **workflows**: how a task with multiple participants is handled, e.g. who approves an application first, who next, until an offer or rejection. Workflows must handle errors, e.g. informing a supervisor if an approval deadline is missed (p. 431).

**9.6.2 The Data-Access Layer and Object-Relational Mapping**

- If business logic uses the database's data model, the data-access layer just hides database interfacing details. With an OO language it is natural to model data as objects (p. 431).
- Early on, programmers hand-wrote code to build objects from fetched data and store them back: cumbersome and error prone. **Object-oriented databases** (Section 8.2) stored objects natively but did not achieve commercial success (p. 431).
- The alternative is to keep a relational database and **automate the mapping** to in-memory objects created on demand (memory cannot hold the whole database) and back. These are **object-relational mapping (ORM)** systems (p. 431).

**9.6.2.1 Hibernate ORM**

- **Hibernate** maps Java objects to relations and implements the **Java Persistence API (JPA)**. The class-to-relation mapping is in a mapping file; database host, user name and password are in a properties file. The program opens a **session**, which sets up the database connection; `session.save(stud)` stores an object and Hibernate generates the SQL (pp. 431–432).
- Relationships map to **sets**: `takes` gives each student a set of sections and each section a set of students. Hibernate populates the sets from `takes` and **reflects updates back on commit** (p. 432).
- Entity class for `student` (p. 432):

```java
@Entity public class Student {
    @Id String ID;
    String name;
    String department;
    int tot_cred;
}
```

- Properly the attributes should be private with getters/setters (omitted). `@Entity` maps the class to a relation named by default after the class, with attributes named after the class attributes; `@Table` and `@Column` override the defaults; `@Id` marks the primary key. The mapping can also be given in an XML file (p. 432).
- Creating and saving (pp. 432–433); Hibernate generates the `insert`:

```java
Session session = getSessionFactory().openSession();
Transaction txn = session.beginTransaction();
Student stud = new Student("12328", "John Smith", "Comp. Sci.", 0);
session.save(stud);
txn.commit();
session.close();
```

- Retrieving by primary key and by query (p. 433):

```java
Session session = getSessionFactory().openSession();
Transaction txn = session.beginTransaction();
// Retrieve student object by identifier
Student stud1 = session.get(Student.class, "12328");
    .. print out the Student information ..
List students =
    session.createQuery("from Student as s order by s.ID asc").list();
for ( Iterator iter = students.iterator(); iter.hasNext(); ) {
    Student stud = (Student) iter.next();
    .. print out the Student information ..
}
txn.commit();
session.close();
```

- `session.get()` takes class and primary key. A retrieved object can be updated in memory and is **saved automatically when the transaction commits**. **HQL** is based on SQL but uses objects directly; it is translated to SQL and the results become `Student` objects (p. 433).
- Hibernate, like other ORMs, also allows **direct SQL** on the relations, bypassing the object model, useful for complex queries (p. 433).

**9.6.2.2 The Django ORM**

- Popular Python ORMs: the Django ORM and **SQLAlchemy** (p. 433).
- Figure 9.15: model definition. `advisor` is modeled as a **many-to-many** relationship: `advisees` in `instructor` holds references to students, and the reverse attribute `advisors` in `student` is created automatically (pp. 433–434):

```python
from django.db import models

class student(models.Model):
    id = models.CharField(primary_key=True, max_length=5)
    name = models.CharField(max_length=20)
    dept_name = models.CharField(max_length=20)
    tot_cred = models.DecimalField(max_digits=3, decimal_places=0)

class instructor(models.Model):
    id = models.CharField(primary_key=True, max_length=5)
    name = models.CharField(max_length=20)
    dept_name = models.CharField(max_length=20)
    salary = models.DecimalField(max_digits=8, decimal_places=2)
    advisees = models.ManyToManyField(student, related_name="advisors")
```

- Figure 9.16: the view `person_query_model` accesses objects **without SQL**. `Student.objects.filter()` returns students satisfying the filter; `….advisors.all()` returns a student's advisors (pp. 434–435):

```python
from models import Student, Instructor

def get_names(persons):
    res = ""
    for p in persons:
        res += p.name + ", "
    return res.rstrip(", ")

def person_query_model(request):
    persontype = request.GET.get('persontype')
    personname = request.GET.get('personname')
    html = ""

    if persontype == 'student':
        students = Student.objects.filter(name=personname)
        for student in students:
            advisors = students.advisors.all()
            html = html + "Advisee: " + student.name + "<br>Advisors: "
                + get_names(advisors) + "<br> \n"
    else:
        instructors = Instructor.objects.filter(name=personname)
        for instructor in instructors:
            advisees = instructor.advisees.all()
            html = html+"Advisor: " + instructor.name + "<br>Advisees: "
                + get_names(advisees) + "<br> \n"
    return HttpResponse(html)
```

  Reproduced as printed. `students.advisors.all()` inside the loop should be `student.advisors.all()`, the model classes are declared lowercase in Figure 9.15 but imported capitalized here, and the continued `+` lines would need parentheses in real Python.
- Django's **`migrate`** tool creates relations from a model. Models carry **version numbers**; migrating to a new version also generates SQL to move existing data to the new schema. Models can also be generated from existing schemas (p. 434).

### 9.7 Application Performance

- Popular sites see thousands of requests per second or more. Developers speed up individual requests with **caching** and exploit **parallelism** with multiple application servers. Database tuning is in Section 25.1 (pp. 434–435).

**9.7.1 Reducing Overhead by Caching**

- Creating a JDBC connection may take **several milliseconds**, so opening one per request is not viable at high transaction rates (p. 435).
- **Connection pooling** (p. 436):
  - the **connection pool manager** (typically part of the application server) creates a pool of open ODBC/JDBC connections;
  - code serving a request asks the pool for a connection and **returns it when done**;
  - if no unused connection exists, a new one is opened, without exceeding the maximum the database supports concurrently;
  - connections unused for a while may be closed.
- Many application servers and newer drivers have built-in pool managers. Most require a **`DataSource`** object configured with machine, port, database, user-id, password and pooling parameters. **`getConnection()`** on it gets a pooled connection; **closing the connection returns it to the pool** (p. 436).
- **Query-result caching**: reuse earlier results of identical queries as long as the result has not changed. Some web servers support it; otherwise it is done in application code (p. 436).
- **Web-page caching**: reuse a cached final page if a new request has exactly the same parameters and performs no updates. Caching can be done at the level of **page fragments** (p. 436).
- Cached results and pages are **forms of materialized views**: when data change they must be discarded, recomputed or incrementally updated (Section 16.5). Some systems (e.g. **Microsoft SQL Server**) let the application register a query and be **notified when its result changes** (p. 436).
- Main-memory caches **memcached** and **Redis** store data under a key, act as hash maps in memory, and evict infrequently used data (p. 436).
- memcached pattern (p. 437): `memcached.add(key, data)` and `memcached.fetch(key)`. To read key `key1` of relation `r`, first `fetch("r:"+key1)` (relation name prefixed to separate relations). On null, query the database, store a copy in memcached, return it. On a hit, skip the database.
- A client can use **multiple memcached instances** on different machines; placement is left to client code, giving aggregate memory. memcached does **not invalidate automatically**: the application tracks database changes and issues `set(key, newvalue)` or `delete(key)`. Redis is similar; both have APIs in many languages (p. 437).

**9.7.2 Parallel Processing**

- Run many **application servers in parallel**, each handling part of the requests; a web server or router routes each request (p. 437).
- **All requests of a client session must go to the same application server**, since it holds the session state, e.g. by routing by IP address. The database is shared, so users see a consistent view (p. 437).
- The single database can still become the bottleneck: reduce its load with caching, use **parallel database systems** (Chapters 21–23), or parallel storage accessible through web-service APIs (p. 437).

### 9.8 Application Security

- Application security deals with threats beyond SQL authorization. Security must first be enforced **in the application**: authenticate users and allow only authorized tasks. Badly written code can compromise an application even if the database is secure (pp. 437–438).
- The section covers loopholes that bypass authentication/authorization checks, secure authentication, fine-grained authorization, audit trails and privacy (p. 438).

**9.8.1 SQL Injection**

- In **SQL injection** the attacker gets the application to execute an SQL query created by the attacker (p. 438).
- Vulnerable servlet code for Figure 9.3 (p. 438):

```java
String query = "select * from student where name like '%"
               + name + "%' ";
```

- The attacker types `'; <some SQL statement>; -- ` as the name, giving (p. 438):

```sql
select * from student where name like '%'; <some SQL statement>; -- %'
```

  The injected quote closes the string, the semicolon ends the query, the attacker's text runs as a second statement, and the original closing quote is commented out. That statement can do anything, **bypassing all security in the application code**.
- **Defence: prepared statements.** When setting a parameter, JDBC adds escape characters so a user-supplied quote cannot terminate the string. Equivalently, apply an escaping function to inputs before concatenation (pp. 438–439).
- A second risk: queries built dynamically from form choices, e.g. the sort attribute (p. 439):

```java
String query = "select * from takes order by " + orderAttribute;
```

  A malicious user can send any string even if the form offers a menu. The application must check that `orderAttribute` is **one of the allowed values** (attribute names) before appending it.

**9.8.2 Cross-Site Scripting and Request Forgery**

- **Cross-site scripting (XSS)**: a site stores user text (a comment or name) and later shows it to others. An attacker enters JavaScript or Flash instead; when another user views it, the browser runs the script, which can send private cookies to the attacker or act on another server the user is logged into (p. 439).
- Bank example: the script sends the bank login cookie to the attacker, who impersonates the user, or it calls the bank's pages to transfer money. No script is even needed (p. 439):

```html
<img src=
   "https://mybank.com/transfermoney?amount=1000&toaccount=14523">
```

  This kind of vulnerability is **cross-site request forgery, XSRF** (also **CSRF**).
- XSS can also work by luring users to sites with malicious scripts (p. 439). Two things must be done (p. 440):
  - **Prevent your site from being used to launch XSS/XSRF**: disallow all HTML tags in user input (functions exist to detect or strip them). If some formatting is needed, allow only limited constructs, designed carefully, since even an image include could exploit a bug in image display software.
  - **Protect your site from attacks launched from other sites.** This cannot be fully prevented, but:
    - check the HTTP **referer** (the page whose link initiated the access) is valid, e.g. on the same site;
    - **restrict the session to the IP address** where it was authenticated, so a stolen cookie fails from another computer;
    - **never use `GET` to perform updates**, which stops `<img src …>` attacks; the HTTP standard says GET should not update;
    - use the framework's XSRF/CSRF protection, e.g. in Django.

**9.8.3 Password Leakage**

- Passwords stored **in clear text in application code** (e.g. JSP scripts) can leak if a web-server-accessible directory exposes the source. Many application servers store passwords **encrypted** and decrypt them before passing them to the database; this is not fully effective if the decryption key can also be exposed (pp. 440–441).
- Many databases can **restrict connections to a set of internet addresses**, typically the application servers. Then a stolen database password is useless unless the attacker can log into the application server (p. 441).

**9.8.4 Application-Level Authentication**

- **Authentication** is verifying the identity of a person or software connecting to an application. A password is the simplest form, but is easily compromised by guessing or **sniffing** unencrypted packets. Encryption is the basis of stronger schemes (Section 9.9.3) (p. 441).
- **Two-factor authentication** uses two independent factors that **do not share a common vulnerability**; two passwords would leak the same way. Biometrics help when the user is physically present but are not meaningful across a network (p. 441).
- The first factor is usually a password. Second factors (pp. 441–442):
  - **smart cards** or USB encryption devices using encryption-based authentication;
  - **one-time password devices** generating a new pseudo-random number (say) every minute; the server generates the same per-device sequence up to the current time and compares. Device and server **clocks must be closely synchronized**;
  - an **SMS** with a random one-time password to a previously registered phone.
- Two-factor authentication still allows **man-in-the-middle attacks**: a fake site accepts the password and second factor and uses them immediately on the real site. **HTTPS** authenticates the site to the user and encrypts data, preventing this (p. 442).
- **Central authentication service**: users authenticate to one service that other sites use, so one password works across sites. **LDAP** is widely used within an organization; it and Microsoft's **Active Directory** can also supply user information such as name, email and address (p. 442).
- **Single sign-on**: authenticate once, and other applications verify identity through the service without reauthentication. Long used in **Kerberos**, now available for web applications (p. 442).
- **SAML (Security Assertion Markup Language)** exchanges authentication and authorization information across security domains for **cross-organization single sign-on**. Example: user `joe@yale.edu` is diverted to Yale's authentication service, which tells the application who the user is and maybe the category (student or instructor). The password is **never revealed to the application**, and the user need not register; the application must trust the university's service (pp. 442–443).
- **OpenID** is a similar alternative. **OAuth** lets users authorize access to resources by sharing an **authorization token** (p. 443).

**9.8.5 Application-Level Authorization**

- SQL's role-based authorization (Section 4.7) plays a very limited role in applications. "Each student sees only her own grades" cannot be expressed in SQL for two reasons (p. 443):
  1. **Lack of end-user information.** Accesses come from application servers; end users usually have no database user identifiers, perhaps a single identifier for all users. The application server can pass the end-user identity on; the book assumes `syscontext.user_id()` returns it. Footnote 6: Oracle's JDBC drivers offer `OracleConnection.setClientIdentifier(userId)`, read in SQL with `sys_context('USERENV', 'CLIENT_IDENTIFIER')`.
  2. **Lack of fine-grained authorization.** The standard authorizes whole relations or views or specified attributes, not individual tuples. One view per student is completely impractical (footnote 7: schema information such as views is managed assuming small volumes).
- A single view is possible (p. 444):

```sql
create view studentTakes as
select *
from takes
where takes.ID = syscontext.user_id();
```

  Users are authorized on the view, not `takes`. But student queries must then be written on `studentTakes` and instructors may need another view, making development more complex.
- So authorization is usually done **entirely in the application**, bypassing SQL. Users are authorized for specific interfaces and possibly restricted to certain data items (p. 444). Problems:
  - authorization checks are **intermixed** with the rest of the code;
  - it is **hard to ensure no loopholes**: one program that forgets a check exposes confidential data. Verifying requires reading all application-server code: applications have a very large **"surface area"**, and real loopholes have been found.
- If the database supported fine-grained authorization, policies would be enforced at the SQL level, with a much smaller surface area, catching checks missed by the application (p. 444).
- **Row-level authorization** (Section 4.7.7): **Oracle Virtual Private Database (VPD)** associates a function with a relation that returns a predicate added to every query on it (different functions for updates). For `takes`: `ID = sys_context.user_id()`, added to the `where` clause, so each student sees only her own tuples (pp. 444–445).
- Pitfall: the added predicate **changes query meaning**; "average grade over all courses" becomes the average of her own grades. The system gives the right answer to the rewritten query, not the one the user thought she asked. **PostgreSQL** and **Microsoft SQL Server** offer similar row-level authorization (p. 445).

**9.8.6 Audit Trails**

- An **audit trail** is a log of all changes (inserts, deletes, updates) to application data, with which user made each change and when. After a breach or an erroneous update it helps (a) find out what happened and who did it, and (b) fix the damage (p. 445).
- Example: an incorrect grade is traced to when, how and by whom it was updated, and then all that user's updates are checked for other incorrect or fraudulent changes (p. 445).
- Detecting compromised accounts: at login, show the user recent updates made from that login; an unknown update suggests compromise (p. 445).
- Database-level trails can be built with **triggers** using system variables for user name and time, and many systems have built-in audit mechanisms. But they usually **cannot identify the end user** and record low-level tuple updates rather than business actions. Applications therefore keep a **higher-level trail**: what action, by whom, when, and from which IP address (pp. 445–446).
- Protect the trail itself: copy each record immediately to another machine the intruder cannot reach, or, more robustly, use **blockchain** techniques (Chapter 26) that store logs on multiple machines with hashing so modification or deletion is detected (p. 446).

**9.8.7 Privacy**

- Personal data such as medical records must stay private yet be available to doctors and emergency technicians. Many countries have privacy laws; violations can carry **criminal penalties**. Applications must be built with these laws in mind (p. 446).
- Aggregated private data are valuable (drug side effects, epidemics). Hiding the name but giving **date of birth and postal code** can still identify a patient uniquely using an external database. Giving only the **year of birth** with the address would not identify most individuals. Footnote 8: for the very old, even year plus postal code may identify someone, so a range such as **90 years or older** is given instead (p. 446).
- Sites collecting address, phone, email and credit-card data must respect customer **privacy preferences**, e.g. not sharing data with other organizations or erasing credit-card numbers after some time (p. 446).

### 9.9 Encryption and Its Applications

- **Encryption** transforms data into an unreadable form unless **decryption** is applied. Algorithms use an **encryption key**; decryption needs a **decryption key**, which may be the same, depending on the algorithm (p. 447).
- Encryption protects data in transit (internet, cell networks), is used for authentication (Section 9.9.3), and in databases protects stored data even if acquired by an unauthorized user, e.g. a stolen laptop (p. 447).
- Sensitive data (credit-card numbers, names, fingerprints, signatures, social security numbers) enable **identity theft**: impersonating someone to obtain services or goods. Many countries and states **require by law** that such data be stored encrypted; a business that fails to do so may be criminally liable (p. 447).

**9.9.1 Encryption Techniques**

- A weak technique: substitute each character with the next letter, so `Perryridge` → `Qfsszsjehf`. One value gives too little to break it, but many encrypted branch names allow **frequency analysis** (E most common in English, then T, A, O, N, I) (pp. 447–448).
- A good encryption technique (p. 448):
  - is relatively simple for authorized users to encrypt and decrypt;
  - depends **not on the secrecy of the algorithm** but on a parameter, the **encryption key**. In **symmetric-key** encryption the same key decrypts; in **public-key (asymmetric-key)** encryption there are two keys, public and private;
  - makes the decryption key extremely difficult to determine even with access to encrypted data; with asymmetric keys, the private key is extremely hard to infer from the public key.
- **AES (Advanced Encryption Standard)**: symmetric, adopted by the U.S. government in **2000**, based on the **Rijndael** algorithm (V. Rijmen and J. Daemen). It works on **128-bit blocks** with keys of **128, 192 or 256 bits**, runs reversible bit-jumbling steps, and XORs with a 128-bit **round key** derived from the encryption key; a new round key is generated for each block. Decryption regenerates the round keys and reverses the process. The earlier **DES** standard was adopted in **1977** (p. 448).
- Weakness of symmetric keys: authorized users must receive the key securely, and the scheme is **no more secure than the key-transmission mechanism** (p. 448).
- **Public-key encryption**: each user Ui has public key Ei (published) and private key Di (known only to Ui). U1 stores encrypted data with E1 and needs D1 to decrypt. To share with U2, U1 encrypts with **E2**; only U2 can decrypt (pp. 448–449).
- It relies on two conditions (p. 449): there is an efficient algorithm to **test primality**, and **no efficient algorithm is known for factoring**. Data are treated as integers. The public key is the product **P1·P2** of two large primes; the private key is the pair **(P1, P2)**. Decryption needs P1 and P2 individually, so an attacker must factor P1·P2. With primes of **over 100 digits**, factoring costs years even on the fastest computers.
- Public-key encryption is **computationally very expensive**. The widely used **hybrid scheme**: randomly generate a symmetric (e.g. AES) key, exchange it with public-key encryption, then encrypt the data with the symmetric key (p. 449).
- **Dictionary attacks** on small values: if the key is public, encrypt every possible date of birth until one matches. Even with a secret key, distributions leak: if age 18 is most common, the most frequent encrypted age is 18. Counter with **extra random bits** appended before encryption and removed after: an **initialization vector** in AES, **salt bits** elsewhere (p. 449).

**9.9.2 Encryption Support in Databases**

- File systems and databases support encryption, protecting data from someone who can access the data but not the key (p. 449).
- Levels in a database (p. 450):
  - **disk-block level**: blocks encrypted with a key available to the database software and decrypted when read; protects against attackers with access to disk contents but not the key;
  - **attribute level**: specified (or all) attributes, possibly each with its own key, or whole relations or databases. Encrypting only sensitive attributes (e.g. credit-card numbers) minimizes decryption overhead, and needs random bits against dictionary attacks. Databases typically **do not allow primary and foreign keys to be encrypted** and **do not support indexing on encrypted attributes**.
- Keys: a single **master key**, or per-attribute keys stored in a file or relation called a **"wallet"**, itself encrypted with the master key. A connection that accesses encrypted attributes must supply the master key, which is stored in the application program (typically on another computer) or memorized by the user (p. 450).
- Database-level encryption has low time and space overhead and **needs no application changes**; it protects laptop databases and **backup tapes**. The alternative, encrypting in the application before sending, requires significant application modifications (p. 450).

**9.9.3 Encryption and Authentication**

- Passwords sent over a network can be **sniffed** and reused to connect as the user (pp. 450–451).
- **Challenge–response**: the database sends a challenge string; the user encrypts it with the secret password as key and returns it; the database decrypts with the same password and compares. **No password travels across the network** (p. 451).
- With public keys: the database encrypts the challenge with the user's **public key**; the user decrypts with her **private key** and returns it. Added benefit: **no secret password is stored in the database**, where administrators might see it (p. 451).
- A private key stored on a computer is revealed if the computer is compromised. **Smart cards** keep the key on a chip that never lets it be read but will encrypt or decrypt data sent to it. Footnote 9: other smart-card functions such as digital cash are not relevant here (p. 451).

**9.9.3.1 Digital Signatures**

- The **private key "signs"** (encrypts) data, which can be made public. **Anyone verifies with the public key**, but no one can produce the signed data without the private key. Note the **reversal of roles** of public and private keys. This authenticates that the data were created by the claimed person (p. 451).
- Signatures also give **nonrepudiation**: the creator cannot later deny creating the data, unless her private key was leaked (p. 451).

**9.9.3.2 Digital Certificates**

- Authentication is two-way. A client must also authenticate a web site, to stop a malicious site masquerading as the real one (e.g. via compromised routers). The user needs the site's public key, but a key fetched from the site itself could be fake (pp. 451–452).
- **Digital certificates**: public keys signed by a **certification authority** whose public key is well known. Root authorities' public keys are stored in standard browsers (p. 452).
- A two-level system would overload the roots, so there is a **tree** of authorities below each root; each non-root authority has a certificate from its parent (p. 452).
- A certificate issued by authority A consists of a public key **KA** and encrypted text **E** decodable with KA. E contains the name of the party and her public key **Kc**. If A is not a root, E also contains A's certificate from its parent, which authenticates KA, and so on (p. 452).
- **Verification**: decrypt E with KA to get the party's name; if A is not a known root, verify KA **recursively** using the certificate inside E, stopping at a root certificate. This establishes the authentication chain and yields the site's name and authenticated public key (p. 452).
- **HTTPS**: the site sends its certificate, the browser shows it, and if accepted encrypts data with the provided public key. A malicious site has the certificate but **not the private key**, so it cannot decrypt. Because public-key operations are much costlier, HTTPS creates a **one-time symmetric key** after authentication for the rest of the session (p. 452).
- Certificates can also authenticate **users**: the user submits a certificate with her public key, the site checks it is signed by a trusted authority, and then uses challenge–response with that public key to confirm she has the private key (p. 453).

### 9.10 Summary

- Database applications have existed since the 1960s; most now use a web browser front end, a database back end, and an application server in between (p. 453).
- HTML combines hyperlinks and forms; browsers talk to web servers over HTTP, and web servers pass requests to application programs (p. 453).
- Servlets run as part of the web server process to reduce overhead; server-side scripting languages are interpreted by the web server. JavaScript is the most widely used client-side language (p. 453).
- Complex applications have a multilayer architecture (model, controller, view), possibly a data-access layer with an ORM, and use web services invoked over HTTP (p. 453).
- Caching (query results, connection pooling) and parallel processing improve performance. Developers must guard against SQL injection and cross-site scripting (p. 453).
- SQL authorization is coarse grained; applications implement fine-grained, tuple-level authorization outside the database. Database extensions for tuple-level control exist but are **not standard as yet** (p. 453).
- Privacy is an important task, often with legal requirements. Encryption (symmetric and public-key) protects information and authenticates users and web sites, and underpins digital signatures; encrypting some sensitive stored data is legally required in many places (pp. 453–454).

## Key terms

| Term | Meaning |
|---|---|
| Application program | Program with a user interface at the front end and a database at the back end (p. 403) |
| Business logic | Middle-layer code executing requests and enforcing business rules (p. 404) |
| Client–server architecture | PC-resident GUI code talking directly to a shared database (p. 404) |
| URL | Globally unique name for each document accessible on the web (p. 405) |
| HTTP / HTTPS | Protocol for transferring HTML documents / its secure version, preferred today (pp. 405–406) |
| `get` / `post` | Send form values in the URL / within the HTTP exchange (pp. 407–408) |
| CSS | Cascading stylesheet standard giving many pages a uniform look (p. 408) |
| Web server | Program that accepts browser requests and returns HTML, and runs programs (p. 408) |
| CGI | Common gateway interface: how a web server talks to application programs; one process per request (p. 409) |
| Three-layer / two-layer web architecture | Separate web, application and database servers / web and application servers combined (pp. 409–410) |
| Connectionless | HTTP property: no continuous connection between client and server (p. 409) |
| Cookie | Small named piece of text with identifying information, stored at the client; readable only by the domain that set it (p. 410) |
| Session identifier | Random number not in use, sent as a cookie to tie requests to a session (p. 410) |
| Servlet | Java class implementing the servlet API, subclass of `HttpServlet` (p. 411) |
| `HttpServletRequest` / `HttpServletResponse` | Objects carrying the request (form values, cookies) and the reply (p. 413) |
| `HttpSession` | Servlet session object from `getSession()`, holding attribute–value pairs (pp. 413–415) |
| Salt | Random per-user string appended to a password before hashing (p. 414) |
| `init()` / `service()` / `destroy()` | Servlet life-cycle methods: once at load / per request in a thread / at shutdown (pp. 415–416) |
| Application server | Server hosting servlets, e.g. Tomcat, Glassfish, JBoss, WebSphere (p. 416) |
| Server-side scripting | Scripts embedded in HTML, executed by the server before the page is delivered (p. 416) |
| JSP | Java Server Pages: Java embedded in HTML with `<% … %>`, translated into servlets (p. 417) |
| Tag library | JSP tags interpreted at the server and replaced by generated HTML (p. 418) |
| PHP | Server-side scripting language; code between `<?php` and `?>` (p. 418) |
| Web application framework | Library + templates + controller + declarative forms + ORM (pp. 418–419) |
| CRUD | Create, read, update, delete interfaces generated from a model or database (p. 419) |
| Django view | Python function equivalent to a servlet, mapped from URLs in `urls.py` (p. 419) |
| Client-side scripting | Languages executed in the browser; JavaScript is by far the most used (p. 421) |
| DOM | Document Object Model: the in-memory tree a browser builds from HTML (p. 423) |
| Ajax | Technologies for asynchronous JavaScript–server communication (p. 423) |
| JSON | JavaScript Object Notation, the most widely used transfer format (p. 423) |
| Web service | Application component invoked over the web, functioning like an API (p. 426) |
| REST / RESTful | Web service calls as standard HTTP requests with HTTP parameters, results usually JSON (p. 426) |
| "Big Web Services" | XML-encoded, formally defined APIs with a protocol layer over HTTP (p. 427) |
| Local storage / IndexedDB | HTML5 key–value client storage (about 5 MB default) / client storage of JSON objects with multi-attribute indices and schema versions (pp. 427–428) |
| Progressive Web App (PWA) | Web app built with JavaScript and HTML5, tailored for mobile, with offline storage and service workers (p. 429) |
| Service worker | HTML5 script running in the background separate from a page (p. 429) |
| MVC | Model-view-controller structure of the presentation layer (p. 429) |
| Business-logic layer | High-level view of data and actions, enforcing business rules and workflows (pp. 430–431) |
| Workflow | How a task involving multiple participants is handled, including errors (p. 431) |
| Data-access layer | Interface between business logic and database, incl. object–relational mapping (p. 430) |
| Object-relational mapping (ORM) | Automated mapping between relations and in-memory objects (p. 431) |
| Hibernate / JPA | Java ORM / the Java Persistence API it implements (p. 431) |
| `@Entity`, `@Id`, `@Table`, `@Column` | Hibernate annotations: mapped class, primary key, override relation / attribute names (p. 432) |
| HQL | Hibernate query language, SQL-like but over objects (p. 433) |
| Django `migrate` | Creates relations from a model and migrates data between model versions (p. 434) |
| Connection pooling | Reusing a set of open database connections instead of opening one per request (p. 436) |
| `DataSource` | JDBC object configured for pooling; `getConnection()` borrows, `close()` returns (p. 436) |
| Query-result / page caching | Reusing earlier query results / generated pages or fragments (p. 436) |
| memcached / Redis | Main-memory key–value caches with eviction (p. 436) |
| SQL injection | Attack making an application execute an attacker-built SQL query (p. 438) |
| Prepared statement | Parameterized statement; JDBC escapes parameter values (p. 438) |
| Cross-site scripting (XSS) | Injected client-side script executed in other users' browsers (p. 439) |
| XSRF / CSRF | Cross-site request forgery: another site makes the user's browser call your site (p. 439) |
| Referer | URL of the page whose link initiated a page access (p. 440) |
| Authentication | Verifying the identity of a person or software connecting to an application (p. 441) |
| Two-factor authentication | Two independent factors without a common vulnerability (p. 441) |
| One-time password device | Device generating a new pseudo-random number periodically, mirrored by the server (p. 441) |
| Man-in-the-middle attack | Fake site captures credentials and uses them immediately on the real site (p. 442) |
| LDAP | Protocol for a central authentication point within an organization (p. 442) |
| Single sign-on | Authenticate once; other applications verify identity via the service (p. 442) |
| SAML | Security Assertion Markup Language for cross-organization single sign-on (p. 442) |
| OpenID / OAuth | Cross-organization SSO protocol / authorization by sharing an authorization token (p. 443) |
| Surface area | Amount of code that must be checked for authorization loopholes (p. 444) |
| Oracle VPD | Virtual Private Database: function-generated predicate added to every query on a relation (p. 444) |
| Audit trail | Log of all changes to application data with who and when (p. 445) |
| Encryption / decryption key | Parameter used to transform data / to reverse it (p. 447) |
| Identity theft | Impersonating someone using leaked personal information (p. 447) |
| Symmetric-key encryption | Same key encrypts and decrypts (p. 448) |
| Public-key (asymmetric) encryption | Public key encrypts, private key decrypts (p. 448) |
| AES / DES | Symmetric standards adopted in 2000 (Rijndael) / 1977 (p. 448) |
| Dictionary attack | Encrypting all candidate values to match an encrypted one (p. 449) |
| Initialization vector / salt bits | Random bits added before encryption against dictionary attacks (p. 449) |
| Wallet | Encrypted file or relation holding per-attribute keys, unlocked by a master key (p. 450) |
| Challenge–response | Authentication by encrypting a server-sent challenge; no password on the network (p. 451) |
| Smart card | Chip holding a private key that can never be read out (p. 451) |
| Digital signature | Data encrypted with the private key, verifiable with the public key (p. 451) |
| Nonrepudiation | The signer cannot later deny creating the data (p. 451) |
| Digital certificate | Public key signed by a certification authority, verified up a chain to a root (p. 452) |

## Highlights — must know

### The three application layers (pp. 429–431)

| Layer | Responsibility | Book's example |
|---|---|---|
| Presentation / UI (MVC) | User interaction; controller takes events, view renders, model = business logic | Web view vs phone view of the same model |
| Business logic | Entities and actions, business rules, workflows | Enroll only if prerequisites done and fees paid; application-approval workflow |
| Data access | Interface to the database; object–relational mapping | Hibernate `Student` ↔ `student`; Django models |

### Why HTTP needs cookies (pp. 409–411)

- HTTP is **connectionless** so servers are not exhausted by held connections.
- Sessions are rebuilt per request: cookie `sessionid` = random identifier from a large space, set **after authentication**, also stored at the server.
- Never trust a cookie carrying the user id itself (it can be edited). Never use sequential session ids.
- Logout or time-out invalidates the session by dropping the id from the server's active list.

### Servlet essentials (pp. 411–416)

| Item | Fact |
|---|---|
| Base class | subclass `HttpServlet`; URL bound with `@WebServlet("PersonQuery")` |
| Request handling | form method `get` → `doGet()`, `post` → `doPost()`, dispatched by `service` |
| Threads | **new thread per request**, so requests run in parallel |
| Parameters | `request.getParameter("name")` |
| Output | `response.setContentType("text/html")`, `PrintWriter out = response.getWriter()` |
| Session | `getSession(false)` → existing or **null**; `getSession(true)` → creates one (sets cookie, creates object, links them) |
| Session state | `session.setAttribute("userid", userid)` / `session.getAttribute("userid")` |
| Life cycle | load class into JVM → `init()` once → `service()` per request → `destroy()` (possibly after idle time-out) |

### Password storage (footnote 4, p. 414)

```
user_password(user, salt, passwordhash)
passwordhash = hash(append(password, salt))
```

Hash, do not store plaintext. Per-user random salt so equal passwords give different hashes.

### Connection pooling (pp. 435–436)

1. A new JDBC connection costs several milliseconds.
2. Pool manager (in the application server or driver) keeps a set of open connections.
3. Request code borrows one (`DataSource.getConnection()`) and returns it (`close()`).
4. Empty pool → open a new connection, up to the database's concurrent maximum.
5. Long-idle connections may be closed.

### Caching (pp. 436–437)

| Cache | Reuse condition | Invalidation |
|---|---|---|
| Query result | Same query, result unchanged | Discard / recompute / incrementally update; SQL Server can notify on change |
| Web page / fragment | Same parameters, request does no updates | As for materialized views |
| memcached / Redis | Key hit, e.g. `fetch("r:"+key1)` | **Not automatic**: application issues `set` or `delete` |

Cached results and pages **are materialized views** (p. 436).

### Parallel application servers (p. 437)

- Router spreads requests across servers; **one session → one server** (e.g. by IP), because the server holds session state.
- Shared database gives a consistent view but can become the bottleneck: cache, use parallel databases, or web-service storage.

### SQL injection (pp. 438–439)

| Vulnerable code | Attack | Fix |
|---|---|---|
| `"… name like '%" + name + "%' "` | `'; <some SQL statement>; -- ` | Prepared statement (JDBC escapes the quote), or an escaping function |
| `"… order by " + orderAttribute` | Any string, even if the form shows a menu | Check the value is one of the allowed attribute names |

### XSS and XSRF defences (p. 440)

| Goal | Measures |
|---|---|
| Your site must not launch attacks | Strip or forbid HTML tags in user input; allow only carefully chosen constructs if formatting is needed |
| Your site must resist attacks from elsewhere | Check the referer; bind the session to its IP address; **never update on GET**; use the framework's CSRF protection |

### Authentication options (pp. 441–443)

| Mechanism | Key point |
|---|---|
| Password | Guessable and sniffable |
| Two-factor | Independent factors: smart card / USB device, one-time password device (synchronized clocks), SMS code |
| HTTPS | Authenticates the site, encrypts, prevents man-in-the-middle |
| LDAP / Active Directory | Central authentication within an organization, plus user information |
| Single sign-on (Kerberos, web SSO) | Authenticate once for many applications |
| SAML / OpenID | Cross-organization SSO; password never reaches the application |
| OAuth | Authorize resource access via a token |

### Why SQL authorization falls short in applications (pp. 443–445)

1. No end-user identity in the database (often one database user for the application server).
2. No tuple-level grants in standard SQL; one view per student is impractical.

Application-level authorization is flexible but mixed into code and has a large surface area. Row-level security (Oracle VPD, PostgreSQL, SQL Server) adds a predicate such as `ID = sys_context.user_id()` to every query, which can silently change query meaning.

### Audit trails (pp. 445–446)

- Record **what, who, when, from which IP**, at the business-action level (database triggers lack the end user).
- Protect the trail: copy each record at once to another machine, or use blockchain hashing.

### Encryption facts (pp. 447–450)

| Item | Value |
|---|---|
| AES | Symmetric, adopted 2000, Rijndael (Rijmen and Daemen), 128-bit blocks, keys 128/192/256 bits, XOR with a 128-bit round key per block |
| DES | Earlier standard, adopted 1977 |
| Public key basis | Primality testing is efficient; factoring has no known efficient algorithm |
| Keys | Public = P1·P2; private = (P1, P2); primes over 100 digits |
| Hybrid scheme | Exchange a random AES key with public-key encryption, then encrypt data symmetrically |
| Dictionary attacks | Defeated by random extra bits: initialization vector (AES) / salt |
| In-database encryption | Disk-block or attribute level; no encryption of primary/foreign keys; no indexes on encrypted attributes; keys in a master-key-encrypted wallet |

### Public and private key roles

| Use | Encrypt with | Decrypt / verify with |
|---|---|---|
| Send secret data to U2 | U2's **public** key E2 | U2's **private** key D2 |
| Challenge–response | User's **public** key (by the server) | User's **private** key (by the user) |
| Digital signature | Signer's **private** key | Signer's **public** key (anyone) |
| HTTPS session | Site's public key from its certificate, then a one-time symmetric key | Site's private key |

## Illustrations

Three-layer and two-layer web architectures (Figures 9.5 and 9.6, pp. 409–410):

```
Three-layer:
  browser --HTTP--> [ web server ] --> [ application server ] --> [ database server ] -- data

Two-layer (most common today):
  browser --HTTP--> [ web server + application server ] --> [ database server ] -- data
```

Session tracking with a cookie (pp. 410–411, 413–414):

```
browser                                   application server
   | -- POST login (user, password) ----->  check hash(password + salt)
   | <-- Set-Cookie: sessionid=<random> --  create session object, store id
   |                                        session.setAttribute("userid", ...)
   | -- GET /PersonQuery, cookie sessionid ->  getSession(false)
   |                                             id known   -> session object
   |                                             id unknown -> null -> login page
   | -- logout ---------------------------->  drop id from active sessions
```

Servlet life cycle (pp. 415–416):

```
first request ──> instance exists? ──no──> load class into JVM, create instance, init()  (once)
                        │yes                         │
                        └──────────────┬─────────────┘
                                       v
                     service(request, response)  in a new thread
                          ├── doGet()
                          └── doPost()
idle past time-out / shutdown ──> destroy()
```

Web application architecture (Figure 9.14, p. 430). The figure numbers its arrows; the order below follows the prose because the extraction lost most of the labels:

```
                internet
 web browser ─────────────> controller
      ^                     │      ^
      │                     v      │
      │                   model ───┘   (business logic, result object)
      │                     │
      │                     v
      │              data-access layer ──> database
      │                     
      └──── view <── result object from model
                 (HTML tailored to the device)

             all inside the web/application server
```

Ajax call flow for Figure 9.12 (pp. 424–425):

```
 user types "Sh" ──> jQuery autocomplete ──GET /autocomplete_name?term=Sh──> servlet
                                          <── ["Shankar", ...] (JSON array) ───
 click "Show details" ──> loadTableAsync()
     url = /person_query_ajax?persontype=student&name=Shankar
     myTable.ajax.url(url).load()   returns immediately
                                          <── {"data":[{"id":..,"name":..,"dept_name":..}]}
     DataTables fills the rows when the data arrive
```

Connection pool (p. 436):

```
 servlet threads          pool manager                 database
  T1 ──getConnection()──> [ c1 busy ]  ───────────────>
  T2 ──getConnection()──> [ c2 busy ]  ───────────────>
  T3 ──close()──────────> [ c3 free ]  (kept open)
                          [ c4 idle long ] -> may be closed
  pool empty -> open new connection (<= database maximum)
```

Parallel application servers (p. 437):

```
               ┌──> app server 1 ──┐
 clients ──> router ──> app server 2 ──┼──> shared database (possible bottleneck)
               └──> app server 3 ──┘
   all requests of one session (e.g. same IP) -> same app server
```

Certificate chain verification (p. 452):

```
 browser has root CA public key (built in)
        │ verifies
        v
 certificate of intermediate CA A  (contains K_A, signed by root)
        │ K_A decrypts E
        v
 site certificate: E = { site name, site public key Kc, cert of A }
        │
        v
 browser now trusts Kc -> HTTPS: encrypt with Kc, then switch to a one-time symmetric key
```

## Compared with Elmasri & Navathe

| Topic | Silberschatz Ch 9 | Elmasri & Navathe |
|---|---|---|
| Ways to program against a database | Assumes JDBC from its Ch 5; focuses on the web/app stack around it | [Ch 10](../course_book/ch10-sql-programming-techniques.md) §10.1–10.5: embedded SQL, SQLJ, SQL/CLI, JDBC, stored procedures, impedance mismatch |
| Web fundamentals (URL, HTML forms, `get`/`post`, HTTP statelessness, cookies, sessions) | §9.2, detailed | Not covered in this depth; Ch 11 uses `$_POST` and `$_SERVER` without discussing sessions |
| Servlets, JSP | §9.3–9.4 with full code, `HttpSession`, life cycle, Tomcat | [Ch 11](../course_book/ch11-web-database-programming-php.md) §11.4: one-line descriptions of servlets, JSP, JavaScript, JSON |
| PHP | One hello-world example (§9.4.1.2) | Ch 11 §11.1–11.3: whole chapter, PEAR DB, placeholders `?` |
| Django, Ajax, REST, mobile, PWA | Covered (§9.4.3, §9.5) | Not covered |
| Layers, MVC, ORM (Hibernate, Django) | §9.6 | Not covered in Ch 10–11 (object databases in E&N Ch 12) |
| Performance (pooling, caching, parallel app servers) | §9.7 | Not covered |
| SQL injection | §9.8.1: concatenation and `order by` examples; prepared statements and allow-lists | [Ch 30](../course_book/ch30-database-security.md) §30.4: SQL manipulation, code injection, function call injection; risks; bind variables, input filtering, function security. Ch 11 §11.3.2 warns about interpolated form values |
| XSS, CSRF, password leakage, two-factor, SSO, SAML/OAuth | §9.8.2–9.8.4 | Not covered |
| Fine-grained / row-level authorization | §9.8.5: application vs SQL, VPD, query-meaning pitfall | Ch 30 §30.3 (label-based) and §30.10 (Oracle label security, VPD) |
| Audit trail | §9.8.6: application-level trail, protection by copying or blockchain | Ch 30 §30.1.4: system log used as an audit trail, database audits by the DBA |
| Privacy | §9.8.7: date of birth + postal code re-identification | Ch 30 §30.1.6 (security vs privacy) and §30.8 (anonymization, distributed mining) |
| Encryption | §9.9: AES details, P1·P2 factoring idea, hybrid scheme, dictionary attacks, disk-block vs attribute encryption, wallet, challenge–response | Ch 30 §30.7: DES (56-bit effective key, 16 cycles) and AES, symmetric keys, Diffie–Hellman and RSA, signatures, certificate contents (DN, validity dates, issuer) |

Silberschatz is the better reference for Project 3's **architecture and engineering**: layering, DAO/ORM, connection pooling and web-specific attacks. Elmasri covers the **programming interfaces** (Ch 10) and the **formal security model** (DAC/MAC/RBAC, statistical and flow control, Ch 30) in more depth. Terminology differs slightly: Elmasri says *bind variables* or *parameterized statements*, Silberschatz says *prepared statements*; Elmasri's "three-tier" corresponds to Silberschatz's "three-layer" architecture.

## Common pitfalls

- **A cookie is not a session.** The cookie only carries a random identifier; the session state lives at the server (pp. 410–411).
- **Do not put the user id in a cookie** for secure applications, and do not use sequential session ids; both allow masquerading (p. 411).
- **`getSession(false)` returns null** when there is no valid session; it does not create one (p. 413).
- **`init()` runs once per servlet instance, not once per request.** Requests run in parallel threads, so servlet code must tolerate concurrency (pp. 413, 415).
- **Validation in JavaScript or HTML5 is not security.** The form's menu does not stop an attacker sending any `orderAttribute` value (p. 439).
- **Prepared statements fix values, not identifiers.** An attribute name in `order by` cannot be a parameter value; check it against an allow-list (p. 439).
- **GET must not update.** An `<img src="…transfermoney…">` tag can trigger it from another site (pp. 439–440).
- **Two passwords are not two factors**; the factors must not share a vulnerability (p. 441).
- **Two-factor authentication does not stop man-in-the-middle**; HTTPS does (p. 442).
- **Row-level security can change the meaning of aggregate queries** (average of my grades vs all grades) (p. 445).
- **Database-level audit trails usually miss the end user**; applications need their own trail (p. 445).
- **Removing the name does not anonymize**: date of birth plus postal code can identify a patient (p. 446).
- **Signing uses the private key, encrypting for someone uses their public key.** The roles are reversed (p. 451).
- **Encrypted attributes cannot be keys or be indexed** in typical databases (p. 450).
- **Cached query results go stale** like materialized views; memcached never invalidates by itself (pp. 436–437).
- **A pooled connection's `close()` returns it to the pool**; forgetting to close leaks pool connections (p. 436).
- **The book's code is illustrative.** Several figures contain pseudo-code lines and small errors (e.g. `Util::`, `return();`, `students.advisors`), noted in the section summaries above.

## Self-check

1. Why is HTTP connectionless, and how does an application still recognize that a request belongs to a logged-in session?
2. What three things does the server do when a login servlet calls `getSession(true)`?
3. Describe the servlet life cycle and say how parallel requests are handled.
4. How should passwords be stored, according to the book, and what is the salt for?
5. Name the three application layers and give one responsibility of each.
6. In Hibernate, what do `@Entity` and `@Id` do, and when is an updated object written back?
7. How does connection pooling work, and why is it needed?
8. Give the SQL injection string from the book for the `like` query and two defences against injection.
9. List the four measures the book suggests against XSS/XSRF launched from other sites.
10. Why can standard SQL authorization not express "each student sees only her own grades", and what does Oracle VPD do about it?
11. How do digital signatures use the key pair, and what does nonrepudiation mean?
12. Why does HTTPS switch to a symmetric key after authentication?

<details><summary>Answers</summary>

1. Computers limit simultaneous connections; if many clients held connections to one server, further users would be denied service. The application sends a cookie (e.g. `sessionid`) holding a random session identifier, set after authentication and also stored at the server. Each request returns the cookie; a match means an ongoing session (pp. 409–411).
2. It sets a cookie (e.g. `sessionId`) with a session identifier at the browser, creates a new session object, and associates the identifier with the object (p. 414).
3. On the first request the server loads the class into the JVM, creates an instance and calls `init()` once. Each request then calls `service()`, which calls `doGet` or `doPost`, by default in a new thread, so requests run in parallel. `destroy()` shuts the servlet down, possibly after an idle time-out (pp. 415–416).
4. Store a hash, not the plaintext: `user_password(user, salt, passwordhash)` with `passwordhash = hash(append(password, salt))`. The per-user random salt makes equal passwords hash to different values (p. 414).
5. Presentation (user interaction, often MVC with controller, view and model); business logic (entities, actions, business rules such as prerequisites before enrollment, and workflows); data access (interface to the database, including object–relational mapping) (pp. 429–431).
6. `@Entity` maps the class to a relation named by default after the class, with attributes named after the class attributes; `@Id` marks the primary key. An object retrieved with `session.get()` and changed in memory is saved automatically when the transaction commits (pp. 432–433).
7. Opening a JDBC connection takes several milliseconds, too slow per request at high rates. The pool manager keeps open connections; request code borrows one (`DataSource.getConnection()`) and returns it by closing it. If none is free, a new one is opened up to the database maximum; long-idle ones may be closed (pp. 435–436).
8. Input `'; <some SQL statement>; -- ` gives `select * from student where name like '%'; <some SQL statement>; -- %'`. Defences: prepared statements (JDBC escapes the quote) or an escaping function; for dynamic parts such as `order by`, check the value against allowed attribute names (pp. 438–439).
9. Check that the referer is valid (e.g. on the same site); restrict the session to the IP address where it was authenticated; never use GET to perform updates; use the framework's XSRF/CSRF protection (e.g. Django) (p. 440).
10. End users usually have no database identifiers (often one user for the whole application server), and standard SQL grants cover relations, views or attributes, not tuples; a view per student is impractical. VPD associates a function with `takes` that adds a predicate such as `ID = sys_context.user_id()` to every query, so each student sees only her tuples, at the risk of changing query meaning (pp. 443–445).
11. The signer encrypts with her private key; anyone verifies with her public key, and no one could produce the signed data without the private key. Nonrepudiation means she cannot later deny creating the data, unless her private key leaked (p. 451).
12. Public-/private-key encryption is much more expensive than symmetric encryption, so after authenticating the site with its certificate HTTPS creates a one-time symmetric key for the rest of the session (p. 452).

</details>
