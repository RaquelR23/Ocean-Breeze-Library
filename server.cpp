// Web server: serves the frontend and exposes your C++ classes as a JSON API.
// httplib must come before the project headers (they use "using namespace std").
#include "third_party/httplib.h"
#include "third_party/json.hpp"

#include <filesystem>
#include <mutex>

#include "BookManager.h"
#include "SearchManager.h"
#include "ReadingManager.h"
#include "GenreManager.h"
#include "RecommendationManager.h"
#include "FileManager.h"

using json = nlohmann::json;
using Req = httplib::Request;
using Res = httplib::Response;

const string BOOKS_FILE = "books.txt";
const string LIST_FILE = "reading_list.txt";

BookManager bookManager;
SearchManager searchManager(bookManager);
ReadingManager readingManager;
GenreManager genreManager;
RecommendationManager recommendationManager;
FileManager fileManager;
std::mutex libraryMutex; // httplib is multithreaded; the managers are not

json toJson(const Book &b)
{
    return {{"id", b.bookID}, {"title", b.title}, {"author", b.author}, {"genre", b.genre}, {"status", b.readingStatus}, {"cover", b.coverURL}};
}

void reply(Res &res, const json &body, int status = 200)
{
    res.status = status;
    res.set_content(body.dump(-1, ' ', false, json::error_handler_t::replace), "application/json");
}

void fail(Res &res, int status, const string &message)
{
    reply(res, {{"error", message}}, status);
}

bool validStatus(const string &s)
{
    return s == "Want to Read" || s == "Currently Reading" || s == "Completed";
}

int parseID(const string &text)
{
    try
    {
        return stoi(text);
    }
    catch (...)
    {
        return -1;
    }
}

