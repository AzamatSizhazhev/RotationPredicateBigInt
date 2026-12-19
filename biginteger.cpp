#include "biginteger.h"
#include <algorithm>
#include <cctype>
#include <cmath>

BigInteger::BigInteger() : neg(false), digits(1, 0) {}

BigInteger::BigInteger(long long v) : neg(v < 0)
{
    unsigned long long x = v < 0 ? -static_cast<unsigned long long>(v) : static_cast<unsigned long long>(v);
    if (x == 0) digits.push_back(0);
    while (x > 0) {
        digits.push_back(static_cast<int>(x % 10));
        x /= 10;
    }
}

BigInteger::BigInteger(const std::string &s)
{
    BigInteger tmp;
    if (parseDecimal(s, tmp)) *this = tmp;
    else { neg = false; digits = {0}; }
}

void BigInteger::trim()
{
    while (digits.size() > 1 && digits.back() == 0) digits.pop_back();
    if (digits.size() == 1 && digits[0] == 0) neg = false;
}

bool BigInteger::isZero() const { return digits.size() == 1 && digits[0] == 0; }
bool BigInteger::isNegative() const { return neg; }

std::string BigInteger::toString() const
{
    std::string res;
    if (neg && !isZero()) res.push_back('-');
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) res.push_back(char('0' + *it));
    return res;
}

BigInteger BigInteger::operator-() const
{
    BigInteger r = *this;
    if (!r.isZero()) r.neg = !r.neg;
    return r;
}

int BigInteger::cmpAbs(const BigInteger &a, const BigInteger &b)
{
    if (a.digits.size() != b.digits.size())
        return a.digits.size() < b.digits.size() ? -1 : 1;
    for (int i = int(a.digits.size()) - 1; i >= 0; --i) {
        if (a.digits[i] != b.digits[i])
            return a.digits[i] < b.digits[i] ? -1 : 1;
    }
    return 0;
}

BigInteger BigInteger::addAbs(const BigInteger &a, const BigInteger &b)
{
    BigInteger r;
    r.digits.clear();
    int carry = 0;
    size_t n = std::max(a.digits.size(), b.digits.size());
    for (size_t i = 0; i < n || carry; ++i) {
        int sum = carry;
        if (i < a.digits.size()) sum += a.digits[i];
        if (i < b.digits.size()) sum += b.digits[i];
        r.digits.push_back(sum % 10);
        carry = sum / 10;
    }
    if (r.digits.empty()) r.digits.push_back(0);
    r.trim();
    return r;
}

BigInteger BigInteger::subAbs(const BigInteger &a, const BigInteger &b)
{
    BigInteger r;
    r.digits.clear();
    int borrow = 0;
    for (size_t i = 0; i < a.digits.size(); ++i) {
        int diff = a.digits[i] - borrow - (i < b.digits.size() ? b.digits[i] : 0);
        if (diff < 0) { diff += 10; borrow = 1; } else borrow = 0;
        r.digits.push_back(diff);
    }
    if (r.digits.empty()) r.digits.push_back(0);
    r.trim();
    return r;
}

BigInteger BigInteger::operator+(const BigInteger &other) const
{
    if (neg == other.neg) {
        BigInteger r = addAbs(*this, other);
        r.neg = neg;
        r.trim();
        return r;
    }
    int c = cmpAbs(*this, other);
    if (c == 0) return BigInteger(0);
    if (c > 0) {
        BigInteger r = subAbs(*this, other);
        r.neg = neg;
        r.trim();
        return r;
    } else {
        BigInteger r = subAbs(other, *this);
        r.neg = other.neg;
        r.trim();
        return r;
    }
}

BigInteger BigInteger::operator-(const BigInteger &other) const
{
    return *this + (-other);
}

BigInteger BigInteger::operator*(const BigInteger &other) const
{
    BigInteger r;
    r.digits.assign(digits.size() + other.digits.size(), 0);
    for (size_t i = 0; i < digits.size(); ++i) {
        int carry = 0;
        for (size_t j = 0; j < other.digits.size() || carry; ++j) {
            long long cur = r.digits[i + j] + carry +
                            (j < other.digits.size() ? 1LL * digits[i] * other.digits[j] : 0);
            r.digits[i + j] = int(cur % 10);
            carry = int(cur / 10);
        }
    }
    r.neg = (neg != other.neg);
    r.trim();
    return r;
}

bool BigInteger::operator==(const BigInteger &other) const
{
    return neg == other.neg && digits == other.digits;
}

bool BigInteger::operator!=(const BigInteger &other) const { return !(*this == other); }

bool BigInteger::operator<(const BigInteger &other) const
{
    if (neg != other.neg) return neg;
    int c = cmpAbs(*this, other);
    return neg ? c > 0 : c < 0;
}

bool BigInteger::operator>(const BigInteger &other) const { return other < *this; }

BigInteger BigInteger::pow10(int n) const
{
    BigInteger r(1);
    BigInteger ten(10);
    for (int i = 0; i < n; ++i) r = r * ten;
    return r;
}

bool BigInteger::parseScaled(const std::string &input, BigInteger &outNum, int &outScale)
{
    std::string s;
    for (char ch : input) {
        if (std::isspace(static_cast<unsigned char>(ch))) continue;
        if (ch == ',') s.push_back('.');
        else s.push_back(ch);
    }
    if (s.empty()) return false;

    bool neg = false;
    size_t pos = 0;
    if (s[pos] == '+' || s[pos] == '-') {
        neg = (s[pos] == '-');
        ++pos;
    }
    if (pos >= s.size()) return false;

    std::string mantissa;
    int fracDigits = 0;
    bool hasDot = false;
    for (; pos < s.size(); ++pos) {
        char ch = s[pos];
        if (ch == '.') {
            if (hasDot) return false;
            hasDot = true;
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(ch))) break;
        mantissa.push_back(ch);
        if (hasDot) ++fracDigits;
    }
    if (mantissa.empty()) return false;

    long long exp10 = 0;
    if (pos < s.size()) {
        if (s[pos] != 'e' && s[pos] != 'E') return false;
        ++pos;
        bool expNeg = false;
        if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) {
            expNeg = (s[pos] == '-');
            ++pos;
        }
        if (pos >= s.size()) return false;
        for (; pos < s.size(); ++pos) {
            if (!std::isdigit(static_cast<unsigned char>(s[pos]))) return false;
            exp10 = exp10 * 10 + (s[pos] - '0');
            if (exp10 > 10000) return false;
        }
        if (expNeg) exp10 = -exp10;
    }

    long long shift = exp10 - fracDigits;
    if (shift >= 0) {
        for (long long i = 0; i < shift; ++i) mantissa.push_back('0');
        outScale = 0;
    } else {
        outScale = static_cast<int>(-shift);
    }

    if (mantissa.empty()) mantissa = "0";

    outNum.digits.clear();
    for (auto it = mantissa.rbegin(); it != mantissa.rend(); ++it)
        outNum.digits.push_back(*it - '0');
    outNum.neg = neg;
    outNum.trim();
    return true;
}

bool BigInteger::parseDecimal(const std::string &input, BigInteger &out)
{
    BigInteger num;
    int scale = 0;
    if (!parseScaled(input, num, scale)) return false;
    if (scale == 0) {
        out = num;
        return true;
    }
    std::string s = num.toString();
    for (int i = 0; i < scale; ++i) {
        if (s.empty()) return false;
        if (s.back() != '0') return false;
        s.pop_back();
    }
    if (s.empty()) s = "0";
    return parseDecimal(s, out);
}