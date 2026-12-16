// Tests for Ocean Breeze Library. No framework needed: compile this file and run it.
// Uses its own temporary files, so your books.txt and reading_list.txt are not touched.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#include "BookManager.h"
#include "SearchManager.h"
#include "ReadingManager.h"
#include "GenreManager.h"
#include "RecommendationManager.h"
#include "FileManager.h"

int passed = 0, failed = 0;
ostream out(cout.rdbuf()); // test results; cout itself is silenced while testing

void check(bool condition, const string &name)
{
    out << (condition ? "  PASS  " : "  FAIL  ") << name << "\n";
    condition ? ++passed : ++failed;
}

void section(const string &name) { out << "\n"
                                       << name << "\n"; }

void fill(BookManager &m)
{
    m.clearBooks();
    m.addBook({1, "The Hobbit", "J.R.R. Tolkien", "Fantasy", "Completed"});
    m.addBook({2, "Fourth Wing", "Rebecca Yarros", "Fantasy", "Currently Reading"});
    m.addBook({3, "Cinder", "Marissa Meyer", "Science Fiction", "Want to Read"});
}

int main()
{
    ostringstream silenced;
    streambuf *console = cout.rdbuf(silenced.rdbuf());
    using IDs = vector<int>;
    BookManager m;

    section("BookManager");
    fill(m);
    check(m.getBooks().size() == 3, "adds books");
    check(!m.addBook({1, "Other", "X", "Y", "Completed"}), "rejects a duplicate ID");
    check(m.findByID(1)->title == "The Hobbit", "duplicate does not overwrite the original");
    check(m.findByID(999) == nullptr, "missing ID returns nullptr");
    string old;
    check(m.updateStatus(3, "Completed", old), "updates a status");
    check(old == "Want to Read", "returns the previous status");
    check(!m.updateStatus(999, "Completed", old), "cannot update a missing book");
    Book removed;
    check(m.removeBook(2, removed), "removes a book");
    check(removed.title == "Fourth Wing", "returns the removed book");
    check(!m.removeBook(2, removed), "cannot remove the same book twice");
    check(m.restoreBook(removed), "restores a removed book");
    check(!m.restoreBook(removed), "cannot restore over an existing ID");
    m.clearBooks();
    check(m.getBooks().empty() && !m.findByID(1), "clears the list and the hash table");

    section("SearchManager");
    fill(m);
    SearchManager s(m);
    check(s.search("Cinder").size() == 1, "finds by title");
    check(s.search("Yarros").size() == 1, "finds by author");
    check(s.search("tOlK").size() == 1, "partial and case-insensitive");
    check(s.search("").size() == 3, "empty search returns everything");
    check(s.search("zzzz").empty(), "no match returns nothing");

    section("GenreManager");
    GenreManager g;
    check(g.getGenres(m) == vector<string>{"Fantasy", "Science Fiction"}, "genres are unique and A-Z");
    m.addBook({4, "Emma", "Jane Austen", "Classic", "Completed"});
    check(g.getGenres(m).front() == "Classic", "rebuilds after a new genre is added");
    BookManager empty;
    check(g.getGenres(empty).empty(), "empty library has no genres");

    section("RecommendationManager");
    fill(m);
    RecommendationManager r;
    check(r.getRecommendations(1, m) == IDs{2}, "recommends a book in the same genre");
    check(r.getRecommendations(2, m) == IDs{1}, "connection works both ways");
    check(r.getRecommendations(3, m).empty(), "nothing when the genre has one book");
    check(r.getRecommendations(999, m).empty(), "nothing for a missing ID");

    section("Reading list (queue)");
    {
        ReadingManager q;
        check(q.addToReadingList(3), "adds to the list");
        q.addToReadingList(1);
        q.addToReadingList(2);
        check(q.getReadingList() == IDs{3, 1, 2}, "keeps first-in order");
        check(!q.addToReadingList(1), "rejects a duplicate");
        check(q.removeFromReadingList(1), "removes from the middle");
        check(q.getReadingList() == IDs{3, 2}, "remaining order is unchanged");
        check(!q.removeFromReadingList(999), "cannot remove an ID that is not queued");
    }

    section("Undo (stack)");
    {
        fill(m);
        ReadingManager u;
        check(u.undoLastAction(m) == "There are no actions to undo.", "empty stack is handled");

        Book added(10, "Dune", "Frank Herbert", "Science Fiction", "Want to Read");
        m.addBook(added);
        u.recordAdd(added);
        u.undoLastAction(m);
        check(!m.findByID(10), "undoes an add");

        Book before = *m.findByID(3);
        m.updateStatus(3, "Completed", old);
        u.recordUpdate(before, old);
        u.undoLastAction(m);
        check(m.findByID(3)->readingStatus == "Want to Read", "undoes a status change");

        before = *m.findByID(3);
        u.recordEdit(before);
        m.findByID(3)->title = "Wrong Title";
        u.undoLastAction(m);
        check(m.findByID(3)->title == "Cinder", "undoes an edit");

        u.addToReadingList(1);
        u.addToReadingList(2);
        u.addToReadingList(3);
        m.removeBook(2, removed);
        u.recordRemove(removed);
        check(u.getReadingList() == IDs{1, 3}, "deleting a book takes it off the reading list");
        u.undoLastAction(m);
        check(m.findByID(2) != nullptr, "undoes a delete");
        check(u.getReadingList() == IDs{1, 2, 3}, "undo puts it back in the same queue position");

        m.removeBook(2, removed);
        u.recordRemove(removed);
        m.addBook({2, "Impostor", "X", "Y", "Completed"});
        u.undoLastAction(m);
        check(m.findByID(2)->title == "Impostor", "undo will not overwrite a reused ID");

        fill(m);
        ReadingManager l;
        Book before1 = *m.findByID(3);
        l.recordEdit(before1);
        m.findByID(3)->title = "First";
        l.recordEdit(*m.findByID(3));
        m.findByID(3)->title = "Second";
        l.undoLastAction(m);
        check(m.findByID(3)->title == "First", "most recent action is undone first");
        l.undoLastAction(m);
        check(m.findByID(3)->title == "Cinder", "then the one before it");
    }

    section("Saving and loading");
    {
        const string books = "test_books_tmp.txt", list = "test_list_tmp.txt";
        remove(books.c_str());
        remove(list.c_str());
        FileManager f;
        BookManager loaded;
        check(!f.loadBooks(books, loaded), "missing file returns false");

        fill(m);
        m.addBook({5, "The \"Best\" Book", "A. Writer", "Drama", "Completed", "https://example.com/a.jpg"});
        check(f.saveBooks(books, m), "saves to a file");
        check(f.loadBooks(books, loaded) && loaded.getBooks().size() == 4, "loads every book back");
        check(loaded.findByID(5) && loaded.findByID(5)->title == "The \"Best\" Book", "quotes in a title survive");
        check(loaded.findByID(5) && loaded.findByID(5)->coverURL == "https://example.com/a.jpg", "cover URL survives");

        ofstream(books) << "7 \"Emma\" \"Jane Austen\" \"Classic\" \"Completed\"\n";
        check(f.loadBooks(books, loaded) && loaded.findByID(7), "old format without a cover loads");

        ofstream(books) << "garbage\n8 \"Persuasion\" \"Jane Austen\" \"Classic\" \"Completed\"\n";
        check(f.loadBooks(books, loaded) && loaded.findByID(8), "a corrupted line is skipped");

        {
            ReadingManager a;
            a.load(list);
            a.addToReadingList(9);
            a.addToReadingList(4);
        }
        ReadingManager b;
        b.load(list);
        check(b.getReadingList() == IDs{9, 4}, "reading list survives a restart");

        remove(books.c_str());
        remove(list.c_str());
    }

    cout.rdbuf(console);
    out << "\n"
        << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}

//$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
// g++ --version
// g++ -std=c++17 test.cpp -o run_tests.exe
//.\run_tests.exe