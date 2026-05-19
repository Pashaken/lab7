#include <iostream>
#include <vector>
#include <set>
#include <unordered_set>
#include <chrono>
#include <cstdlib>
#include <cassert>
#include "HashTable.h"
#include "Bstree.h"

using namespace std;
void testHash() {
    {
        HashTable<int> ht(2003);

        size_t col;
        bool ok = ht.insert(10, col);
        assert(ok == true);

        ok = ht.insert(10, col);
        assert(ok == false);

        size_t findCol = 0;
        bool found = ht.contains(10, findCol);
        assert(found == true);

        std::cout << "Test 1 passed\n";
    }
    {
        HashTable<int> ht(2003);

        size_t col;
        ht.insert(20, col);
        ht.erase(20);

        size_t findCol = 0;
        bool found = ht.contains(20, findCol);
        assert(found == false);

        std::cout << "Test 2 passed\n";
    }


    {
        HashTable<int> ht(2003);

        size_t col;

        for (int i = 0; i < 50; i++) {
            ht.insert(i, col);
        }

        for (int i = 0; i < 25; i++) {
            ht.erase(i);
        }

        for (int i = 0; i < 50; i++) {
            size_t findCol = 0;
            bool found = ht.contains(i, findCol);

            if (i < 25)
                assert(found == false);
            else
                assert(found == true);
        }

        std::cout << "Test 3 passed\n";
    }


    {
        HashTable<int> ht(2003);
        std::vector<int> values;

        for (int i = 0; i < 1000; i++) {
            int x = rand();
            size_t col;
            ht.insert(x, col);
            values.push_back(x);
        }

        for (int i = 0; i < 500; i++) {
            int x = values[rand() % values.size()];
            size_t findCol = 0;
            assert(ht.contains(x, findCol));
        }

        std::cout << "Test 4 passed\n";
    }

    {
        HashTable<int> ht(2003);
        std::vector<int> inserted;

        for (int i = 0; i < 300; i++) {
            int x = rand();
            size_t col;

            ht.insert(x, col);
            inserted.push_back(x);
        }

        for (int i = 0; i < 150; i++) {
            ht.erase(inserted[i]);
        }

        for (int i = 0; i < 150; i++) {
            size_t findCol = 0;
            assert(!ht.contains(inserted[i], findCol));
        }

        for (int i = 150; i < 300; i++) {
            size_t findCol = 0;
            assert(ht.contains(inserted[i], findCol));
        }

        std::cout << "Test 5 passed\n";
    }

    std::cout << "\nALL TESTS PASSED SUCCESSFULLY\n";
}



void benchmarkHash() {
    srand(42);

    HashTable<int> hashTable(2048);
    Binary_Search_Tree<int> bstTree;
    set<int> stdSet;
    unordered_set<int> stdUnorderedSet;

    vector<int> values;

    // заполнение 50%
    for (int i = 0; i < 1024; i++) {
        int value = rand();
        size_t collisions;

        hashTable.insert(value, collisions);
        bstTree.insert(value);
        stdSet.insert(value);
        stdUnorderedSet.insert(value);

        values.push_back(value);
    }

    size_t insertCollisions = 0;
    size_t findCollisions = 0;

    //HASH TABLE
    auto hashStart = chrono::high_resolution_clock::now();

    for (int iteration = 0; iteration < 1000; iteration++) {
        vector<int> tempInserted;

        // вставка 100
        for (int i = 0; i < 100; i++) {
            int value = rand();
            size_t collisions;

            hashTable.insert(value, collisions);
            insertCollisions += collisions;

            tempInserted.push_back(value);
        }

        // поиск 50
        for (int i = 0; i < 50; i++) {
            int value = values[rand() % values.size()];
            size_t collisions;

            hashTable.contains(value, collisions);
            findCollisions += collisions;
        }

        // удаление 50
        for (int value : tempInserted)
            hashTable.erase(value);
    }

    auto hashEnd = chrono::high_resolution_clock::now();

    //BST
    auto bstStart = chrono::high_resolution_clock::now();

    for (int iteration = 0; iteration < 1000; iteration++) {
        vector<int> tempInserted;

        for (int i = 0; i < 100; i++) {
            int value = rand();
            bstTree.insert(value);
            tempInserted.push_back(value);
        }

        for (int i = 0; i < 50; i++) {
            int value = values[rand() % values.size()];
            bstTree.find(value);
        }

        for (int value : tempInserted)
            bstTree.erase(value);
    }

    auto bstEnd = chrono::high_resolution_clock::now();

    //std::set
    auto setStart = chrono::high_resolution_clock::now();

    for (int iteration = 0; iteration < 1000; iteration++) {
        vector<int> tempInserted;

        for (int i = 0; i < 100; i++) {
            int value = rand();
            stdSet.insert(value);
            tempInserted.push_back(value);
        }

        for (int i = 0; i < 50; i++) {
            int value = values[rand() % values.size()];
            stdSet.find(value);
        }

        for (int value : tempInserted)
            stdSet.erase(value);
    }

    auto setEnd = chrono::high_resolution_clock::now();

    //std::unordered_set
    auto unorderedStart = chrono::high_resolution_clock::now();

    for (int iteration = 0; iteration < 1000; iteration++) {
        vector<int> tempInserted;

        for (int i = 0; i < 100; i++) {
            int value = rand();
            stdUnorderedSet.insert(value);
            tempInserted.push_back(value);
        }

        for (int i = 0; i < 50; i++) {
            int value = values[rand() % values.size()];
            stdUnorderedSet.find(value);
        }

        for (int value : tempInserted)
            stdUnorderedSet.erase(value);
    }

    auto unorderedEnd = chrono::high_resolution_clock::now();


    std::cout << "HashTable time: "
        << chrono::duration<double>(hashEnd - hashStart).count() << " sec\n";

    std::cout << "Avg insert collisions: "
        << insertCollisions / (1000.0 * 100) << "\n";

    std::cout << "Avg find collisions: "
        << findCollisions / (1000.0 * 50) << "\n";

    std::cout << "BST time: "
        << chrono::duration<double>(bstEnd - bstStart).count() << " sec\n";

    std::cout << "std::set time: "
        << chrono::duration<double>(setEnd - setStart).count() << " sec\n";

    std::cout << "unordered_set time: "
        << chrono::duration<double>(unorderedEnd - unorderedStart).count() << " sec\n";
}

void benchmark() {
    std::cout << "Openadress better" << std::endl;
    HashTable<int> hashTable(2048);
    unordered_set<int> stdUnorderedSet;

    //Hash
    auto hashStart = chrono::high_resolution_clock::now();
    for (int i = 0; i < 1024; i++) {
        int value = rand();
        size_t collisions;
        hashTable.insert(value, collisions);
    }
    auto hashEnd = chrono::high_resolution_clock::now();

    //Unordered_set
    auto unorderedStart = chrono::high_resolution_clock::now();
    for (int i = 0; i < 1024; i++) {
        int value = rand();
        size_t collisions;

        hashTable.insert(value, collisions);
        stdUnorderedSet.insert(value);
    }
    auto unorderedEnd = chrono::high_resolution_clock::now();
    std::cout << "HashTable time: "
        << chrono::duration<double>(hashEnd - hashStart).count() << " sec\n";
    std::cout << "unordered_set time: "
        << chrono::duration<double>(unorderedEnd - unorderedStart).count() << " sec\n";

}

int main() {
    benchmarkHash();
    testHash();
    benchmark();
    return 0;
}