#ifndef BIGINTEGER_H
#define BIGINTEGER_H

#include <string>
#include <vector>

class BigInteger
{
public:
    BigInteger();
    explicit BigInteger(const std::string &s);
    explicit BigInteger(long long v);

    bool isZero() const;
    bool isNegative() const;
    std::string toString() const;

    BigInteger operator-() const;
    BigInteger operator+(const BigInteger &other) const;
    BigInteger operator-(const BigInteger &other) const;
    BigInteger operator*(const BigInteger &other) const;

    bool operator==(const BigInteger &other) const;
    bool operator!=(const BigInteger &other) const;
    bool operator<(const BigInteger &other) const;
    bool operator>(const BigInteger &other) const;

    static bool parseScaled(const std::string &input, BigInteger &outNum, int &outScale);
    static bool parseDecimal(const std::string &input, BigInteger &out);

    BigInteger pow10(int n) const;

private:
    bool neg = false;
    std::vector<int> digits;

    void trim();
    static int cmpAbs(const BigInteger &a, const BigInteger &b);
    static BigInteger addAbs(const BigInteger &a, const BigInteger &b);
    static BigInteger subAbs(const BigInteger &a, const BigInteger &b);
};

#endif