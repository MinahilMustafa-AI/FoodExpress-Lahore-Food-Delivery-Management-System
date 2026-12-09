#include "util.h"

string trimStr(const string& s)
{
    int a = 0, b = (int)s.length() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b--;
    return s.substr(a, b - a + 1);
}

bool allDigits(const string& s)
{
    if (s.empty()) return false;
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

bool parseLong(const string& s, long long& out)
{
    int i = 0, n = (int)s.length();
    bool neg = false;
    if (n == 0) return false;
    if (s[0] == '-') { neg = true; i = 1; }
    if (i >= n || n - i > 15) return false;
    long long v = 0;
    for (; i < n; i++)
    {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
    }
    out = neg ? -v : v;
    return true;
}

bool parseDouble(const string& s, double& out)
{
    int n = (int)s.length();
    if (n == 0 || n > 15) return false;
    double whole = 0, frac = 0, scale = 0.1;
    bool dot = false, digit = false;
    for (int i = 0; i < n; i++)
    {
        char c = s[i];
        if (c == '.')
        {
            if (dot) return false;
            dot = true;
        }
        else if (c >= '0' && c <= '9')
        {
            digit = true;
            if (!dot) whole = whole * 10 + (c - '0');
            else { frac += (c - '0') * scale; scale /= 10; }
        }
        else return false;
    }
    if (!digit) return false;
    out = whole + frac;
    return true;
}

int splitCSV(const string& line, string fields[], int maxFields)
{
    int count = 0;
    string cur;
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == ',' && count < maxFields - 1)
        {
            fields[count++] = trimStr(cur);
            cur = "";
        }
        else cur += line[i];
    }
    fields[count++] = trimStr(cur);
    return count;
}

string fmtMoney(double v)
{
    long long cents = (long long)(v * 100 + 0.5);
    string r = to_string(cents / 100);
    if (cents % 100 != 0)
    {
        int c = (int)(cents % 100);
        r += ".";
        r += (char)('0' + c / 10);
        r += (char)('0' + c % 10);
    }
    return r;
}

bool readLine(string& out)
{
    if (!getline(cin, out)) return false;
    while (!out.empty() && (out.back() == '\r' || out.back() == '\n'))
        out.pop_back();
    return true;
}

bool askInt(const string& prompt, int& out)
{
    string line;
    while (true)
    {
        cout << prompt;
        if (!readLine(line)) return false;
        long long v;
        if (parseLong(trimStr(line), v) && v >= -2147483647LL && v <= 2147483647LL)
        {
            out = (int)v;
            return true;
        }
        cout << "Invalid input. Please enter a whole number.\n";
    }
}

bool askDouble(const string& prompt, double& out)
{
    string line;
    while (true)
    {
        cout << prompt;
        if (!readLine(line)) return false;
        if (parseDouble(trimStr(line), out)) return true;
        cout << "Invalid input. Please enter a positive number.\n";
    }
}

bool askString(const string& prompt, string& out)
{
    string line;
    while (true)
    {
        cout << prompt;
        if (!readLine(line)) return false;
        out = trimStr(line);
        if (!out.empty()) return true;
        cout << "Input cannot be empty.\n";
    }
}

bool askYesNo(const string& prompt, bool& out)
{
    string line;
    while (true)
    {
        cout << prompt << " (y/n): ";
        if (!readLine(line)) return false;
        line = trimStr(line);
        if (line == "y" || line == "Y" || line == "yes") { out = true; return true; }
        if (line == "n" || line == "N" || line == "no") { out = false; return true; }
        cout << "Please type y or n.\n";
    }
}
