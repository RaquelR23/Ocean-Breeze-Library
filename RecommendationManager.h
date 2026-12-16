#ifndef RECOMMENDATIONMANAGER_H
#define RECOMMENDATIONMANAGER_H

#include <iostream>
#include <map>
#include <vector>

#include "BookManager.h"

using namespace std;

class RecommendationManager
{
private:
    // Graph containing connections between books
    map<int, vector<int>> bookGraph;

public:
    // Connect books that share the same genre
    void buildGraph(BookManager &manager)
    {
        bookGraph.clear();

        const list<Book> &books = manager.getBooks();

        for (auto first = books.begin(); first != books.end(); ++first)
        {
            auto second = first;

            ++second;

            for (; second != books.end(); ++second)
            {
                if (first->genre == second->genre)
                {
                    bookGraph[first->bookID].push_back(second->bookID);

                    bookGraph[second->bookID].push_back(first->bookID);
                }
            }
        }
    }

    // IDs of similar books (used by the web server)
    vector<int> getRecommendations(int bookID, BookManager &manager)
    {
        buildGraph(manager);

        auto found = bookGraph.find(bookID);
        return found == bookGraph.end() ? vector<int>() : found->second;
    }

    // Recommend similar books
    void recommendBooks(int bookID, BookManager &manager)
    {
        buildGraph(manager);

        Book *selectedBook = manager.findByID(bookID);

        if (selectedBook == nullptr)
        {
            cout << "\nBook ID not found.\n";
            return;
        }

        auto found = bookGraph.find(bookID);

        if (found == bookGraph.end() || found->second.empty())
        {
            cout << "\nThere are no similar books to recommend yet.\n";
            return;
        }

        cout << "\nBooks similar to \""
             << selectedBook->title << "\":\n";

        for (int recommendedID : found->second)
        {
            Book *book = manager.findByID(recommendedID);

            if (book != nullptr)
            {
                cout << "- " << book->title
                     << " by " << book->author
                     << " (Genre: " << book->genre << ")\n";
            }
        }
    }
};

#endif
