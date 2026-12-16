#ifndef BOOK_H
#define BOOK_H

#include <string>

using namespace std;

class Book
{
public:
    int bookID;
    string title;
    string author;
    string genre;
    string readingStatus;
    string coverURL;

    Book()
    {
        bookID = 0;
    }

    Book(int id, string t, string a, string g, string status, string cover = "")
    {
        bookID = id;
        title = t;
        author = a;
        genre = g;
        readingStatus = status;
        coverURL = cover;
    }
};

#endif
