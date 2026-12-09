#ifndef huffman_h
#define huffman_h

#include <iostream>
#include <string>
using namespace std;

struct HuffNode
{
    unsigned char ch;
    long long freq;
    int seq;                    // creation number, used to break ties the same way every run
    HuffNode* left;
    HuffNode* right;

    HuffNode(unsigned char c, long long f, int s)
    {
        ch = c; freq = f; seq = s; left = NULL; right = NULL;
    }
};

// Minimum heap of tree nodes, built by hand (no STL).
class HuffHeap
{
    HuffNode** data;
    int capacity;
    int count;

    bool less(HuffNode* a, HuffNode* b);
    HuffHeap(const HuffHeap&);
    HuffHeap& operator=(const HuffHeap&);
public:
    HuffHeap(int cap);
    ~HuffHeap();
    void push(HuffNode* n);
    HuffNode* pop();
    int size() const { return count; }
};

class Huffman
{
public:
    // Builds the code, prints table / sizes / round-trip check. Returns true if decode == original.
    static bool compressReport(const string& text);
};

#endif
