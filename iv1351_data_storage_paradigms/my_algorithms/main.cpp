#include <iostream>
#include "btree.cpp"

int main() {
    BTree<int, const char *, 4> btree;

    
    btree.insert(10, "ten");
    btree.insert(20, "twenty");
    btree.insert(5, "five");
    btree.insert(7, "aabb");
    btree.insert(11, "five");
    

    std::cout << "B-Tree contents: ";
    // btree.print(); // Replace with your class's actual print/traverse method
    std::cout << std::endl;
    

    return 0;
}
