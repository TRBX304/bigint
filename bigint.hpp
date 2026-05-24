#pragma once
// ============================================================
//  BigInt — 任意精度整数（コピペ用・ヘッダオンリー）
//  対応演算: + - * / % 単項マイナス 比較演算子 <<(出力)
//  依存ライブラリ: なし (C++17以上)
// ============================================================
#include <algorithm>
#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

class BigInt {
    // 内部表現: 10進 10^9 基数の桁列（最下位が digits[0]）
    static constexpr int BASE  = 1'000'000'000;
    static constexpr int BLEN  = 9; // 基数の桁数

    std::vector<int> digits; // 各要素は [0, BASE)
    bool negative = false;

    // ── 内部ユーティリティ ──────────────────────────────────

    void trim() {
        while (digits.size() > 1 && digits.back() == 0)
            digits.pop_back();
        if (digits.size() == 1 && digits[0] == 0)
            negative = false; // ゼロは必ず正
    }

    // 絶対値の比較 (-1 / 0 / 1)
    static int cmpAbs(const BigInt& a, const BigInt& b) {
        if (a.digits.size() != b.digits.size())
            return a.digits.size() < b.digits.size() ? -1 : 1;
        for (int i = (int)a.digits.size() - 1; i >= 0; --i) {
            if (a.digits[i] != b.digits[i])
                return a.digits[i] < b.digits[i] ? -1 : 1;
        }
        return 0;
    }

    // |a| + |b| の絶対値
    static BigInt addAbs(const BigInt& a, const BigInt& b) {
        BigInt res;
        res.digits.clear();
        long long carry = 0;
        for (int i = 0; i < (int)std::max(a.digits.size(), b.digits.size()) || carry; ++i) {
            long long cur = carry;
            if (i < (int)a.digits.size()) cur += a.digits[i];
            if (i < (int)b.digits.size()) cur += b.digits[i];
            res.digits.push_back((int)(cur % BASE));
            carry = cur / BASE;
        }
        return res;
    }

    // |a| - |b| の絶対値（|a| >= |b| 前提）
    static BigInt subAbs(const BigInt& a, const BigInt& b) {
        BigInt res;
        res.digits.clear();
        long long borrow = 0;
        for (int i = 0; i < (int)a.digits.size(); ++i) {
            long long cur = (long long)a.digits[i] - borrow;
            if (i < (int)b.digits.size()) cur -= b.digits[i];
            if (cur < 0) { cur += BASE; borrow = 1; }
            else           borrow = 0;
            res.digits.push_back((int)cur);
        }
        res.trim();
        return res;
    }

public:
    // ── コンストラクタ ────────────────────────────────────

    BigInt() : digits(1, 0), negative(false) {}

    BigInt(long long v) {
        negative = v < 0;
        unsigned long long u = negative ? -(unsigned long long)v : (unsigned long long)v;
        digits.clear();
        do {
            digits.push_back((int)(u % BASE));
            u /= BASE;
        } while (u);
    }

    explicit BigInt(const std::string& s) {
        if (s.empty()) { digits = {0}; return; }
        int start = 0;
        negative = false;
        if (s[0] == '-') { negative = true; start = 1; }
        else if (s[0] == '+') { start = 1; }

        digits.clear();
        // 末尾（最下位）から BLEN 文字ずつ取り出す
        for (int i = (int)s.size(); i > start; i -= BLEN) {
            int from = std::max(start, i - BLEN);
            digits.push_back(std::stoi(s.substr(from, i - from)));
        }
        trim();
    }

    // ── 文字列変換 ────────────────────────────────────────

    std::string toString() const {
        std::ostringstream oss;
        if (negative) oss << '-';
        oss << digits.back();
        for (int i = (int)digits.size() - 2; i >= 0; --i) {
            // 0埋めして BLEN 桁に揃える
            std::string part = std::to_string(digits[i]);
            oss << std::string(BLEN - part.size(), '0') << part;
        }
        return oss.str();
    }

    friend std::ostream& operator<<(std::ostream& os, const BigInt& v) {
        return os << v.toString();
    }
    friend std::istream& operator>>(std::istream& is, BigInt& v) {
        std::string s; is >> s; v = BigInt(s); return is;
    }

    // ── 単項演算子 ───────────────────────────────────────

    BigInt operator-() const {
        BigInt res = *this;
        if (!(res.digits.size() == 1 && res.digits[0] == 0))
            res.negative = !res.negative;
        return res;
    }
    BigInt operator+() const { return *this; }

    // ── 比較演算子 ───────────────────────────────────────

    bool operator==(const BigInt& o) const {
        return negative == o.negative && digits == o.digits;
    }
    bool operator!=(const BigInt& o) const { return !(*this == o); }
    bool operator<(const BigInt& o) const {
        if (negative != o.negative) return negative; // 負の方が小さい
        int c = cmpAbs(*this, o);
        return negative ? c > 0 : c < 0;
    }
    bool operator<=(const BigInt& o) const { return !(o < *this); }
    bool operator>(const BigInt& o) const  { return o < *this; }
    bool operator>=(const BigInt& o) const { return !(*this < o); }

