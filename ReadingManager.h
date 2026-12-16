#ifndef READINGMANAGER_H
#define READINGMANAGER_H

#include <fstream>
#include <iostream>
#include <stack>
#include <queue>
#include <set>
#include <string>
#include <vector>

#include "BookManager.h"

using namespace std;

class ReadingManager
{
private:
    struct Action
    {
        string actionType;
        Book book;
        string previousStatus;
        int queuePosition = -1; // where the book was in the reading list, if it was
    };

    stack<Action> recentActions;
    queue<int> readingList;
    set<int> queuedBookIDs;
    string listFile;

    void saveList()
    {
        if (listFile.empty())
            return;

        ofstream out(listFile);
        for (int id : getReadingList())
            out << id << "\n";
    }

    void setList(const vector<int> &ids)
    {
        readingList = queue<int>();
        queuedBookIDs.clear();

        for (int id : ids)
            if (queuedBookIDs.insert(id).second)
                readingList.push(id);
    }

    // Returns the position the book had, or -1
    int dropFromList(int bookID)
    {
        vector<int> ids = getReadingList();

        for (size_t i = 0; i < ids.size(); ++i)
        {
            if (ids[i] == bookID)
            {
                ids.erase(ids.begin() + i);
                setList(ids);
                saveList();
                return static_cast<int>(i);
            }
        }

        return -1;
    }

public:
    void load(string filename)
    {
        listFile = filename;

        ifstream in(filename);
        vector<int> ids;
        int id;

        while (in >> id)
            ids.push_back(id);

        setList(ids);
    }

    vector<int> getReadingList() const
    {
        vector<int> ids;
        queue<int> temp = readingList;

        while (!temp.empty())
        {
            ids.push_back(temp.front());
            temp.pop();
        }

        return ids;
    }

    void recordAdd(Book book)
    {
        recentActions.push({"ADD", book, "", -1});
    }

    // Also takes the book out of the reading list (undo puts it back)
    void recordRemove(Book book)
    {
        recentActions.push({"REMOVE", book, "", dropFromList(book.bookID)});
    }

    void recordUpdate(Book book, string oldStatus)
    {
        recentActions.push({"UPDATE", book, oldStatus, -1});
    }

    void recordEdit(Book oldBook)
    {
        recentActions.push({"EDIT", oldBook, "", -1});
    }

    bool addToReadingList(int bookID)
    {
        if (!queuedBookIDs.insert(bookID).second)
        {
            cout << "\nThis book is already in your reading list.\n";
            return false;
        }

        readingList.push(bookID);
        saveList();

        cout << "\nBook added to your reading list!\n";
        return true;
    }

    bool removeFromReadingList(int bookID)
    {
        return dropFromList(bookID) != -1;
    }

    void displayReadingList(BookManager &manager)
    {
        bool found = false;

        for (int id : getReadingList())
        {
            Book *book = manager.findByID(id);

            if (book != nullptr)
            {
                if (!found)
                    cout << "\n========== READING LIST ==========\n";

                cout << "\n" << book->bookID << " - " << book->title
                     << " by " << book->author << endl;
                found = true;
            }
        }

        if (!found)
            cout << "\nYour reading list is empty.\n";
    }

    // Returns a description of what happened
    string undoLastAction(BookManager &manager)
    {
        if (recentActions.empty())
        {
            cout << "\nThere are no actions to undo.\n";
            return "There are no actions to undo.";
        }

        Action action = recentActions.top();
        recentActions.pop();

        string message = "Undo could not be completed.";
        const int id = action.book.bookID;

        if (action.actionType == "ADD")
        {
            Book removedBook;

            if (manager.removeBook(id, removedBook))
            {
                dropFromList(id);
                message = "The last book addition was undone.";
            }
        }
        else if (action.actionType == "REMOVE")
        {
            if (manager.restoreBook(action.book))
            {
                if (action.queuePosition >= 0)
                {
                    vector<int> ids = getReadingList();
                    size_t pos = min(ids.size(), static_cast<size_t>(action.queuePosition));
                    ids.insert(ids.begin() + pos, id);
                    setList(ids);
                    saveList();
                }

                message = "The last book removal was undone.";
            }
            else
            {
                message = "Undo could not restore the book because its ID is already in use.";
            }
        }
        else if (action.actionType == "UPDATE")
        {
            string unusedStatus;

            if (manager.updateStatus(id, action.previousStatus, unusedStatus))
                message = "The previous reading status was restored.";
        }
        else if (action.actionType == "EDIT")
        {
            Book *book = manager.findByID(id);

            if (book != nullptr)
            {
                *book = action.book;
                message = "The last edit was undone.";
            }
        }

        cout << "\n" << message << "\n";
        return message;
    }
};

#endif
