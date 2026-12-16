#ifndef SEARCHMANAGER_H
#define SEARCHMANAGER_H

#include <iostream>
#include <cctype>
#include <vector>
#include "BookManager.h"

using namespace std;

class SearchManager
{
private:
    BookManager &manager;

public:
    // Constructor
    SearchManager(BookManager &bookManager)
        : manager(bookManager)
    {
    }

    // Case-insensitive partial match on title or author (used by the web server)
    vector<Book> search(string query)
    {
        auto lower = [](string s) {
            for (char &c : s)
                c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
            return s;
        };

        query = lower(query);
        vector<Book> results;

        for (const Book &book : manager.getBooks())
            if (lower(book.title).find(query) != string::npos ||
                lower(book.author).find(query) != string::npos)
                results.push_back(book);

        return results;
    }

    // Search by ID
    void searchByID(int bookID)
    {
        Book *book = manager.findByID(bookID);

        if (book == nullptr)
        {
            cout << "\nBook ID not found.\n";
        }
        else
        {
            manager.displayOneBook(*book);
        }
    }

    // Search by title
    void searchByTitle(string title)
    {
        manager.searchByTitle(title);
    }

    // Search by author
    void searchByAuthor(string author)
    {
        manager.searchByAuthor(author);
    }
};

#endif