    // ── 加算 ─────────────────────────────────────────────

    BigInt operator+(const BigInt& o) const {
        if (negative == o.negative) {
            BigInt res = addAbs(*this, o);
            res.negative = negative;
            res.trim();
            return res;
        }
        // 符号が異なる → 絶対値の大きい方から小さい方を引く
        int c = cmpAbs(*this, o);
        if (c == 0) return BigInt(0);
        if (c > 0) {
            BigInt res = subAbs(*this, o);
            res.negative = negative;
            res.trim();
            return res;
        }
        BigInt res = subAbs(o, *this);
        res.negative = o.negative;
        res.trim();
        return res;
    }

    // ── 減算 ─────────────────────────────────────────────

    BigInt operator-(const BigInt& o) const {
        BigInt neg_o = o;
        neg_o.negative = !o.negative;
        if (neg_o.digits.size() == 1 && neg_o.digits[0] == 0)
            neg_o.negative = false;
        return *this + neg_o;
    }

    // ── 乗算（O(n*m) 筆算）──────────────────────────────

    BigInt operator*(const BigInt& o) const {
        BigInt res;
        res.digits.assign(digits.size() + o.digits.size(), 0);
        for (int i = 0; i < (int)digits.size(); ++i) {
            long long carry = 0;
            for (int j = 0; j < (int)o.digits.size() || carry; ++j) {
                long long cur = (long long)res.digits[i + j] + carry;
                if (j < (int)o.digits.size())
                    cur += (long long)digits[i] * o.digits[j];
                res.digits[i + j] = (int)(cur % BASE);
                carry = cur / BASE;
            }
        }
        res.negative = negative != o.negative;
        res.trim();
        return res;
    }

    // ── 除算・剰余（O(n*m) 筆算、divmod を一括計算）────

    // [quotient, remainder] を返す（余りは被除数と同符号）
    static std::pair<BigInt, BigInt> divmod(const BigInt& a, const BigInt& b) {
        if (b.digits.size() == 1 && b.digits[0] == 0)
            throw std::domain_error("BigInt: division by zero");

        // 絶対値で計算してから符号を付ける
        BigInt absA = a; absA.negative = false;
        BigInt absB = b; absB.negative = false;

        if (cmpAbs(absA, absB) < 0)
            return {BigInt(0), a}; // |a| < |b| → 商0, 余りa

        BigInt quot, rem;
        quot.digits.assign(a.digits.size(), 0);

        // 最上位桁から順番に引き算（長除法）
        for (int i = (int)a.digits.size() - 1; i >= 0; --i) {
            // rem を BASE 倍して a.digits[i] を足す
            rem.digits.insert(rem.digits.begin(), a.digits[i]);
            rem.trim();

            // rem / absB の 1桁分を二分探索で求める
            int lo = 0, hi = BASE - 1;
            while (lo < hi) {
                int mid = (int)(((long long)lo + hi + 1) / 2);
                BigInt trial = absB * BigInt(mid);
                if (cmpAbs(trial, rem) <= 0) lo = mid;
                else hi = mid - 1;
            }
            quot.digits[i] = lo;
            rem = rem - absB * BigInt(lo);
            if (rem.negative) rem.negative = false; // 安全のため
        }

        quot.negative = a.negative != b.negative;
        rem.negative  = a.negative;
        quot.trim();
        rem.trim();
        return {quot, rem};
    }

    BigInt operator/(const BigInt& o) const { return divmod(*this, o).first; }
    BigInt operator%(const BigInt& o) const { return divmod(*this, o).second; }

    // ── 複合代入演算子 ───────────────────────────────────

    BigInt& operator+=(const BigInt& o) { return *this = *this + o; }
    BigInt& operator-=(const BigInt& o) { return *this = *this - o; }
    BigInt& operator*=(const BigInt& o) { return *this = *this * o; }
    BigInt& operator/=(const BigInt& o) { return *this = *this / o; }
    BigInt& operator%=(const BigInt& o) { return *this = *this % o; }

    // ── その他ユーティリティ ─────────────────────────────

    bool isZero()     const { return digits.size() == 1 && digits[0] == 0; }
    bool isNegative() const { return negative; }
    BigInt abs()      const { BigInt r = *this; r.negative = false; return r; }
};

// ── 非メンバ演算子（整数リテラルとの混在用）──────────────

inline BigInt operator+(long long l, const BigInt& r) { return BigInt(l) + r; }
inline BigInt operator-(long long l, const BigInt& r) { return BigInt(l) - r; }
inline BigInt operator*(long long l, const BigInt& r) { return BigInt(l) * r; }
inline BigInt operator/(long long l, const BigInt& r) { return BigInt(l) / r; }
inline BigInt operator%(long long l, const BigInt& r) { return BigInt(l) % r; }
