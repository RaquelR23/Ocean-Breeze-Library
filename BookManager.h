#ifndef BOOKMANAGER_H
#define BOOKMANAGER_H

#include <iostream>
#include <list>
#include <unordered_map>
#include <string>
#include "Book.h"

using namespace std;

class BookManager
{
private:
    list<Book> books;

    // Hash table for searching books by ID
    unordered_map<int, list<Book>::iterator> bookTable;

public:
    // Add a book
    bool addBook(Book book)
    {
        if (bookTable.find(book.bookID) != bookTable.end())
        {
            cout << "\nA book with that ID already exists.\n";
            return false;
        }

        books.push_back(book);

        auto it = books.end();
        --it;

        bookTable[book.bookID] = it;

        cout << "\nBook added successfully!\n";
        return true;
    }

    // Remove a book
    bool removeBook(int id, Book &removedBook)
    {
        auto found = bookTable.find(id);

        if (found == bookTable.end())
        {
            cout << "\nBook ID not found.\n";
            return false;
        }

        removedBook = *(found->second);

        books.erase(found->second);
        bookTable.erase(found);

        cout << "\nBook removed successfully!\n";
        return true;
    }

    // Restore a removed book
    bool restoreBook(Book book)
    {
        if (bookTable.find(book.bookID) != bookTable.end())
            return false;

        books.push_back(book);

        auto it = books.end();
        --it;

        bookTable[book.bookID] = it;

        return true;
    }

    // Update reading status
    bool updateStatus(int id, string newStatus, string &oldStatus)
    {
        auto found = bookTable.find(id);

        if (found == bookTable.end())
        {
            cout << "\nBook ID not found.\n";
            return false;
        }

        oldStatus = found->second->readingStatus;

        found->second->readingStatus = newStatus;

        cout << "\nReading status updated!\n";

        return true;
    }

    // Find a book using its ID
    Book *findByID(int id)
    {
        auto found = bookTable.find(id);

        if (found == bookTable.end())
            return nullptr;

        return &(*(found->second));
    }

    // Display all books
    void displayBooks()
    {
        if (books.empty())
        {
            cout << "\nYour library is empty.\n";
            return;
        }

        cout << "\n========== YOUR BOOKS ==========\n";

        for (const Book &book : books)
        {
            displayOneBook(book);
        }
    }

    // Display one book
    void displayOneBook(const Book &book)
    {
        cout << "\nBook ID: " << book.bookID << endl;
        cout << "Title: " << book.title << endl;
        cout << "Author: " << book.author << endl;
        cout << "Genre: " << book.genre << endl;
        cout << "Status: " << book.readingStatus << endl;

        cout << "-------------------------------\n";
    }

    // Search by title
    void searchByTitle(string searchTitle)
    {
        bool found = false;

        for (const Book &book : books)
        {
            if (book.title == searchTitle)
            {
                displayOneBook(book);
                found = true;
            }
        }

        if (!found)
            cout << "\nNo book with that title was found.\n";
    }

    // Search by author
    void searchByAuthor(string searchAuthor)
    {
        bool found = false;

        for (const Book &book : books)
        {
            if (book.author == searchAuthor)
            {
                displayOneBook(book);
                found = true;
            }
        }

        if (!found)
            cout << "\nNo books by that author were found.\n";
    }

    // Display books by reading status
    void displayByStatus(string status)
    {
        bool found = false;

        for (const Book &book : books)
        {
            if (book.readingStatus == status)
            {
                displayOneBook(book);
                found = true;
            }
        }

        if (!found)
            cout << "\nNo books found in this category.\n";
    }

    // Display books by genre
    void displayByGenre(string genre)
    {
        bool found = false;

        for (const Book &book : books)
        {
            if (book.genre == genre)
            {
                displayOneBook(book);
                found = true;
            }
        }

        if (!found)
            cout << "\nNo books found in that genre.\n";
    }

    // Return the book list
    list<Book> &getBooks()
    {
        return books;
    }

    const list<Book> &getBooks() const
    {
        return books;
    }

    // Clear the library before loading saved books
    void clearBooks()
    {
        books.clear();
        bookTable.clear();
    }
};

#endif
