#ifndef GENREMANAGER_H
#define GENREMANAGER_H

#include <iostream>
#include <string>
#include <vector>

#include "BookManager.h"

using namespace std;

class GenreManager
{
private:
    // Binary Search Tree node
    struct GenreNode
    {
        string genre;

        GenreNode *left;
        GenreNode *right;

        GenreNode(string name)
        {
            genre = name;
            left = nullptr;
            right = nullptr;
        }
    };

    GenreNode *root;

    // Insert a genre into the tree
    void insertGenre(GenreNode *&node, string genre)
    {
        if (node == nullptr)
        {
            node = new GenreNode(genre);
        }
        else if (genre < node->genre)
        {
            insertGenre(node->left, genre);
        }
        else if (genre > node->genre)
        {
            insertGenre(node->right, genre);
        }
    }

    void collectInOrder(GenreNode *node, vector<string> &out)
    {
        if (node != nullptr)
        {
            collectInOrder(node->left, out);
            out.push_back(node->genre);
            collectInOrder(node->right, out);
        }
    }

    // Display genres alphabetically
    void displayInOrder(GenreNode *node)
    {
        if (node != nullptr)
        {
            displayInOrder(node->left);

            cout << "- " << node->genre << endl;

            displayInOrder(node->right);
        }
    }

    // Delete the tree from memory
    void deleteTree(GenreNode *node)
    {
        if (node != nullptr)
        {
            deleteTree(node->left);
            deleteTree(node->right);

            delete node;
        }
    }

public:
    // Constructor
    GenreManager()
    {
        root = nullptr;
    }

    // Destructor
    ~GenreManager()
    {
        deleteTree(root);
    }

    // Build the tree and return the genres A-Z (used by the web server)
    vector<string> getGenres(BookManager &manager)
    {
        deleteTree(root);
        root = nullptr;

        for (const Book &book : manager.getBooks())
            insertGenre(root, book.genre);

        vector<string> genres;
        collectInOrder(root, genres);
        return genres;
    }

    // Build and display genres
    void displayGenres(BookManager &manager)
    {
        deleteTree(root);
        root = nullptr;

        for (const Book &book : manager.getBooks())
        {
            insertGenre(root, book.genre);
        }

        if (root == nullptr)
        {
            cout << "\nNo genres are available yet.\n";
            return;
        }

        cout << "\n========== GENRES (A-Z) ==========\n";

        displayInOrder(root);
    }
};

#endif
