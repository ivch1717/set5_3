#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

class hyperloglog {
private:
    std::string alphabet =
        "abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789"
        "-";
    std::mt19937_64 rng;
    std::size_t N;

public:
    hyperloglog(std::size_t N, uint64_t seed = 1000000007ULL)
        : rng(seed), N(N) {}

    std::string generate(std::size_t len) {
        std::string s;
        s.reserve(len);
        for (std::size_t i = 0; i < len; i++) {
            s.push_back(alphabet[rng() % alphabet.size()]);
        }
        return s;
    }

    std::vector<std::string> gen_all() {
        std::vector<std::string> v(N);
        for (std::size_t i = 0; i < N; i++) {
            v[i] = generate(25 + rng() % 6);
        }
        return v;
    }

    std::vector<std::vector<std::string>> gen_part(int base = 5) {
        int j = 0, cnt = 0;
        std::vector<std::vector<std::string>> ans;
        ans.emplace_back();
        for (std::size_t i = 0; i < N; i++) {
            if (cnt * 100 >= base * (int)N) {
                cnt = 0;
                ans.emplace_back();
                j++;
            }
            ans[j].push_back(generate(25 + rng() % 6));
            cnt++;
        }
        return ans;
    }
};

class HashFuncGen64 {
public:
    uint64_t operator()(const std::string& s) const {
        uint64_t h = 14695981039346656037ULL;
        for (unsigned char c : s) {
            h ^= (uint64_t)c;
            h *= 1099511628211ULL;
        }
        return h;
    }
};


class HyperLogLog {
private:
    int B;
    std::size_t m;
    HashFuncGen64 h;
    std::vector<uint8_t> rank;
    double aq;

    std::size_t get_index(uint64_t hv) const {
        return hv >> (64 - B);
    }

    int first_one(uint64_t hv) const {
        uint64_t w = hv & ((1ULL << (64 - B)) - 1ULL);
        if (w == 0) return 64 - B + 1;
        return __builtin_ctzll(w) + 1;
    }

public:
    HyperLogLog(int B) : B(B), m(1ULL << B), rank(m, 0) {
        aq = 0.7213 / (1.0 + 1.079 / (double)m);
    }

    void add(const std::string& s) {
        uint64_t hv = h(s);
        std::size_t ind = get_index(hv);
        int r = first_one(hv);
        if (r > rank[ind]) rank[ind] = (uint8_t)r;
    }

    double estimate() const {
        double z = 0.0;
        int V = 0;
        for (auto x : rank) {
            z += std::pow(2.0, -(int)x);
            if (x == 0) V++;
        }

        double E = aq * (double)m * (double)m / z;

        if (E <= 2.5 * (double)m && V > 0) {
            return (double)m * std::log((double)m / (double)V);
        }
        return E;
    }
};

void test_hyperloglog() {
    const int STREAMS = 8;
    const std::size_t N = 10000000;
    const int base = 5;
    const int B = 12;

    std::ofstream out("results2.txt");

    for (int s = 0; s < STREAMS; ++s) {
        hyperloglog gen(N, 42 + s);
        auto parts = gen.gen_part(base);

        HyperLogLog hll(B);
        std::unordered_set<std::string> exact;

        for (std::size_t part = 0; part < parts.size(); ++part) {
            for (const auto& x : parts[part]) {
                hll.add(x);
                exact.insert(x);
            }

            out << (s + 1)
                << " " << exact.size()
                << " " << hll.estimate()
                << "\n";
        }
    }

    out.close();
}

int main() {
    test_hyperloglog();
    return 0;
}
