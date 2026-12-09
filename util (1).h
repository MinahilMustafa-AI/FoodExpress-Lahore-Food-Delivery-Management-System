#ifndef util_h
#define util_h

#include <iostream>
#include <string>
using namespace std;

string trimStr(const string& s);
bool parseLong(const string& s, long long& out);     // strict whole number
bool parseDouble(const string& s, double& out);      // non-negative decimal
bool allDigits(const string& s);
int splitCSV(const string& line, string fields[], int maxFields);
string fmtMoney(double v);

// console input helpers (never crash on bad input)
bool readLine(string& out);                           // false on end of input
bool askInt(const string& prompt, int& out);
bool askDouble(const string& prompt, double& out);
bool askString(const string& prompt, string& out);
bool askYesNo(const string& prompt, bool& out);

#endif
