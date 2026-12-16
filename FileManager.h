#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <filesystem>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

#include "BookManager.h"

using namespace std;

class FileManager
{
public:
    // Writes to a temp file first, so a crash can't leave a half-written library
    bool saveBooks(string filename, BookManager &manager)
    {
        const string tempName = filename + ".tmp";
        ofstream outputFile(tempName);

        if (!outputFile)
        {
            cout << "\nError: Could not save the library file.\n";
            return false;
        }

        for (const Book &book : manager.getBooks())
        {
            outputFile << book.bookID << " "
                       << quoted(book.title) << " "
                       << quoted(book.author) << " "
                       << quoted(book.genre) << " "
                       << quoted(book.readingStatus) << " "
                       << quoted(book.coverURL)
                       << "\n";
        }

        outputFile.close();

        error_code error;
        if (outputFile)
            filesystem::rename(tempName, filename, error);

        if (!outputFile || error)
        {
            cout << "\nError: Could not save the library file.\n";
            return false;
        }

        return true;
    }

    // Reads one book per line. The cover is optional, so old books.txt files still load.
    bool loadBooks(string filename, BookManager &manager)
    {
        ifstream inputFile(filename);

        if (!inputFile)
            return false;

        manager.clearBooks();

        string line;
        while (getline(inputFile, line))
        {
            if (line.find_first_not_of(" \t\r") == string::npos)
                continue;

            istringstream in(line);
            Book book;

            if (!(in >> book.bookID >> quoted(book.title) >> quoted(book.author)
                     >> quoted(book.genre) >> quoted(book.readingStatus)))
            {
                cout << "Skipping unreadable line: " << line << "\n";
                continue;
            }

            if (!(in >> quoted(book.coverURL)))
                book.coverURL.clear();

            manager.addBook(book);
        }

        return true;
    }
};

#endif
