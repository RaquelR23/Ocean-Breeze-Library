# Ocean Breeze Library

A personal library and book tracker. Keep track of the books you own, what you're reading now, what you've finished and what you want to read next.

The backend is written in **C++17** and the website is built with **HTML, CSS and JavaScript**. A small local web server connects the two. There is also a console version that uses the same data.

## Features

- **Manage books**: add, edit and delete books with a title, author, genre and ID
- **Track progress**: mark books as _Want to Read_, _Currently Reading_ or _Completed_
- **Search**: find books by title or author (partial and case-insensitive on the website, exact match in the console)
- **Filter and sort**: filter by genre, sort by recently added, title or author
- **Reading list**: queue up the books you want to read next
- **Recommendations**: see other books in your library from the same genre
- **Undo**: reverse recent adds, deletes, status changes and website edits
- **Cover images**: add a cover to any book with an image URL
- **Statistics**: see how many books are in each category
- **Persistent storage**: your library and reading list are saved between sessions

## Data structures used

| Data structure     | Implementation                                    | Used for                | Why                                                           | File                      |
| ------------------ | ------------------------------------------------- | ----------------------- | ------------------------------------------------------------- | ------------------------- |
| Doubly linked list | `std::list<Book>`                                 | Storing the books       | Removing a book doesn't invalidate iterators to the others    | `BookManager.h`           |
| Hash table         | `std::unordered_map`                              | Finding a book by ID    | Maps each ID to its list node for O(1) average lookup         | `BookManager.h`           |
| Binary search tree | Custom `GenreNode` tree                           | Listing genres          | An in-order traversal gives unique genres from A to Z         | `GenreManager.h`          |
| Queue              | `std::queue<int>`                                 | Reading list            | First in, first out: books stay in the order they were queued | `ReadingManager.h`        |
| Set                | `std::set<int>`                                   | Reading list membership | Prevents queueing the same book twice, O(log n)               | `ReadingManager.h`        |
| Stack              | `std::stack<Action>`                              | Undo history            | Last in, first out: the most recent action is undone first    | `ReadingManager.h`        |
| Graph              | Adjacency list, `std::map<int, std::vector<int>>` | Recommendations         | Books are nodes, with edges between books that share a genre  | `RecommendationManager.h` |

## Project structure

```
├── frontend/
│   ├── index.html              # Page layout
│   ├── style.css               # Styling
│   └── script.js               # UI logic and API calls
├── third_party/
│   ├── httplib.h               # cpp-httplib (HTTP server)
│   └── json.hpp                # nlohmann/json (JSON parsing)
├── Book.h                      # Book class
├── BookManager.h               # Book storage and lookup
├── SearchManager.h             # Search
├── GenreManager.h              # Genre tree
├── ReadingManager.h            # Reading list and undo
├── RecommendationManager.h     # Recommendation graph
├── FileManager.h               # Saving and loading
├── server.cpp                  # Website version (entry point)
├── main.cpp                    # Console version (entry point)
├── tests.cpp                   # Tests
└── CMakeLists.txt              # CMake build
```

## Getting started

### Requirements

- A C++17 compiler (g++, Clang or Visual Studio)
- A web browser
- [Git](https://git-scm.com/downloads) (optional)

No libraries need to be installed. The two dependencies are included in `third_party/`.

### 1. Download the project

With Git (replace the URL with this repository's URL):

```bash
git clone https://github.com/YOUR-USERNAME/ocean-breeze-library.git
cd ocean-breeze-library
```

Without Git: click the green **Code** button on GitHub, choose **Download ZIP**, unzip it and open a terminal in the unzipped folder.

### 2. Build

Run the command for your system from the project folder.

**Windows (MinGW / MSYS2, in PowerShell)**

```powershell
g++ -std=c++17 -D_WIN32_WINNT=0x0A00 "-Wa,-mbig-obj" server.cpp -o library_server.exe -static -lws2_32
```

**Windows (Visual Studio, in the x64 Native Tools Command Prompt)**

```bat
cl /EHsc /std:c++17 /bigobj /D_WIN32_WINNT=0x0A00 server.cpp /Fe:library_server.exe ws2_32.lib
```

**macOS**

```bash
clang++ -std=c++17 -pthread server.cpp -o library_server
```

**Linux**

```bash
g++ -std=c++17 -pthread server.cpp -o library_server
```

**CMake (any system)**

```bash
cmake -S . -B build
cmake --build build
```

With CMake, the programs are created inside `build/` (or `build/Debug/` with Visual Studio). Still run them from the project folder.

### 3. Run

| System                   | Command                |
| ------------------------ | ---------------------- |
| Windows (PowerShell)     | `.\library_server.exe` |
| Windows (Command Prompt) | `library_server.exe`   |
| macOS / Linux            | `./library_server`     |

Then open **http://localhost:8080** in your browser. Keep the terminal open while you use the site, and press `Ctrl+C` to stop it.

> **Note:** Run the program from the project folder, since it looks for `frontend/` there. Don't open `index.html` directly, because the page needs the C++ server.

## Usage

| To do this                     | Do this                                                                                   |
| ------------------------------ | ----------------------------------------------------------------------------------------- |
| Add a book                     | Click **Add a book**, fill in the form and click **Save book**                            |
| Edit a book                    | Click **Edit** on its card                                                                |
| Change its status              | Click **Change status** to cycle through the three statuses                               |
| Delete a book                  | Click **Delete** and confirm                                                              |
| Queue a book                   | Click **＋ Reading list**, then open **Reading List** in the sidebar                      |
| Get recommendations            | Click **Similar** on a book                                                               |
| Undo                           | Click **Undo** at the top of the page                                                     |
| Add a cover from the web       | Paste the image address into **Cover image URL**                                          |
| Add a cover from your computer | Put the image in `frontend/covers/` and use `http://localhost:8080/covers/your-image.jpg` |

To use a different port, pass it when starting the server, e.g. `./library_server 8090`, and open `http://localhost:8090`. Cover links to `localhost` include the port, so they need the same change.

### Console version

```bash
g++ -std=c++17 main.cpp -o library_cli
./library_cli
```

Choose options by typing a number from the menu.

## Running the tests

```bash
g++ -std=c++17 tests.cpp -o run_tests
./run_tests
```

The 49 tests cover the C++ classes, including search, undo, the reading list, recommendations and file saving. They use temporary files and don't touch your library.

## Notes

- Books are saved in `books.txt` and the reading list in `reading_list.txt`, both in the project folder.
- Don't run the website and console versions at the same time, since they share those files.
- Undo history is cleared when the program closes.
- The server only listens on your own computer (`127.0.0.1`).

## Built with

- C++17
- HTML, CSS, JavaScript
- [cpp-httplib](https://github.com/yhirose/cpp-httplib)
- [nlohmann/json](https://github.com/nlohmann/json)
