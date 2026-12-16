#include <iostream>
#include <string>
#include <limits>

#include "Book.h"
#include "BookManager.h"
#include "SearchManager.h"
#include "ReadingManager.h"
#include "GenreManager.h"
#include "RecommendationManager.h"
#include "FileManager.h"

using namespace std;

// Get a valid integer from the user
int getInteger(string message)
{
    int number;

    while (true)
    {
        cout << message;

        if (cin >> number)
        {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return number;
        }

        if (cin.eof())
            return 13; // input closed: exit instead of looping forever

        cout << "\nPlease enter a valid number.\n";

        cin.clear();

        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// Get reading status
string getReadingStatus()
{
    int choice;

    cout << "\nChoose reading status:\n";
    cout << "1. Want to Read\n";
    cout << "2. Currently Reading\n";
    cout << "3. Completed\n";

    choice = getInteger("Enter status option: ");

    if (choice == 1)
        return "Want to Read";

    else if (choice == 2)
        return "Currently Reading";

    else if (choice == 3)
        return "Completed";

    cout << "Invalid choice. Status set to Want to Read.\n";

    return "Want to Read";
}

int main()
{
    // Create manager objects
    BookManager bookManager;

    SearchManager searchManager(bookManager);

    ReadingManager readingManager;

    GenreManager genreManager;

    RecommendationManager recommendationManager;

    FileManager fileManager;

    const string filename = "books.txt";

    // Load saved books when the program starts
    if (fileManager.loadBooks(filename, bookManager))
    {
        cout << "Your saved library was loaded.\n";
    }
    else
    {
        cout << "No saved library found. Starting a new collection.\n";
    }

    readingManager.load("reading_list.txt");

    int choice = 0;

    // Welcome message
    cout << "\n====================================\n";
    cout << "  PERSONAL LIBRARY & BOOK TRACKER\n";
    cout << "====================================\n";

    // Main menu
    do
    {
        cout << "\n============== MAIN MENU ==============\n";

        cout << "1. Add a book\n";
        cout << "2. Display all books\n";
        cout << "3. Search for a book\n";
        cout << "4. Update reading status\n";
        cout << "5. Remove a book\n";
        cout << "6. Add a book to reading list\n";
        cout << "7. Display reading list\n";
        cout << "8. Display completed books (history)\n";
        cout << "9. Display genres (A-Z)\n";
        cout << "10. Get book recommendations\n";
        cout << "11. Undo last action\n";
        cout << "12. Save library\n";
        cout << "13. Exit\n";

        choice = getInteger("\nChoose an option: ");

        // 1. Add a book
        if (choice == 1)
        {
            int id = getInteger("\nEnter book ID: ");

            string title;
            string author;
            string genre;
            string status;

            cout << "Enter title: ";
            getline(cin, title);

            cout << "Enter author: ";
            getline(cin, author);

            cout << "Enter genre: ";
            getline(cin, genre);

            status = getReadingStatus();

            Book newBook(id, title, author, genre, status);

            if (bookManager.addBook(newBook))
            {
                readingManager.recordAdd(newBook);

                fileManager.saveBooks(filename, bookManager);
            }
        }

        // 2. Display all books
        else if (choice == 2)
        {
            bookManager.displayBooks();
        }

        // 3. Search for a book
        else if (choice == 3)
        {
            cout << "\n========== SEARCH MENU ==========\n";

            cout << "1. Search by book ID\n";
            cout << "2. Search by title\n";
            cout << "3. Search by author\n";

            int searchChoice = getInteger("Choose search option: ");

            if (searchChoice == 1)
            {
                int id = getInteger("Enter book ID: ");

                searchManager.searchByID(id);
            }

            else if (searchChoice == 2)
            {
                string title;

                cout << "Enter book title: ";
                getline(cin, title);

                searchManager.searchByTitle(title);
            }

            else if (searchChoice == 3)
            {
                string author;

                cout << "Enter author name: ";
                getline(cin, author);

                searchManager.searchByAuthor(author);
            }

            else
            {
                cout << "\nInvalid search option.\n";
            }
        }

        // 4. Update reading status
        else if (choice == 4)
        {
            int id = getInteger("\nEnter book ID: ");

            string newStatus = getReadingStatus();

            Book *book = bookManager.findByID(id);

            if (book != nullptr)
            {
                Book oldBook = *book;

                string oldStatus;

                if (bookManager.updateStatus(id, newStatus, oldStatus))
                {
                    readingManager.recordUpdate(oldBook, oldStatus);

                    fileManager.saveBooks(filename, bookManager);
                }
            }

            else
            {
                cout << "\nBook ID not found.\n";
            }
        }

        // 5. Remove a book
        else if (choice == 5)
        {
            int id = getInteger("\nEnter book ID to remove: ");

            Book removedBook;

            if (bookManager.removeBook(id, removedBook))
            {
                readingManager.recordRemove(removedBook);

                fileManager.saveBooks(filename, bookManager);
            }
        }

        // 6. Add book to reading list
        else if (choice == 6)
        {
            int id = getInteger("\nEnter book ID to add to reading list: ");

            if (bookManager.findByID(id) != nullptr)
            {
                readingManager.addToReadingList(id);
            }

            else
            {
                cout << "\nBook ID not found. Add the book to your library first.\n";
            }
        }

        // 7. Display reading list
        else if (choice == 7)
        {
            readingManager.displayReadingList(bookManager);
        }

        // 8. Display reading history
        else if (choice == 8)
        {
            cout << "\n========== READING HISTORY ==========\n";

            bookManager.displayByStatus("Completed");
        }

        // 9. Display genres
        else if (choice == 9)
        {
            genreManager.displayGenres(bookManager);

            string genre;

            cout << "\nEnter a genre to display its books, or press Enter to return: ";

            getline(cin, genre);

            if (!genre.empty())
            {
                bookManager.displayByGenre(genre);
            }
        }

        // 10. Get book recommendations
        else if (choice == 10)
        {
            int id = getInteger("\nEnter a book ID for recommendations: ");

            recommendationManager.recommendBooks(id, bookManager);
        }

        // 11. Undo last action
        else if (choice == 11)
        {
            readingManager.undoLastAction(bookManager);

            fileManager.saveBooks(filename, bookManager);
        }

        // 12. Save library
        else if (choice == 12)
        {
            if (fileManager.saveBooks(filename, bookManager))
            {
                cout << "\nLibrary saved successfully!\n";
            }
        }

        // 13. Exit
        else if (choice == 13)
        {
            fileManager.saveBooks(filename, bookManager);

            cout << "\nYour library has been saved.\n";

            cout << "Thank you for using your library tracker!\n";
        }

        else
        {
            cout << "\nInvalid option. Please try again.\n";
        }

    } while (choice != 13);

    return 0;
}

//$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
// g++ --version
// g++ -std=c++17 -D_WIN32_WINNT=0x0A00 server.cpp -o library_server.exe -lws2_32
//.\library_server.exe