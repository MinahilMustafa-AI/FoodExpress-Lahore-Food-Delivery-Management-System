#include "huffman.h"
#include "util.h"

HuffHeap::HuffHeap(int cap)
{
    capacity = cap;
    count = 0;
    data = new HuffNode * [capacity];
}

HuffHeap::~HuffHeap() { delete[] data; }

bool HuffHeap::less(HuffNode* a, HuffNode* b)
{
    if (a->freq != b->freq) return a->freq < b->freq;
    return a->seq < b->seq;
}

void HuffHeap::push(HuffNode* n)
{
    int i = count++;
    data[i] = n;
    while (i > 0)
    {
        int p = (i - 1) / 2;
        if (!less(data[i], data[p])) break;
        HuffNode* t = data[i]; data[i] = data[p]; data[p] = t;
        i = p;
    }
}

HuffNode* HuffHeap::pop()
{
    HuffNode* top = data[0];
    data[0] = data[--count];
    int i = 0;
    while (true)
    {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < count && less(data[l], data[m])) m = l;
        if (r < count && less(data[r], data[m])) m = r;
        if (m == i) break;
        HuffNode* t = data[i]; data[i] = data[m]; data[m] = t;
        i = m;
    }
    return top;
}

static void freeTree(HuffNode* n)
{
    if (n == NULL) return;
    freeTree(n->left);
    freeTree(n->right);
    delete n;
}

static void buildCodes(HuffNode* n, string codes[256], string& cur)
{
    if (n->left == NULL && n->right == NULL)
    {
        codes[n->ch] = cur.empty() ? "0" : cur;     // text with one distinct character
        return;
    }
    cur += '0';
    buildCodes(n->left, codes, cur);
    cur.pop_back();
    cur += '1';
    buildCodes(n->right, codes, cur);
    cur.pop_back();
}

static string charLabel(unsigned char c)
{
    if (c == '\n') return "\\n";
    if (c == ' ') return "' '";
    if (c == '\t') return "\\t";
    if (c < 32 || c > 126) return "0x" + to_string((int)c);
    return string(1, (char)c);
}

bool Huffman::compressReport(const string& text)
{
    if (text.empty())
    {
        cout << "Nothing to compress.\n";
        return true;
    }

    long long freq[256];
    for (int i = 0; i < 256; i++) freq[i] = 0;
    for (int i = 0; i < (int)text.length(); i++) freq[(unsigned char)text[i]]++;

    HuffHeap heap(512);
    int seq = 0, distinct = 0;
    for (int c = 0; c < 256; c++)
        if (freq[c] > 0)
        {
            heap.push(new HuffNode((unsigned char)c, freq[c], seq++));
            distinct++;
        }
    while (heap.size() > 1)
    {
        HuffNode* a = heap.pop();
        HuffNode* b = heap.pop();
        HuffNode* p = new HuffNode(0, a->freq + b->freq, seq++);
        p->left = a;
        p->right = b;
        heap.push(p);
    }
    HuffNode* root = heap.pop();

    string codes[256];
    string cur;
    buildCodes(root, codes, cur);

    // print table: most frequent first (simple insertion sort over at most 256 symbols)
    int order[256];
    int n = 0;
    for (int c = 0; c < 256; c++)
        if (freq[c] > 0) order[n++] = c;
    for (int i = 1; i < n; i++)
    {
        int k = order[i], j = i - 1;
        while (j >= 0 && (freq[order[j]] < freq[k])) { order[j + 1] = order[j]; j--; }
        order[j + 1] = k;
    }
    cout << "\n----- Huffman Code Table -----\n";
    cout << "Char\tFreq\tCode\n";
    for (int i = 0; i < n; i++)
        cout << charLabel((unsigned char)order[i]) << "\t" << freq[order[i]] << "\t" << codes[order[i]] << endl;

    // encode
    string bits;
    bits.reserve(text.length() * 4);
    for (int i = 0; i < (int)text.length(); i++) bits += codes[(unsigned char)text[i]];

    // decode by walking the tree
    string decoded;
    if (root->left == NULL && root->right == NULL)
    {
        for (int i = 0; i < (int)bits.length(); i++) decoded += (char)root->ch;
    }
    else
    {
        HuffNode* t = root;
        for (int i = 0; i < (int)bits.length(); i++)
        {
            t = (bits[i] == '0') ? t->left : t->right;
            if (t->left == NULL && t->right == NULL)
            {
                decoded += (char)t->ch;
                t = root;
            }
        }
    }

    bool same = (decoded == text);
    long long originalBits = (long long)text.length() * 8;
    long long compressedBits = (long long)bits.length();

    cout << "\nEncoded bits";
    if (bits.length() > 96) cout << " (first 96 of " << bits.length() << ")";
    cout << ":\n" << (bits.length() > 96 ? bits.substr(0, 96) + "..." : bits) << endl;
    cout << "\nDecoded text matches original: " << (same ? "YES" : "NO") << endl;
    cout << "Original size:   " << originalBits << " bits (" << text.length() << " characters x 8)\n";
    cout << "Compressed size: " << compressedBits << " bits\n";

    long long hundredths = (originalBits - compressedBits) * 10000 / originalBits;
    bool negative = hundredths < 0;
    if (negative) hundredths = -hundredths;
    cout << "Space saved:     " << (negative ? "-" : "") << hundredths / 100 << "."
        << (hundredths % 100 < 10 ? "0" : "") << hundredths % 100 << "%\n";

    freeTree(root);
    return same;
}