string trim(const string &s)
{
    auto a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

bool parseBook(const Req &req, Res &res, Book &book)
{
    json j = json::parse(req.body, nullptr, false);
    if (!j.is_object())
    {
        fail(res, 400, "Invalid request.");
        return false;
    }

    auto text = [&](const char *key)
    {
        return j.contains(key) && j[key].is_string() ? trim(j[key].get<string>()) : string();
    };

    if (!j.contains("id") || !j["id"].is_number_integer() ||
        j["id"].get<long long>() < 1 || j["id"].get<long long>() > numeric_limits<int>::max())
    {
        fail(res, 400, "Book ID must be a positive whole number.");
        return false;
    }

    book = Book(j["id"].get<int>(), text("title"), text("author"), text("genre"),
                text("status"), text("cover"));

    if (book.title.empty() || book.author.empty() || book.genre.empty())
    {
        fail(res, 400, "Title, author and genre are required.");
        return false;
    }
    if (!validStatus(book.readingStatus))
    {
        fail(res, 400, "Invalid reading status.");
        return false;
    }
    for (const string *s : {&book.title, &book.author, &book.genre, &book.coverURL})
        if (s->find_first_of("\r\n") != string::npos)
        {
            fail(res, 400, "Fields cannot contain line breaks.");
            return false;
        }
    return true;
}

bool persist(Res &res)
{
    if (fileManager.saveBooks(BOOKS_FILE, bookManager))
        return true;
    fail(res, 500, "The change was made but could not be saved to books.txt.");
    return false;
}

int main(int argc, char **argv)
{
    int port = argc > 1 ? parseID(argv[1]) : 8080;
    if (port < 1 || port > 65535)
    {
        cout << "Invalid port.\n";
        return 1;
    }

    if (!std::filesystem::exists("frontend/index.html"))
    {
        cout << "Can't find frontend/index.html. Run the server from the project folder.\n";
        return 1;
    }

    if (!fileManager.loadBooks(BOOKS_FILE, bookManager))
    {
        bookManager.addBook({1, "The Hobbit", "J.R.R. Tolkien", "Fantasy", "Completed"});
        bookManager.addBook({2, "Fourth Wing", "Rebecca Yarros", "Fantasy", "Currently Reading"});
        bookManager.addBook({3, "Cinder", "Marissa Meyer", "Science Fiction", "Want to Read"});
        bookManager.addBook({4, "The Night Circus", "Erin Morgenstern", "Fantasy", "Want to Read"});
        fileManager.saveBooks(BOOKS_FILE, bookManager);
    }
    readingManager.load(LIST_FILE);

    httplib::Server server;
    server.set_mount_point("/", "./frontend");

    // Only accept requests addressed to this machine, and only JSON writes,
    // so other websites open in your browser can't touch the library.
    server.set_pre_routing_handler([](const Req &req, Res &res)
                                   {
        string host = req.get_header_value("Host");
        host = host.substr(0, host.find(':'));
        bool local = host == "localhost" || host == "127.0.0.1";
        bool write = req.method != "GET" && req.method != "HEAD";
        bool isJson = req.get_header_value("Content-Type").find("application/json") == 0;
        if (!local || (write && !isJson)) {
            fail(res, 403, "Request refused.");
            return httplib::Server::HandlerResponse::Handled;
        }
        return httplib::Server::HandlerResponse::Unhandled; });

    server.Get("/api/books", [](const Req &req, Res &res)
               {
        std::lock_guard<std::mutex> lock(libraryMutex);
        json out = json::array();
        for (const Book &b : searchManager.search(req.get_param_value("q")))
            out.push_back(toJson(b));
        reply(res, out); });

    server.Get("/api/summary", [](const Req &, Res &res)
               {
        std::lock_guard<std::mutex> lock(libraryMutex);
        int reading = 0, completed = 0, want = 0, nextID = 1;
        for (const Book &b : bookManager.getBooks()) {
            reading += b.readingStatus == "Currently Reading";
            completed += b.readingStatus == "Completed";
            want += b.readingStatus == "Want to Read";
            if (b.bookID >= nextID && b.bookID < numeric_limits<int>::max()) nextID = b.bookID + 1;
        }
        reply(res, {{"total", bookManager.getBooks().size()}, {"reading", reading},
                    {"completed", completed}, {"want", want}, {"nextId", nextID},
                    {"genres", genreManager.getGenres(bookManager)},
                    {"readingList", readingManager.getReadingList()}}); });

    server.Post("/api/books", [](const Req &req, Res &res)
                {
        Book book;
        if (!parseBook(req, res, book)) return;
        std::lock_guard<std::mutex> lock(libraryMutex);
        if (!bookManager.addBook(book)) return fail(res, 409, "A book with that ID already exists.");
        readingManager.recordAdd(book);
        if (persist(res)) reply(res, toJson(book), 201); });

    server.Put(R"(/api/books/(\d+))", [](const Req &req, Res &res)
               {
        Book book;
        if (!parseBook(req, res, book)) return;
        if (book.bookID != parseID(req.matches[1])) return fail(res, 400, "Book ID cannot be changed.");
        std::lock_guard<std::mutex> lock(libraryMutex);
        Book *existing = bookManager.findByID(book.bookID);
        if (!existing) return fail(res, 404, "Book ID not found.");
        readingManager.recordEdit(*existing);
        *existing = book;
        if (persist(res)) reply(res, toJson(book)); });

    server.Patch(R"(/api/books/(\d+)/status)", [](const Req &req, Res &res)
                 {
        json j = json::parse(req.body, nullptr, false);
        if (!j.is_object() || !j.contains("status") || !j["status"].is_string() ||
            !validStatus(j["status"].get<string>()))
            return fail(res, 400, "Invalid reading status.");
        int id = parseID(req.matches[1]);
        std::lock_guard<std::mutex> lock(libraryMutex);
        Book *book = bookManager.findByID(id);
        if (!book) return fail(res, 404, "Book ID not found.");
        Book oldBook = *book;
        string oldStatus;
        bookManager.updateStatus(id, j["status"].get<string>(), oldStatus);
        readingManager.recordUpdate(oldBook, oldStatus);
        if (persist(res)) reply(res, toJson(*book)); });

    server.Delete(R"(/api/books/(\d+))", [](const Req &req, Res &res)
                  {
        std::lock_guard<std::mutex> lock(libraryMutex);
        Book removed;
        if (!bookManager.removeBook(parseID(req.matches[1]), removed))
            return fail(res, 404, "Book ID not found.");
        readingManager.recordRemove(removed);
        if (persist(res)) reply(res, toJson(removed)); });

    server.Post(R"(/api/reading-list/(\d+))", [](const Req &req, Res &res)
                {
        int id = parseID(req.matches[1]);
        std::lock_guard<std::mutex> lock(libraryMutex);
        if (!bookManager.findByID(id)) return fail(res, 404, "Book ID not found.");
        if (!readingManager.addToReadingList(id)) return fail(res, 409, "This book is already in your reading list.");
        reply(res, {{"ok", true}}, 201); });

    server.Delete(R"(/api/reading-list/(\d+))", [](const Req &req, Res &res)
                  {
        std::lock_guard<std::mutex> lock(libraryMutex);
        if (!readingManager.removeFromReadingList(parseID(req.matches[1])))
            return fail(res, 404, "That book is not in your reading list.");
        reply(res, {{"ok", true}}); });

    server.Get(R"(/api/books/(\d+)/recommendations)", [](const Req &req, Res &res)
               {
        int id = parseID(req.matches[1]);
        std::lock_guard<std::mutex> lock(libraryMutex);
        if (!bookManager.findByID(id)) return fail(res, 404, "Book ID not found.");
        json out = json::array();
        for (int other : recommendationManager.getRecommendations(id, bookManager))
            if (Book *b = bookManager.findByID(other)) out.push_back(toJson(*b));
        reply(res, out); });

    server.Post("/api/undo", [](const Req &, Res &res)
                {
        std::lock_guard<std::mutex> lock(libraryMutex);
        string message = readingManager.undoLastAction(bookManager);
        if (persist(res)) reply(res, {{"message", message}}); });

    if (!server.bind_to_port("127.0.0.1", port))
    {
        cout << "Port " << port << " is busy. Try another one, e.g. 8090\n";
        return 1;
    }
    cout << "\nOcean Breeze Library is running.\nOpen http://localhost:" << port
         << " in your browser. Press Ctrl+C to stop.\n"
         << flush;
    server.listen_after_bind();
}
